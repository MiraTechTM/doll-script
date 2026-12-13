#include "ds_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    T_EOF = 0,
    T_IDENT,
    T_NUM,
    T_STR,
    T_FN,
    T_LET,
    T_IF,
    T_THEN,
    T_ELSEIF,
    T_ELSE,
    T_END,
    T_WHILE,
    T_DO,
    T_FOR,
    T_TO,
    T_RETURN,
    T_AND,
    T_OR,
    T_NOT,
    T_TRUE,
    T_FALSE,
    T_SELF,
    T_LP,
    T_RP,
    T_COMMA,
    T_EQ,
    T_PLUS,
    T_MINUS,
    T_STAR,
    T_SLASH,
    T_EQEQ,
    T_NE,
    T_LT,
    T_GT,
    T_LE,
    T_GE
};

enum {
    N_PARAM = 1,
    N_NUM,
    N_STR,
    N_BOOL,
    N_SELF,
    N_LOAD,
    N_BIN,
    N_UN,
    N_CALL,
    N_LET,
    N_STORE,
    N_IF,
    N_WHILE,
    N_FOR,
    N_RETURN,
    N_EXPR,
    N_BLOCK,
    N_FUNC
};

#define BIN_AND 200
#define BIN_OR 201

typedef struct Node {
    int kind;
    int line;
    int kid;
    int next;
    int aux;
    int aux2;
    double num;
    char text[256];
} Node;

typedef struct Comp {
    const char* src;
    int at;
    int line;
    int tok;
    int tok_line;
    double tok_num;
    char tok_text[256];
    Node nodes[4096];
    int nnodes;
    int funcs[DS_MAX_FUNC];
    int nfuncs;
    DsProgram* prog;
    DsFunc* cur;
    char locals[DS_MAX_LOCAL][DS_NAME];
    int nlocals;
    char* err;
    int err_len;
    int failed;
} Comp;

static void oops(Comp* c, const char* msg) {
    if (c->failed) return;
    c->failed = 1;
    if (c->err && c->err_len > 0) snprintf(c->err, (size_t)c->err_len, "line %d: %s", c->tok_line, msg);
}

static int is_word(const char* text, const char* word) { return strcmp(text, word) == 0; }

static int keyword(const char* text) {
    if (is_word(text, "fn")) return T_FN;
    if (is_word(text, "let")) return T_LET;
    if (is_word(text, "if")) return T_IF;
    if (is_word(text, "then")) return T_THEN;
    if (is_word(text, "elseif")) return T_ELSEIF;
    if (is_word(text, "else")) return T_ELSE;
    if (is_word(text, "end")) return T_END;
    if (is_word(text, "while")) return T_WHILE;
    if (is_word(text, "do")) return T_DO;
    if (is_word(text, "for")) return T_FOR;
    if (is_word(text, "to")) return T_TO;
    if (is_word(text, "return")) return T_RETURN;
    if (is_word(text, "and")) return T_AND;
    if (is_word(text, "or")) return T_OR;
    if (is_word(text, "not")) return T_NOT;
    if (is_word(text, "true")) return T_TRUE;
    if (is_word(text, "false")) return T_FALSE;
    if (is_word(text, "self")) return T_SELF;
    return T_IDENT;
}

