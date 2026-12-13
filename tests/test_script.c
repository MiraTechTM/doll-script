#include "ds.h"

#include <stdio.h>
#include <string.h>

static int fails;

static void check(int cond, const char* message) {
    if (!cond) {
        fprintf(stderr, "script fail: %s\n", message);
        fails++;
    }
}

static int host_says;

static int host_call(void* user, int id, int argc, DsValue* args, DsValue* out, char* err, int err_len) {
    (void)user;
    (void)argc;
    (void)err;
    (void)err_len;
    ds_set_null(out);
    if (id == DS_SAY) {
        host_says++;
        if (args[0].kind == DS_STR && args[0].s && strcmp(args[0].s, "no") == 0) host_says += 10;
        return 0;
    }
    snprintf(err, (size_t)err_len, "unexpected call");
    return -1;
}

static DsProgram* compile(const char* source) {
    char err[256];
    DsProgram* program = ds_compile(source, err, (int)sizeof err);
    if (!program) {
        fprintf(stderr, "script fail: compile: %s\n", err);
        fails++;
    }
    return program;
}

static void expect_num(const char* source, double want) {
    char err[256];
    DsValue result;
    DsProgram* program = compile(source);
    int fn;
    if (!program) return;
    fn = ds_find(program, "main");
    check(fn >= 0, "main");
    check(ds_call(program, fn, NULL, "mira", &result, err, (int)sizeof err) == 0, err[0] ? err : "call");
    check(result.kind == DS_NUM && result.n == want, "number");
    ds_value_free(&result);
    ds_program_free(program);
}

static void expect_str(const char* source, const char* want) {
    char err[256];
    DsValue result;
    DsProgram* program = compile(source);
    int fn;
    if (!program) return;
    fn = ds_find(program, "main");
    check(ds_call(program, fn, NULL, "mira", &result, err, (int)sizeof err) == 0, "call");
    check(result.kind == DS_STR && result.s && strcmp(result.s, want) == 0, "string");
    ds_value_free(&result);
    ds_program_free(program);
}

static void expect_bool(const char* source, int want) {
    char err[256];
    DsValue result;
    DsProgram* program = compile(source);
    int fn;
    if (!program) return;
    fn = ds_find(program, "main");
    check(ds_call(program, fn, NULL, "mira", &result, err, (int)sizeof err) == 0, "call");
    check(result.kind == DS_BOOL && result.b == want, "bool");
    ds_value_free(&result);
    ds_program_free(program);
}

int main(void) {
    char err[256];
    DsProgram* program;
    DsHost host;
    DsValue result;
    int fn;

    expect_num("fn main()\n  return 1 + 2 * 3\nend\n", 7);
    expect_num("fn main()\n  let s = 0\n  let i = 1\n  while i <= 4 do\n    s = s + i\n    i = i + 1\n  end\n  return s\nend\n", 10);
    expect_num("fn main()\n  let s = 0\n  for i = 1 to 4 do\n    s = s + i\n  end\n  return s\nend\n", 10);
    expect_num("fn add(a, b)\n  return a + b\nend\nfn main()\n  return add(2, 3)\nend\n", 5);
    expect_num("fn main()\n  if 0 then\n    return 1\n  elseif 1 then\n    return 2\n  else\n    return 3\n  end\nend\n", 2);
    expect_num("fn main()\n  let s = 1\n  while 0 do\n    s = 2\n  end\n  return s\nend\n", 1);
    expect_num("fn main()\n  let v = dsVec(3, 4, 0)\n  return dsMag(v)\nend\n", 5);
    expect_num("fn main()\n  return dsClamp(9, 0, 4)\nend\n", 4);
    expect_str("fn main()\n  return \"a\" + \"b\" + 1\nend\n", "ab1");
    expect_str("fn main()\n  return self + \".coffee\"\nend\n", "mira.coffee");
    expect_bool("fn main()\n  return 1 + 2 * 3 == 7\nend\n", 1);
    expect_bool("fn main()\n  return not 0\nend\n", 1);

    host_says = 0;
    host.user = NULL;
    host.builtin = host_call;
    program = compile("fn boom()\n  return dsSay(\"no\")\nend\nfn main()\n  return 0 and boom()\nend\n");
    if (program) {
        fn = ds_find(program, "main");
        check(ds_call(program, fn, &host, "mira", &result, err, (int)sizeof err) == 0, "and");
        check(!ds_truth(&result), "and is false");
        check(host_says == 0, "and skipped the call");
        ds_value_free(&result);
        ds_program_free(program);
    }

    program = ds_compile("fn main()\n  return nope()\nend\n", err, (int)sizeof err);
    check(program == NULL, "unknown function should not compile");
    check(strstr(err, "nope") != NULL || strstr(err, "unknown") != NULL, "unknown function message");

    program = ds_compile("let x = 1\n", err, (int)sizeof err);
    check(program == NULL, "top level code should not compile");

    if (fails) return 1;
    printf("script ok\n");
    return 0;
}
