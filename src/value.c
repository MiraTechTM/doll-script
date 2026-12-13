#include "ds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ds_set_null(DsValue* value) { memset(value, 0, sizeof *value); }

void ds_set_bool(DsValue* value, int bit) {
    memset(value, 0, sizeof *value);
    value->kind = DS_BOOL;
    value->b = bit ? 1 : 0;
}

void ds_set_num(DsValue* value, double n) {
    memset(value, 0, sizeof *value);
    value->kind = DS_NUM;
    value->n = n;
}

void ds_set_vec(DsValue* value, float x, float y, float z) {
    memset(value, 0, sizeof *value);
    value->kind = DS_VEC;
    value->v[0] = x;
    value->v[1] = y;
    value->v[2] = z;
}

int ds_set_str(DsValue* value, const char* text) {
    char* copy;
    memset(value, 0, sizeof *value);
    copy = strdup(text ? text : "");
    if (!copy) return -1;
    value->kind = DS_STR;
    value->owned = 1;
    value->s = copy;
    return 0;
}

void ds_value_free(DsValue* value) {
    if (!value) return;
    if (value->kind == DS_STR && value->owned) free(value->s);
    memset(value, 0, sizeof *value);
}

void ds_value_copy(DsValue* dst, const DsValue* src) {
    *dst = *src;
    if (src->kind == DS_STR) {
        dst->s = strdup(src->s ? src->s : "");
        dst->owned = dst->s ? 1 : 0;
    }
}

int ds_truth(const DsValue* value) {
    if (!value) return 0;
    switch (value->kind) {
    case DS_BOOL:
        return value->b != 0;
    case DS_NUM:
        return value->n != 0.0;
    case DS_STR:
        return value->s && value->s[0];
    case DS_VEC:
        return 1;
    default:
        return 0;
    }
}

int ds_equal(const DsValue* a, const DsValue* b) {
    if (a->kind != b->kind) return 0;
    switch (a->kind) {
    case DS_NULL:
        return 1;
    case DS_BOOL:
        return a->b == b->b;
    case DS_NUM:
        return a->n == b->n;
    case DS_STR:
        return strcmp(a->s ? a->s : "", b->s ? b->s : "") == 0;
    case DS_VEC:
        return a->v[0] == b->v[0] && a->v[1] == b->v[1] && a->v[2] == b->v[2];
    default:
        return 0;
    }
}