static void lex(Comp* c) {
    const char* s = c->src;
    int i = c->at;
    if (c->failed) {
        c->tok = T_EOF;
        return;
    }
    for (;;) {
        char ch = s[i];
        if (ch == 0) {
            c->at = i;
            c->tok = T_EOF;
            c->tok_line = c->line;
            return;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            i++;
            continue;
        }
        if (ch == '\n') {
            i++;
            c->line++;
            continue;
        }
        if (ch == '-' && s[i + 1] == '-') {
            i += 2;
            while (s[i] && s[i] != '\n') i++;
            continue;
        }
        break;
    }
    c->tok_line = c->line;
    if (s[i] == '(') {
        c->tok = T_LP;
        c->at = i + 1;
        return;
    }
    if (s[i] == ')') {
        c->tok = T_RP;
        c->at = i + 1;
        return;
    }
    if (s[i] == ',') {
        c->tok = T_COMMA;
        c->at = i + 1;
        return;
    }
    if (s[i] == '+') {
        c->tok = T_PLUS;
        c->at = i + 1;
        return;
    }
    if (s[i] == '*') {
        c->tok = T_STAR;
        c->at = i + 1;
        return;
    }
    if (s[i] == '/') {
        c->tok = T_SLASH;
        c->at = i + 1;
        return;
    }
    if (s[i] == '-' ) {
        c->tok = T_MINUS;
        c->at = i + 1;
        return;
    }
    if (s[i] == '=' && s[i + 1] == '=') {
        c->tok = T_EQEQ;
        c->at = i + 2;
        return;
    }
    if (s[i] == '=') {
        c->tok = T_EQ;
        c->at = i + 1;
        return;
    }
    if (s[i] == '!' && s[i + 1] == '=') {
        c->tok = T_NE;
        c->at = i + 2;
        return;
    }
    if (s[i] == '<' && s[i + 1] == '=') {
        c->tok = T_LE;
        c->at = i + 2;
        return;
    }
    if (s[i] == '>' && s[i + 1] == '=') {
        c->tok = T_GE;
        c->at = i + 2;
        return;
    }
    if (s[i] == '<') {
        c->tok = T_LT;
        c->at = i + 1;
        return;
    }
    if (s[i] == '>') {
        c->tok = T_GT;
        c->at = i + 1;
        return;
    }
    if (s[i] == '"') {
        char buf[256];
        int n = 0;
        i++;
        while (s[i] && s[i] != '"') {
            char bit = s[i++];
            if (bit == '\\') {
                char esc = s[i++];
                if (esc == 'n') bit = '\n';
                else if (esc == 't') bit = '\t';
                else if (esc == '"' || esc == '\\') bit = esc;
                else bit = esc;
            }
            if (bit == '\n') c->line++;
            if (n + 1 < (int)sizeof buf) buf[n++] = bit;
        }
        if (s[i] != '"') {
            c->at = i;
            oops(c, "unterminated string");
            c->tok = T_EOF;
            return;
        }
        buf[n] = 0;
        memcpy(c->tok_text, buf, (size_t)n + 1);
        c->tok = T_STR;
        c->at = i + 1;
        return;
    }
    if (isdigit((unsigned char)s[i])) {
        char* stop = NULL;
        c->tok_num = strtod(s + i, &stop);
        c->tok = T_NUM;
        c->at = (int)(stop - s);
        return;
    }
    if (isalpha((unsigned char)s[i]) || s[i] == '_') {
        int n = 0;
        while (isalnum((unsigned char)s[i]) || s[i] == '_') {
            if (n + 1 < (int)sizeof c->tok_text) c->tok_text[n++] = s[i];
            i++;
        }
        c->tok_text[n] = 0;
        c->tok = keyword(c->tok_text);
        c->at = i;
        return;
    }
    c->at = i + 1;
    oops(c, "unexpected character");
    c->tok = T_EOF;
}

static Node* node_at(Comp* c, int id) { return &c->nodes[id]; }

static int node_new(Comp* c, int kind) {
    Node* node;
    int id;
    if (c->nnodes >= (int)(sizeof c->nodes / sizeof c->nodes[0])) {
        oops(c, "script is too large");
        return 0;
    }
    id = c->nnodes++;
    node = &c->nodes[id];
    memset(node, 0, sizeof *node);
    node->kind = kind;
    node->line = c->tok_line;
    return id;
}

static void expect(Comp* c, int tok, const char* msg) {
    if (c->failed) return;
    if (c->tok != tok) {
        oops(c, msg);
        return;
    }
    lex(c);
}

static int parse_expr(Comp* c);
static int parse_block(Comp* c, int (*stop)(int));

static int stops_end(int tok) { return tok == T_END || tok == T_EOF; }
static int stops_if(int tok) { return tok == T_ELSEIF || tok == T_ELSE || tok == T_END || tok == T_EOF; }
static int stops_do(int tok) { return tok == T_END || tok == T_EOF; }

