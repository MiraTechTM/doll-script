#include "ds_internal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Vm {
    const DsProgram* prog;
    DsHost* host;
    const char* self_name;
    DsValue stack[DS_MAX_STACK];
    int sp;
    int depth;
    char* err;
    int err_len;
} Vm;

static int fail(Vm* vm, const char* msg) {
    if (vm->err && vm->err_len > 0 && !vm->err[0]) snprintf(vm->err, (size_t)vm->err_len, "%s", msg);
    return -1;
}

static int push(Vm* vm, DsValue value) {
    if (vm->sp >= DS_MAX_STACK) return fail(vm, "stack overflow");
    vm->stack[vm->sp++] = value;
    return 0;
}

static int pop(Vm* vm, DsValue* out) {
    if (vm->sp <= 0) return fail(vm, "stack underflow");
    *out = vm->stack[--vm->sp];
    return 0;
}

static char* stringify(const DsValue* value) {
    char buf[96];
    if (value->kind == DS_STR) return strdup(value->s ? value->s : "");
    if (value->kind == DS_NUM) {
        if (value->n == (double)(long long)value->n && value->n < 1e15 && value->n > -1e15)
            snprintf(buf, sizeof buf, "%lld", (long long)value->n);
        else snprintf(buf, sizeof buf, "%.6g", value->n);
        return strdup(buf);
    }
    if (value->kind == DS_BOOL) return strdup(value->b ? "true" : "false");
    if (value->kind == DS_VEC) {
        snprintf(buf, sizeof buf, "%g %g %g", value->v[0], value->v[1], value->v[2]);
        return strdup(buf);
    }
    return strdup("");
}

static int num_of(Vm* vm, const DsValue* value, double* out) {
    if (value->kind != DS_NUM) return fail(vm, "expected a number");
    *out = value->n;
    return 0;
}

static int do_add(Vm* vm, const DsValue* a, const DsValue* b, DsValue* out) {
    if (a->kind == DS_NUM && b->kind == DS_NUM) {
        ds_set_num(out, a->n + b->n);
        return 0;
    }
    if (a->kind == DS_VEC && b->kind == DS_VEC) {
        ds_set_vec(out, a->v[0] + b->v[0], a->v[1] + b->v[1], a->v[2] + b->v[2]);
        return 0;
    }
    {
        char* left = stringify(a);
        char* right = stringify(b);
        char* both;
        size_t n;
        if (!left || !right) {
            free(left);
            free(right);
            return fail(vm, "out of memory");
        }
        n = strlen(left) + strlen(right) + 1;
        both = malloc(n);
        if (!both) {
            free(left);
            free(right);
            return fail(vm, "out of memory");
        }
        memcpy(both, left, strlen(left));
        memcpy(both + strlen(left), right, strlen(right) + 1);
        free(left);
        free(right);
        memset(out, 0, sizeof *out);
        out->kind = DS_STR;
        out->owned = 1;
        out->s = both;
        return 0;
    }
}

static int ordered(Vm* vm, const DsValue* a, const DsValue* b, int* cmp) {
    if (a->kind == DS_NUM && b->kind == DS_NUM) {
        if (a->n < b->n) *cmp = -1;
        else if (a->n > b->n) *cmp = 1;
        else *cmp = 0;
        return 0;
    }
    if (a->kind == DS_STR && b->kind == DS_STR) {
        *cmp = strcmp(a->s ? a->s : "", b->s ? b->s : "");
        return 0;
    }
    return fail(vm, "cannot compare those");
}

