# Doll Script

A bytecode language for a doll. Source in, a `DsProgram` out, then `ds_call`. Built-ins start with `ds`. The VM does not own the world. A host answers the calls that touch it.

The prefix is the point. Second Life uses `ll`. OpenSim adds `os`. Doll uses `ds`, and the doll's name is an argument, so one script can move another doll: `dsSetPos("witch", 1, 0, 0)`.

```
make test
```

Expected line: `script ok`.

Public header: `include/ds.h`. Limits and opcodes: `src/ds_internal.h`.

## Example

`examples/stage.ds` is the script the Qt shell runs on `mira`:

```
fn init()
  dsSpawn(self)
  dsSetPos(self, -0.62, 0.16, 0)
  dsSetStance(self, "ground")
  dsText2D("title", "Doll", 0.08, 0.08)
  dsText3D("sign", "hello", 0, 1.6, 0)
  dsSay("hello")
end

fn always()
  if dsSpeaking() then
    dsSetAnim(self, "talk", 4)
  else
    dsSetAnim(self, "stand", 3)
  end
end
```

`examples/hello.ds` says hello from `init`. `examples/rain.ds` loops the rain bed from `always`. The same loop name does not restart the clip.

## Source

A file is a list of functions. Top-level code is a compile error: `code belongs in a function`.

```
fn name(a, b)
  let x = a + b
  if x > 0 then
    return x
  elseif x == 0 then
    return 1
  else
    return 0
  end
end
```

| Form | Meaning |
| --- | --- |
| `fn name(args) … end` | A function. Args are locals. |
| `let name = expr` | Declare a local. The same name twice in one function is an error. |
| `if cond then … elseif cond then … else … end` | `elseif` and `else` are optional. |
| `while cond do … end` | Loop. |
| `for i = a to b do … end` | Inclusive. `i` takes `a`, then `a+1`, through `b`. |
| `return expr` | Leave the function. `return` alone yields null. |
| `-- comment` | To the end of the line. |
| `self` | The name the host passed to `ds_call`. |
| `true`, `false` | Booleans. |

Strings use double quotes. Escapes: `\n`, `\t`, `\"`, `\\`. Any other escaped character is itself. A string constant is at most 255 characters.

Numbers are decimals, read with `strtod`.

A later `name = expr` stores into a local that already exists: a parameter, a `let`, or the `for` index. Locals are function-scoped.

Operators, tightest first: unary `-` and `not`, then `*` `/`, then `+` `-`, then `==` `!=` `<` `<=` `>` `>=`, then `and`, then `or`. `and` and `or` stop early. `+` adds two numbers, adds two vectors, and otherwise concatenates their printed forms. `-` subtracts numbers or two vectors. `*` multiplies numbers, or scales a vector by a number. `/` divides numbers. Division by zero fails the call.

A call is `name(args)`. A user function may call one declared later in the file. Arity is checked at compile time. A name that starts with `ds` and is not in the builtin table fails at compile: `unknown ds call`. A builtin must be called. It is not a value.

Names are at most 63 characters. The hidden limit local of a `for` is `$` plus the node id, so two loops in one function do not share a limit.

## Values

| Kind | Constant | Payload |
| --- | --- | --- |
| Null | `DS_NULL` 0 | empty |
| Bool | `DS_BOOL` 1 | `b` |
| Number | `DS_NUM` 2 | `n`, a double |
| String | `DS_STR` 3 | `s`, owned when `owned` is set |
| Vec | `DS_VEC` 4 | `v[3]`, floats |

`ds_set_str` copies. `ds_value_copy` copies. `ds_value_free` releases an owned string. Truth is false for null, `false`, `0`, and `""`. Everything else is true, including a vec.

The host must copy any string it keeps. `ds_call` frees argument strings after the host returns. The engine APIs copy immediately, so a host that only forwards a pointer into `doll_engine_*` is safe.

## Calling from C

```c
char err[256];
DsProgram* program = ds_compile(source, err, sizeof err);
int fn = ds_find(program, "init");
DsValue result;
ds_call(program, fn, &host, "mira", &result, err, sizeof err);
ds_value_free(&result);
ds_program_free(program);
```

`ds_compile` returns null and writes `err` on failure. `ds_find` returns the function index, or a negative index when the name is missing. `ds_call` returns `0` on success and `-1` with a message on failure. `host` may be null when the function makes no host call. `self_name` becomes `self`.

`DsHost` is a function:

```c
int (*builtin)(void* user, int id, int argc, DsValue* args, DsValue* out, char* err, int err_len);
```

Return `0` and write `out`. Return `-1` and write `err`. Ids under 100 are yours. Ids from 100 are math and never reach this function.

## Limits

| Constant | Value |
| --- | --- |
| Functions in one program | 64 |
| Locals in one function | 64 |
| Instructions in one function | 1024 |
| Constants in one program | 256 |
| Stack | 128 |
| Arguments | 8 |
| Call depth | 16 |
| Name length | 63, plus a NUL |