static int make_bin(Comp* c, int op, int left, int right) {
    int id = node_new(c, N_BIN);
    if (!id) return 0;
    node_at(c, id)->aux = op;
    node_at(c, id)->kid = left;
    if (left) node_at(c, left)->next = right;
    return id;
}

static int make_un(Comp* c, int op, int kid) {
    int id = node_new(c, N_UN);
    if (!id) return 0;
    node_at(c, id)->aux = op;
    node_at(c, id)->kid = kid;
    return id;
}

static void copy_name(Comp* c, char* dst, const char* src) {
    snprintf(dst, DS_NAME, "%s", src);
    if (strlen(src) >= DS_NAME) oops(c, "name is too long");
}

static int parse_args(Comp* c, int* argc) {
    int first = 0;
    int prev = 0;
    *argc = 0;
    if (c->tok == T_RP) return 0;
    for (;;) {
        int arg = parse_expr(c);
        if (!arg) return 0;
        if (!first) first = arg;
        else node_at(c, prev)->next = arg;
        prev = arg;
        (*argc)++;
        if (*argc > DS_MAX_ARG) {
            oops(c, "too many arguments");
            return 0;
        }
        if (c->tok == T_COMMA) {
            lex(c);
            continue;
        }
        break;
    }
    return first;
}

static int parse_call(Comp* c, const char* name) {
    int id;
    int argc = 0;
    int args;
    int builtin;
    int arity = 0;
    int native = 0;
    expect(c, T_LP, "expected '('");
    args = parse_args(c, &argc);
    expect(c, T_RP, "expected ')'");
    if (c->failed) return 0;
    id = node_new(c, N_CALL);
    if (!id) return 0;
    copy_name(c, node_at(c, id)->text, name);
    node_at(c, id)->aux = argc;
    node_at(c, id)->kid = args;
    builtin = ds_builtin_lookup(name, &arity, &native);
    if (builtin) {
        if (arity != argc) {
            oops(c, "wrong number of arguments");
            return 0;
        }
        node_at(c, id)->aux2 = builtin;
    } else if (strncmp(name, "ds", 2) == 0) {
        oops(c, "unknown ds call");
        return 0;
    }
    (void)native;
    return id;
}

static int parse_primary(Comp* c) {
    int id;
    if (c->failed) return 0;
    if (c->tok == T_NUM) {
        id = node_new(c, N_NUM);
        if (!id) return 0;
        node_at(c, id)->num = c->tok_num;
        lex(c);
        return id;
    }
    if (c->tok == T_STR) {
        id = node_new(c, N_STR);
        if (!id) return 0;
        if (strlen(c->tok_text) >= sizeof node_at(c, id)->text) {
            oops(c, "string constant is too long");
            return 0;
        }
        memcpy(node_at(c, id)->text, c->tok_text, strlen(c->tok_text) + 1);
        lex(c);
        return id;
    }
    if (c->tok == T_TRUE || c->tok == T_FALSE) {
        id = node_new(c, N_BOOL);
        if (!id) return 0;
        node_at(c, id)->aux = c->tok == T_TRUE;
        lex(c);
        return id;
    }
    if (c->tok == T_SELF) {
        id = node_new(c, N_SELF);
        lex(c);
        return id;
    }
    if (c->tok == T_IDENT) {
        char name[DS_NAME];
        copy_name(c, name, c->tok_text);
        lex(c);
        if (c->tok == T_LP) return parse_call(c, name);
        id = node_new(c, N_LOAD);
        if (!id) return 0;
        copy_name(c, node_at(c, id)->text, name);
        return id;
    }
    if (c->tok == T_LP) {
        int inner;
        lex(c);
        inner = parse_expr(c);
        expect(c, T_RP, "expected ')'");
        return inner;
    }
    oops(c, "expected an expression");
    return 0;
}

