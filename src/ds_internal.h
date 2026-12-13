#ifndef DOLL_DS_INTERNAL_H
#define DOLL_DS_INTERNAL_H

#include "ds.h"

#define DS_MAX_FUNC 64
#define DS_MAX_LOCAL 64
#define DS_MAX_CODE 1024
#define DS_MAX_CONST 256
#define DS_MAX_STACK 128
#define DS_MAX_ARG 8
#define DS_NAME 64

enum {
    OP_CONST = 1,
    OP_LOAD,
    OP_STORE,
    OP_POP,
    OP_DUP,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_NEG,
    OP_EQ,
    OP_NE,
    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,
    OP_NOT,
    OP_JMP,
    OP_JMP_IF,
    OP_JMP_UNLESS,
    OP_CALL,
    OP_BUILTIN,
    OP_RET,
    OP_NULL,
    OP_SELF,
    OP_TRUE,
    OP_FALSE
};

typedef struct DsInstr {
    uint16_t op;
    uint16_t a;
    uint16_t b;
} DsInstr;

typedef struct DsFunc {
    char name[DS_NAME];
    int arity;
    int nlocals;
    int ncode;
    DsInstr code[DS_MAX_CODE];
} DsFunc;

struct DsProgram {
    int nfunc;
    DsFunc funcs[DS_MAX_FUNC];
    int nconst;
    DsValue consts[DS_MAX_CONST];
};

#endif