## Built-ins

Host ids are handled by `doll-runtime`. Math ids run in the VM. Adding a call: [../docs/modules.md](../docs/modules.md).

### World

| Call | Arity | Returns |
| --- | --- | --- |
| `dsSay(text)` | 1 | null. Channel `say`, speaker `self` |
| `dsWhisper(text)` | 1 | null. Channel `whisper` |
| `dsShout(text)` | 1 | null. Channel `shout` |
| `dsSpawn(name)` | 1 | null |
| `dsDespawn(name)` | 1 | null |
| `dsSetPos(name, x, y, z)` | 4 | null. Sets `DOLL_WROTE_POS` |
| `dsSetRot(name, x, y, z)` | 4 | null. Sets `DOLL_WROTE_ROT` |
| `dsSetScale(name, x, y, z)` | 4 | null. Sets `DOLL_WROTE_SCALE` |
| `dsSetStance(name, stance)` | 2 | null. Sets `DOLL_WROTE_STANCE` |
| `dsPos(name)` | 1 | vec |
| `dsRot(name)` | 1 | vec |
| `dsScale(name)` | 1 | vec |
| `dsStance(name)` | 1 | string |
| `dsSetAnim(name, clip, priority)` | 3 | null. Higher priority holds |
| `dsAnim(name)` | 1 | the clip name |
| `dsText2D(id, text, x, y)` | 4 | null. `x`, `y` in 0..1 |
| `dsText3D(id, text, x, y, z)` | 5 | null. Stage space |
| `dsClearText(id)` | 1 | null |
| `dsLoopSound(name)` | 1 | null. `<sound root>/<name>.wav`, gain 0.55. A playing loop keeps its cursor |
| `dsPlaySound(name)` | 1 | null. One shot, gain 1 |
| `dsStopSound(name)` | 1 | null |
| `dsRegion()` | 0 | the region name |
| `dsSetRegion(name)` | 1 | null |
| `dsParcel(x, y)` | 2 | smallest parcel at that region point, else the region name |
| `dsImportPack(name, path)` | 2 | null |
| `dsSetCamera(x, y, z, yaw, pitch)` | 5 | null. Stage space |
| `dsCamera()` | 0 | vec `x, y, z` |
| `dsCameraYaw()` | 0 | number |
| `dsCameraPitch()` | 0 | number |
| `dsAttach(name, point)` | 2 | null. Parents a worn piece. `Both Hands` claims each hand. `Back` claims neither. `hand taken` when the hand is claimed |
| `dsHold(name, hands)` | 2 | null. `left`, `right`, `both`, or `none` |
| `dsAttachPoint(name)` | 1 | the point, or `""` |
| `dsHolds(name)` | 1 | `left`, `right`, `both`, or `""` |
| `dsHand(name, side, x, y, z)` | 5 | null. Plants `left` or `right` on the wearer. The piece must claim that side |
| `dsHandPos(name, side)` | 2 | vec, the planted target |
| `dsSetPose(name, lean, sway, bob)` | 4 | null. Lean and sway in radians, bob a height. Not stage rotation |
| `dsPose(name)` | 1 | vec `lean, sway, bob` |
| `dsWearer()` | 0 | the doll id. `russian.vodka` yields `russian` |

### Show, set by the runtime before the event

| Call | Arity | Returns |
| --- | --- | --- |
| `dsClock()` | 0 | seconds |
| `dsSpeaking()` | 0 | bool |
| `dsChapter()` | 0 | title |
| `dsMouth()` | 0 | number, how open the mouth is |
| `dsSpeaker()` | 0 | the doll whose line is on the clock |

### Math, inside the VM

| Call | Arity | Returns |
| --- | --- | --- |
| `dsVec(x, y, z)` | 3 | vec |
| `dsMag(v)` | 1 | length |
| `dsDist(a, b)` | 2 | distance |
| `dsLerp(a, b, t)` | 3 | number, `a + (b - a) * t` |
| `dsClamp(x, lo, hi)` | 3 | number |
| `dsFloor` `dsCeil` `dsRound` `dsAbs` `dsSqrt` | 1 | number |
| `dsMin` `dsMax` | 2 | number |

## Events the runtime looks up

`init`, `start`, `stop`, `destroy`, `chapterStart`, `chapterEnd`, `always`, `pose`, `timer`, `attach`, `touch`, `listen`.

A script that has no function of that name is success at the runtime. `ds_find` still returns a negative index. The runtime treats that as "nothing to run."

## Later

Classes, interfaces, `try` / `catch` / `finally`, lists, and dotted calls (`mira.coffee.hold()`) stay in the Magic files under `doll-assets` until a front-end lowers them. Order and rules: [../docs/iteration.md](../docs/iteration.md).

`script.magic` and `script.js` already on a doll are assets. This compiler reads `.ds` source. It does not read Magic.

## License

MIT. See [LICENSE](LICENSE).