static int parse_unary(Comp* c) {
    if (c->tok == T_NOT) {
        lex(c);
        return make_un(c, OP_NOT, parse_unary(c));
    }
    if (c->tok == T_MINUS) {
        lex(c);
        return make_un(c, OP_NEG, parse_unary(c));
    }
    return parse_primary(c);
}

static int parse_mul(Comp* c) {
    int left = parse_unary(c);
    while (!c->failed && (c->tok == T_STAR || c->tok == T_SLASH)) {
        int op = c->tok == T_STAR ? OP_MUL : OP_DIV;
        int right;
        lex(c);
        right = parse_unary(c);
        left = make_bin(c, op, left, right);
    }
    return left;
}

static int parse_add(Comp* c) {
    int left = parse_mul(c);
    while (!c->failed && (c->tok == T_PLUS || c->tok == T_MINUS)) {
        int op = c->tok == T_PLUS ? OP_ADD : OP_SUB;
        int right;
        lex(c);
        right = parse_mul(c);
        left = make_bin(c, op, left, right);
    }
    return left;
}

static int parse_cmp(Comp* c) {
    int left = parse_add(c);
    if (c->tok == T_EQEQ || c->tok == T_NE || c->tok == T_LT || c->tok == T_GT || c->tok == T_LE || c->tok == T_GE) {
        int op = OP_EQ;
        int right;
        if (c->tok == T_NE) op = OP_NE;
        else if (c->tok == T_LT) op = OP_LT;
        else if (c->tok == T_GT) op = OP_GT;
        else if (c->tok == T_LE) op = OP_LE;
        else if (c->tok == T_GE) op = OP_GE;
        lex(c);
        right = parse_add(c);
        left = make_bin(c, op, left, right);
    }
    return left;
}

static int parse_and(Comp* c) {
    int left = parse_cmp(c);
    while (!c->failed && c->tok == T_AND) {
        int right;
        lex(c);
        right = parse_cmp(c);
        left = make_bin(c, BIN_AND, left, right);
    }
    return left;
}

static int parse_expr(Comp* c) {
    int left = parse_and(c);
    while (!c->failed && c->tok == T_OR) {
        int right;
        lex(c);
        right = parse_and(c);
        left = make_bin(c, BIN_OR, left, right);
    }
    return left;
}

static int parse_stmt(Comp* c);

static int parse_block(Comp* c, int (*stop)(int)) {
    int first = 0;
    int prev = 0;
    int block = node_new(c, N_BLOCK);
    if (!block) return 0;
    while (!c->failed && !stop(c->tok)) {
        int stmt = parse_stmt(c);
        if (!stmt) break;
        if (!first) first = stmt;
        else node_at(c, prev)->next = stmt;
        prev = stmt;
    }
    node_at(c, block)->kid = first;
    return block;
}

static int parse_if(Comp* c) {
    int id;
    int cond;
    int then_block;
    int tail = 0;
    expect(c, T_IF, "expected if");
    cond = parse_expr(c);
    expect(c, T_THEN, "expected then");
    then_block = parse_block(c, stops_if);
    if (c->tok == T_ELSEIF) {
        c->tok = T_IF;
        tail = parse_if(c);
    } else if (c->tok == T_ELSE) {
        lex(c);
        tail = parse_block(c, stops_end);
        expect(c, T_END, "expected end");
    } else {
        expect(c, T_END, "expected end");
    }
    id = node_new(c, N_IF);
    if (!id) return 0;
    node_at(c, id)->kid = cond;
    if (cond) node_at(c, cond)->next = then_block;
    if (then_block) node_at(c, then_block)->next = tail;
    return id;
}

