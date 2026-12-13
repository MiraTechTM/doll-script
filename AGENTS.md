# doll-script

The compiler and the VM. No world, no audio, no speech model, no Qt.

- Built-ins start with `ds` and live in `src/builtin.c` plus the enum in `include/ds.h`. Ids under 100 are the host. Ids from 100 run in the VM. `DS_MAKE_VEC` is 100 because `DS_VEC` is already a value kind.
- A new host call also needs a case in `doll-runtime/src/runtime.c`. The VM only dispatches the id.
- The host copies strings it keeps. `ds_call` frees arguments when the host returns.
- User functions are bound after every function is prepared. A call that starts with `ds` and is missing from the table fails at compile.
- Top-level code is an error. Locals are function-scoped. `for` limits use a unique `$` local.
- Do not load `script.magic` here. A later front-end lowers Magic to `.ds`, then this compiler runs. See `../docs/iteration.md`.
- Caps live in `src/ds_internal.h`. Change one in the header, the README, and a test together.

`make test` is the check. `tests/test_script.c` is the language suite.