static int native_builtin(Vm* vm, int id, DsValue* args, DsValue* out) {
    double a = 0;
    double b = 0;
    double t = 0;
    ds_set_null(out);
    switch (id) {
    case DS_MAKE_VEC:
        if (num_of(vm, &args[0], &a) || num_of(vm, &args[1], &b) || num_of(vm, &args[2], &t)) return -1;
        ds_set_vec(out, (float)a, (float)b, (float)t);
        return 0;
    case DS_MAG:
        if (args[0].kind != DS_VEC) return fail(vm, "expected a vector");
        ds_set_num(out, sqrt((double)args[0].v[0] * args[0].v[0] + (double)args[0].v[1] * args[0].v[1] +
                             (double)args[0].v[2] * args[0].v[2]));
        return 0;
    case DS_DIST: {
        float dx;
        float dy;
        float dz;
        if (args[0].kind != DS_VEC || args[1].kind != DS_VEC) return fail(vm, "expected a vector");
        dx = args[0].v[0] - args[1].v[0];
        dy = args[0].v[1] - args[1].v[1];
        dz = args[0].v[2] - args[1].v[2];
        ds_set_num(out, sqrt((double)dx * dx + (double)dy * dy + (double)dz * dz));
        return 0;
    }
    case DS_LERP:
        if (num_of(vm, &args[0], &a) || num_of(vm, &args[1], &b) || num_of(vm, &args[2], &t)) return -1;
        ds_set_num(out, a + (b - a) * t);
        return 0;
    case DS_CLAMP:
        if (num_of(vm, &args[0], &a) || num_of(vm, &args[1], &b) || num_of(vm, &args[2], &t)) return -1;
        if (a < b) a = b;
        if (a > t) a = t;
        ds_set_num(out, a);
        return 0;
    case DS_FLOOR:
        if (num_of(vm, &args[0], &a)) return -1;
        ds_set_num(out, floor(a));
        return 0;
    case DS_CEIL:
        if (num_of(vm, &args[0], &a)) return -1;
        ds_set_num(out, ceil(a));
        return 0;
    case DS_ROUND:
        if (num_of(vm, &args[0], &a)) return -1;
        ds_set_num(out, round(a));
        return 0;
    case DS_ABS:
        if (num_of(vm, &args[0], &a)) return -1;
        ds_set_num(out, fabs(a));
        return 0;
    case DS_MIN:
        if (num_of(vm, &args[0], &a) || num_of(vm, &args[1], &b)) return -1;
        ds_set_num(out, a < b ? a : b);
        return 0;
    case DS_MAX:
        if (num_of(vm, &args[0], &a) || num_of(vm, &args[1], &b)) return -1;
        ds_set_num(out, a > b ? a : b);
        return 0;
    case DS_SQRT:
        if (num_of(vm, &args[0], &a)) return -1;
        if (a < 0) return fail(vm, "square root of a negative");
        ds_set_num(out, sqrt(a));
        return 0;
    default:
        return fail(vm, "unknown call");
    }
}

static int run(Vm* vm, int func, DsValue* args, int argc, DsValue* result);

static int apply_op(Vm* vm, int op) {
    DsValue b;
    DsValue a;
    DsValue out;
    int cmp = 0;
    if (pop(vm, &b) || pop(vm, &a)) return -1;
    ds_set_null(&out);
    switch (op) {
    case OP_ADD:
        if (do_add(vm, &a, &b, &out)) {
            ds_value_free(&a);
            ds_value_free(&b);
            return -1;
        }
        break;
    case OP_SUB:
        if (a.kind == DS_NUM && b.kind == DS_NUM) ds_set_num(&out, a.n - b.n);
        else if (a.kind == DS_VEC && b.kind == DS_VEC)
            ds_set_vec(&out, a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2]);
        else {
            ds_value_free(&a);
            ds_value_free(&b);
            return fail(vm, "cannot subtract those");
        }
        break;
    case OP_MUL:
        if (a.kind == DS_NUM && b.kind == DS_NUM) ds_set_num(&out, a.n * b.n);
        else if (a.kind == DS_VEC && b.kind == DS_NUM)
            ds_set_vec(&out, a.v[0] * (float)b.n, a.v[1] * (float)b.n, a.v[2] * (float)b.n);
        else if (a.kind == DS_NUM && b.kind == DS_VEC)
            ds_set_vec(&out, (float)a.n * b.v[0], (float)a.n * b.v[1], (float)a.n * b.v[2]);
        else {
            ds_value_free(&a);
            ds_value_free(&b);
            return fail(vm, "cannot multiply those");
        }
        break;
    case OP_DIV:
        if (a.kind == DS_NUM && b.kind == DS_NUM) {
            if (b.n == 0) {
                ds_value_free(&a);
                ds_value_free(&b);
                return fail(vm, "division by zero");
            }
            ds_set_num(&out, a.n / b.n);
        } else {
            ds_value_free(&a);
            ds_value_free(&b);
            return fail(vm, "cannot divide those");
        }
        break;
    case OP_EQ:
        ds_set_bool(&out, ds_equal(&a, &b));
        break;
    case OP_NE:
        ds_set_bool(&out, !ds_equal(&a, &b));
        break;
    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
        if (ordered(vm, &a, &b, &cmp)) {
            ds_value_free(&a);
            ds_value_free(&b);
            return -1;
        }
        if (op == OP_LT) ds_set_bool(&out, cmp < 0);
        else if (op == OP_LE) ds_set_bool(&out, cmp <= 0);
        else if (op == OP_GT) ds_set_bool(&out, cmp > 0);
        else ds_set_bool(&out, cmp >= 0);
        break;
    default:
        ds_value_free(&a);
        ds_value_free(&b);
        return fail(vm, "bad op");
    }
    ds_value_free(&a);
    ds_value_free(&b);
    return push(vm, out);
}