static int parse_stmt(Comp* c) {
    int id;
    if (c->failed) return 0;
    if (c->tok == T_LET) {
        lex(c);
        if (c->tok != T_IDENT) {
            oops(c, "expected a name");
            return 0;
        }
        id = node_new(c, N_LET);
        if (!id) return 0;
        copy_name(c, node_at(c, id)->text, c->tok_text);
        lex(c);
        expect(c, T_EQ, "expected '='");
        node_at(c, id)->kid = parse_expr(c);
        return id;
    }
    if (c->tok == T_IF) return parse_if(c);
    if (c->tok == T_WHILE) {
        int cond;
        int body;
        lex(c);
        cond = parse_expr(c);
        expect(c, T_DO, "expected do");
        body = parse_block(c, stops_do);
        expect(c, T_END, "expected end");
        id = node_new(c, N_WHILE);
        if (!id) return 0;
        node_at(c, id)->kid = cond;
        if (cond) node_at(c, cond)->next = body;
        return id;
    }
    if (c->tok == T_FOR) {
        int from;
        int to;
        int body;
        lex(c);
        if (c->tok != T_IDENT) {
            oops(c, "expected a name");
            return 0;
        }
        id = node_new(c, N_FOR);
        if (!id) return 0;
        copy_name(c, node_at(c, id)->text, c->tok_text);
        lex(c);
        expect(c, T_EQ, "expected '='");
        from = parse_expr(c);
        expect(c, T_TO, "expected to");
        to = parse_expr(c);
        expect(c, T_DO, "expected do");
        body = parse_block(c, stops_do);
        expect(c, T_END, "expected end");
        node_at(c, id)->kid = from;
        if (from) node_at(c, from)->next = to;
        if (to) node_at(c, to)->next = body;
        return id;
    }
    if (c->tok == T_RETURN) {
        lex(c);
        id = node_new(c, N_RETURN);
        if (!id) return 0;
        if (c->tok != T_END && c->tok != T_ELSEIF && c->tok != T_ELSE && c->tok != T_EOF) {
            int mark = c->tok;
            if (mark == T_FN) {
                node_at(c, id)->kid = 0;
            } else {
                node_at(c, id)->kid = parse_expr(c);
            }
        }
        return id;
    }
    if (c->tok == T_IDENT) {
        char name[DS_NAME];
        copy_name(c, name, c->tok_text);
        lex(c);
        if (c->tok == T_EQ) {
            lex(c);
            id = node_new(c, N_STORE);
            if (!id) return 0;
            copy_name(c, node_at(c, id)->text, name);
            node_at(c, id)->kid = parse_expr(c);
            return id;
        }
        if (c->tok == T_LP) {
            int call = parse_call(c, name);
            id = node_new(c, N_EXPR);
            if (!id) return 0;
            node_at(c, id)->kid = call;
            return id;
        }
        oops(c, "expected a call or '='");
        return 0;
    }
    oops(c, "expected a statement");
    return 0;
}

static int parse_func(Comp* c) {
    int id;
    int params = 0;
    int prev = 0;
    int arity = 0;
    int body;
    expect(c, T_FN, "expected fn");
    if (c->tok != T_IDENT) {
        oops(c, "expected a function name");
        return 0;
    }
    id = node_new(c, N_FUNC);
    if (!id) return 0;
    copy_name(c, node_at(c, id)->text, c->tok_text);
    lex(c);
    expect(c, T_LP, "expected '('");
    if (c->tok != T_RP) {
        for (;;) {
            int param;
            if (c->tok != T_IDENT) {
                oops(c, "expected a parameter");
                return 0;
            }
            param = node_new(c, N_PARAM);
            if (!param) return 0;
            copy_name(c, node_at(c, param)->text, c->tok_text);
            lex(c);
            if (!params) params = param;
            else node_at(c, prev)->next = param;
            prev = param;
            arity++;
            if (c->tok == T_COMMA) {
                lex(c);
                continue;
            }
            break;
        }
    }
    expect(c, T_RP, "expected ')'");
    body = parse_block(c, stops_end);
    expect(c, T_END, "expected end");
    node_at(c, id)->kid = params;
    node_at(c, id)->aux = body;
    node_at(c, id)->aux2 = arity;
    return id;
}

static int find_local(Comp* c, const char* name) {
    int i;
    for (i = 0; i < c->nlocals; i++) {
        if (strcmp(c->locals[i], name) == 0) return i;
    }
    return -1;
}

static int add_local(Comp* c, const char* name, int unique) {
    int have = find_local(c, name);
    if (have >= 0) {
        if (unique) oops(c, "name is already declared");
        return have;
    }
    if (c->nlocals >= DS_MAX_LOCAL) {
        oops(c, "too many locals");
        return -1;
    }
    snprintf(c->locals[c->nlocals], DS_NAME, "%s", name);
    return c->nlocals++;
}

static void declare_block(Comp* c, int id);

static void declare_stmt(Comp* c, int id) {
    Node* node;
    if (!id || c->failed) return;
    node = node_at(c, id);
    switch (node->kind) {
    case N_LET:
        node->aux = add_local(c, node->text, 1);
        break;
    case N_FOR: {
        char hidden[DS_NAME];
        int body = 0;
        node->aux = add_local(c, node->text, 0);
        snprintf(hidden, sizeof hidden, "$%d", id);
        node->aux2 = add_local(c, hidden, 1);
        if (node->kid && node_at(c, node->kid)->next) body = node_at(c, node_at(c, node->kid)->next)->next;
        declare_stmt(c, body);
        break;
    }
    case N_IF:
        if (node->kid && node_at(c, node->kid)->next) {
            int then_block = node_at(c, node->kid)->next;
            declare_stmt(c, then_block);
            declare_stmt(c, node_at(c, then_block)->next);
        }
        break;
    case N_WHILE:
        if (node->kid) declare_stmt(c, node_at(c, node->kid)->next);
        break;
    case N_BLOCK:
        declare_block(c, node->kid);
        break;
    default:
        break;
    }
}

static void declare_block(Comp* c, int id) {
    while (id && !c->failed) {
        declare_stmt(c, id);
        id = node_at(c, id)->next;
    }
}

static int emit(Comp* c, int op, int a, int b) {
    DsFunc* func = c->cur;
    int ip;
    if (!func || func->ncode >= DS_MAX_CODE) {
        oops(c, "function is too long");
        return 0;
    }
    ip = func->ncode++;
    func->code[ip].op = (uint16_t)op;
    func->code[ip].a = (uint16_t)a;
    func->code[ip].b = (uint16_t)b;
    return ip;
}

static int here(Comp* c) { return c->cur->ncode; }

static void patch(Comp* c, int at, int target) { c->cur->code[at].a = (uint16_t)target; }

static int const_num(Comp* c, double n) {
    int i;
    DsProgram* prog = c->prog;
    for (i = 0; i < prog->nconst; i++) {
        if (prog->consts[i].kind == DS_NUM && prog->consts[i].n == n) return i;
    }
    if (prog->nconst >= DS_MAX_CONST) {
        oops(c, "too many constants");
        return 0;
    }
    ds_set_num(&prog->consts[prog->nconst], n);
    return prog->nconst++;
}

static int const_str(Comp* c, const char* text) {
    int i;
    DsProgram* prog = c->prog;
    for (i = 0; i < prog->nconst; i++) {
        if (prog->consts[i].kind == DS_STR && strcmp(prog->consts[i].s, text) == 0) return i;
    }
    if (prog->nconst >= DS_MAX_CONST) {
        oops(c, "too many constants");
        return 0;
    }
    if (ds_set_str(&prog->consts[prog->nconst], text) != 0) {
        oops(c, "out of memory");
        return 0;
    }
    prog->consts[prog->nconst].owned = 1;
    return prog->nconst++;
}

static void emit_expr(Comp* c, int id);
static void emit_block(Comp* c, int id);