static int run(Vm* vm, int func, DsValue* args, int argc, DsValue* result) {
    const DsFunc* code;
    DsValue local[DS_MAX_LOCAL];
    int base;
    int ip;
    int i;
    if (func < 0 || func >= vm->prog->nfunc) {
        for (i = 0; i < argc; i++) ds_value_free(&args[i]);
        return fail(vm, "missing function");
    }
    code = &vm->prog->funcs[func];
    if (argc != code->arity || vm->depth >= 16) {
        for (i = 0; i < argc; i++) ds_value_free(&args[i]);
        return fail(vm, argc != code->arity ? "wrong number of arguments" : "call stack overflow");
    }
    memset(local, 0, sizeof local);
    for (i = 0; i < argc; i++) local[i] = args[i];
    base = vm->sp;
    vm->depth++;
    ip = 0;
    ds_set_null(result);
    for (;;) {
        DsInstr in;
        DsValue top;
        if (vm->err && vm->err[0]) goto done;
        if (ip < 0 || ip >= code->ncode) {
            fail(vm, "ran off the function");
            goto done;
        }
        in = code->code[ip++];
        switch (in.op) {
        case OP_CONST:
            ds_value_copy(&top, &vm->prog->consts[in.a]);
            if (push(vm, top)) goto done;
            break;
        case OP_LOAD:
            if (in.a >= DS_MAX_LOCAL) goto done;
            ds_value_copy(&top, &local[in.a]);
            if (push(vm, top)) goto done;
            break;
        case OP_STORE:
            if (pop(vm, &top)) goto done;
            ds_value_free(&local[in.a]);
            ds_value_copy(&local[in.a], &top);
            ds_value_free(&top);
            break;
        case OP_POP:
            if (pop(vm, &top)) goto done;
            ds_value_free(&top);
            break;
        case OP_DUP:
            if (vm->sp <= 0) {
                fail(vm, "stack underflow");
                goto done;
            }
            ds_value_copy(&top, &vm->stack[vm->sp - 1]);
            if (push(vm, top)) goto done;
            break;
        case OP_ADD:
        case OP_SUB:
        case OP_MUL:
        case OP_DIV:
        case OP_EQ:
        case OP_NE:
        case OP_LT:
        case OP_LE:
        case OP_GT:
        case OP_GE:
            if (apply_op(vm, in.op)) goto done;
            break;
        case OP_NEG:
            if (pop(vm, &top)) goto done;
            if (top.kind == DS_NUM) ds_set_num(&top, -top.n);
            else if (top.kind == DS_VEC) ds_set_vec(&top, -top.v[0], -top.v[1], -top.v[2]);
            else {
                ds_value_free(&top);
                fail(vm, "cannot negate that");
                goto done;
            }
            if (push(vm, top)) goto done;
            break;
        case OP_NOT: {
            int bit;
            if (pop(vm, &top)) goto done;
            bit = ds_truth(&top);
            ds_value_free(&top);
            ds_set_bool(&top, !bit);
            if (push(vm, top)) goto done;
            break;
        }
        case OP_JMP:
            ip = in.a;
            break;
        case OP_JMP_IF:
        case OP_JMP_UNLESS:
            if (pop(vm, &top)) goto done;
            if (in.op == OP_JMP_IF ? ds_truth(&top) : !ds_truth(&top)) ip = in.a;
            ds_value_free(&top);
            break;
        case OP_NULL:
            ds_set_null(&top);
            if (push(vm, top)) goto done;
            break;
        case OP_TRUE:
        case OP_FALSE:
            ds_set_bool(&top, in.op == OP_TRUE);
            if (push(vm, top)) goto done;
            break;
        case OP_SELF:
            if (ds_set_str(&top, vm->self_name ? vm->self_name : "") != 0) {
                fail(vm, "out of memory");
                goto done;
            }
            if (push(vm, top)) goto done;
            break;
        case OP_CALL: {
            DsValue call_args[DS_MAX_ARG];
            DsValue ret;
            int n = in.b;
            int k;
            if (n > DS_MAX_ARG) {
                fail(vm, "too many arguments");
                goto done;
            }
            for (k = n - 1; k >= 0; k--) {
                if (pop(vm, &call_args[k])) goto done;
            }
            if (run(vm, in.a, call_args, n, &ret)) goto done;
            if (push(vm, ret)) goto done;
            break;
        }
        case OP_BUILTIN: {
            DsValue call_args[DS_MAX_ARG];
            DsValue ret;
            int n = in.b;
            int k;
            char nested[160];
            if (n > DS_MAX_ARG) {
                fail(vm, "too many arguments");
                goto done;
            }
            for (k = n - 1; k >= 0; k--) {
                if (pop(vm, &call_args[k])) goto done;
            }
            ds_set_null(&ret);
            nested[0] = 0;
            if (in.a >= 100) {
                if (native_builtin(vm, in.a, call_args, &ret)) {
                    for (k = 0; k < n; k++) ds_value_free(&call_args[k]);
                    goto done;
                }
            } else if (!vm->host || !vm->host->builtin) {
                for (k = 0; k < n; k++) ds_value_free(&call_args[k]);
                fail(vm, "no host");
                goto done;
            } else if (vm->host->builtin(vm->host->user, in.a, n, call_args, &ret, nested, (int)sizeof nested) != 0) {
                for (k = 0; k < n; k++) ds_value_free(&call_args[k]);
                fail(vm, nested[0] ? nested : "host call failed");
                goto done;
            }
            for (k = 0; k < n; k++) ds_value_free(&call_args[k]);
            if (push(vm, ret)) goto done;
            break;
        }
        case OP_RET:
            if (pop(vm, result)) goto done;
            goto done;
        default:
            fail(vm, "bad instruction");
            goto done;
        }
        if (vm->err && vm->err[0]) goto done;
    }
done:
    while (vm->sp > base) {
        DsValue junk;
        if (pop(vm, &junk)) break;
        ds_value_free(&junk);
    }
    for (i = 0; i < code->nlocals && i < DS_MAX_LOCAL; i++) ds_value_free(&local[i]);
    vm->depth--;
    if (vm->err && vm->err[0]) return -1;
    return 0;
}

int ds_call(DsProgram* program, int func, DsHost* host, const char* self_name, DsValue* result, char* err,
            int err_len) {
    Vm vm;
    DsValue none[1];
    if (err && err_len > 0) err[0] = 0;
    if (!program || !result) {
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "missing program");
        return -1;
    }
    memset(&vm, 0, sizeof vm);
    vm.prog = program;
    vm.host = host;
    vm.self_name = self_name ? self_name : "";
    vm.err = err ? err : (char*)&vm.depth;
    vm.err_len = err ? err_len : 0;
    if (!err) {
        vm.err = calloc(1, 4);
        vm.err_len = 4;
    }
    ds_set_null(result);
    if (run(&vm, func, none, 0, result) != 0) {
        ds_value_free(result);
        ds_set_null(result);
        if (!err && vm.err) free(vm.err);
        return -1;
    }
    if (!err && vm.err) free(vm.err);
    return 0;
}