static void emit_expr(Comp* c, int id) {
    Node* node;
    if (!id || c->failed) return;
    node = node_at(c, id);
    switch (node->kind) {
    case N_NUM:
        emit(c, OP_CONST, const_num(c, node->num), 0);
        break;
    case N_STR:
        emit(c, OP_CONST, const_str(c, node->text), 0);
        break;
    case N_BOOL:
        emit(c, node->aux ? OP_TRUE : OP_FALSE, 0, 0);
        break;
    case N_SELF:
        emit(c, OP_SELF, 0, 0);
        break;
    case N_LOAD: {
        int slot = find_local(c, node->text);
        if (slot < 0) {
            oops(c, "unknown name");
            return;
        }
        emit(c, OP_LOAD, slot, 0);
        break;
    }
    case N_UN:
        emit_expr(c, node->kid);
        emit(c, node->aux, 0, 0);
        break;
    case N_BIN: {
        int left = node->kid;
        int right = left ? node_at(c, left)->next : 0;
        if (node->aux == BIN_AND) {
            int hole;
            emit_expr(c, left);
            emit(c, OP_DUP, 0, 0);
            hole = emit(c, OP_JMP_UNLESS, 0, 0);
            emit(c, OP_POP, 0, 0);
            emit_expr(c, right);
            patch(c, hole, here(c));
        } else if (node->aux == BIN_OR) {
            int hole;
            emit_expr(c, left);
            emit(c, OP_DUP, 0, 0);
            hole = emit(c, OP_JMP_IF, 0, 0);
            emit(c, OP_POP, 0, 0);
            emit_expr(c, right);
            patch(c, hole, here(c));
        } else {
            emit_expr(c, left);
            emit_expr(c, right);
            emit(c, node->aux, 0, 0);
        }
        break;
    }
    case N_CALL: {
        int arg = node->kid;
        int index;
        while (arg) {
            emit_expr(c, arg);
            arg = node_at(c, arg)->next;
        }
        if (node->aux2) {
            emit(c, OP_BUILTIN, node->aux2, node->aux);
            break;
        }
        index = ds_find(c->prog, node->text);
        if (index < 0) {
            oops(c, "unknown function");
            return;
        }
        if (c->prog->funcs[index].arity != node->aux) {
            oops(c, "wrong number of arguments");
            return;
        }
        emit(c, OP_CALL, index, node->aux);
        break;
    }
    default:
        oops(c, "cannot evaluate that");
        break;
    }
}

static void emit_stmt(Comp* c, int id) {
    Node* node;
    if (!id || c->failed) return;
    node = node_at(c, id);
    switch (node->kind) {
    case N_LET:
    case N_STORE: {
        int slot = find_local(c, node->text);
        if (slot < 0) {
            oops(c, "unknown name");
            return;
        }
        emit_expr(c, node->kid);
        emit(c, OP_STORE, slot, 0);
        break;
    }
    case N_EXPR:
        emit_expr(c, node->kid);
        emit(c, OP_POP, 0, 0);
        break;
    case N_RETURN:
        if (node->kid) emit_expr(c, node->kid);
        else emit(c, OP_NULL, 0, 0);
        emit(c, OP_RET, 0, 0);
        break;
    case N_IF: {
        int cond = node->kid;
        int then_block = cond ? node_at(c, cond)->next : 0;
        int tail = then_block ? node_at(c, then_block)->next : 0;
        int unless;
        int jump = -1;
        emit_expr(c, cond);
        unless = emit(c, OP_JMP_UNLESS, 0, 0);
        emit_stmt(c, then_block);
        if (tail) jump = emit(c, OP_JMP, 0, 0);
        patch(c, unless, here(c));
        if (tail) {
            emit_stmt(c, tail);
            patch(c, jump, here(c));
        }
        break;
    }
    case N_WHILE: {
        int start = here(c);
        int cond = node->kid;
        int body = cond ? node_at(c, cond)->next : 0;
        int unless;
        emit_expr(c, cond);
        unless = emit(c, OP_JMP_UNLESS, 0, 0);
        emit_block(c, body);
        emit(c, OP_JMP, start, 0);
        patch(c, unless, here(c));
        break;
    }
    case N_FOR: {
        int from = node->kid;
        int to = from ? node_at(c, from)->next : 0;
        int body = to ? node_at(c, to)->next : 0;
        int start;
        int unless;
        emit_expr(c, from);
        emit(c, OP_STORE, node->aux, 0);
        emit_expr(c, to);
        emit(c, OP_STORE, node->aux2, 0);
        start = here(c);
        emit(c, OP_LOAD, node->aux, 0);
        emit(c, OP_LOAD, node->aux2, 0);
        emit(c, OP_LE, 0, 0);
        unless = emit(c, OP_JMP_UNLESS, 0, 0);
        emit_block(c, body);
        emit(c, OP_LOAD, node->aux, 0);
        emit(c, OP_CONST, const_num(c, 1), 0);
        emit(c, OP_ADD, 0, 0);
        emit(c, OP_STORE, node->aux, 0);
        emit(c, OP_JMP, start, 0);
        patch(c, unless, here(c));
        break;
    }
    case N_BLOCK:
        emit_block(c, node->kid);
        break;
    default:
        break;
    }
}

static void emit_block(Comp* c, int id) {
    while (id && !c->failed) {
        emit_stmt(c, id);
        id = node_at(c, id)->next;
    }
}

static void prepare_func(Comp* c, int id) {
    Node* node = node_at(c, id);
    DsFunc* func;
    int i;
    if (strlen(node->text) >= DS_NAME) {
        oops(c, "name is too long");
        return;
    }
    if (c->prog->nfunc >= DS_MAX_FUNC) {
        oops(c, "too many functions");
        return;
    }
    for (i = 0; i < c->prog->nfunc; i++) {
        if (strcmp(c->prog->funcs[i].name, node->text) == 0) {
            oops(c, "function is already declared");
            return;
        }
    }
    func = &c->prog->funcs[c->prog->nfunc];
    memset(func, 0, sizeof *func);
    memcpy(func->name, node->text, strlen(node->text) + 1);
    func->arity = node->aux2;
    c->prog->nfunc++;
}

static void emit_func(Comp* c, int index, int id) {
    Node* node = node_at(c, id);
    DsFunc* func = &c->prog->funcs[index];
    int param;
    c->cur = func;
    c->nlocals = 0;
    for (param = node->kid; param; param = node_at(c, param)->next) {
        if (node_at(c, param)->kind != N_PARAM) break;
        add_local(c, node_at(c, param)->text, 1);
    }
    declare_block(c, node->aux);
    func->nlocals = c->nlocals;
    emit_block(c, node->aux);
    emit(c, OP_NULL, 0, 0);
    emit(c, OP_RET, 0, 0);
}

int ds_find(const DsProgram* program, const char* name) {
    int i;
    if (!program || !name) return -1;
    for (i = 0; i < program->nfunc; i++) {
        if (strcmp(program->funcs[i].name, name) == 0) return i;
    }
    return -1;
}

void ds_program_free(DsProgram* program) {
    int i;
    if (!program) return;
    for (i = 0; i < program->nconst; i++) ds_value_free(&program->consts[i]);
    free(program);
}

DsProgram* ds_compile(const char* source, char* err, int err_len) {
    Comp* c;
    DsProgram* prog;
    int i;
    if (err && err_len > 0) err[0] = 0;
    if (!source) {
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "missing source");
        return NULL;
    }
    c = calloc(1, sizeof *c);
    prog = calloc(1, sizeof *prog);
    if (!c || !prog) {
        free(c);
        free(prog);
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "out of memory");
        return NULL;
    }
    c->src = source;
    c->line = 1;
    c->nnodes = 1;
    c->prog = prog;
    c->err = err;
    c->err_len = err_len;
    lex(c);
    while (!c->failed && c->tok != T_EOF) {
        int func;
        if (c->tok != T_FN) {
            oops(c, "code belongs in a function");
            break;
        }
        func = parse_func(c);
        if (!func || c->nfuncs >= DS_MAX_FUNC) {
            if (!c->failed) oops(c, "too many functions");
            break;
        }
        c->funcs[c->nfuncs++] = func;
    }
    if (!c->failed) {
        for (i = 0; i < c->nfuncs; i++) prepare_func(c, c->funcs[i]);
    }
    if (!c->failed) {
        for (i = 0; i < c->nfuncs; i++) emit_func(c, i, c->funcs[i]);
    }
    if (c->failed) {
        ds_program_free(prog);
        prog = NULL;
    }
    free(c);
    return prog;
}
