#ifndef DOLL_DS_H
#define DOLL_DS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Doll Script. Source compiles to bytecode. Built-ins start with ds.
   The VM does not own the world. A host answers the calls that touch it. */

enum {
    DS_NULL = 0,
    DS_BOOL = 1,
    DS_NUM = 2,
    DS_STR = 3,
    DS_VEC = 4
};

typedef struct DsValue {
    uint8_t kind;
    uint8_t owned;
    union {
        int b;
        double n;
        char* s;
        float v[3];
    };
} DsValue;

/* Host calls. Ids under 100 are the host. Ids from 100 are math in the VM. */
enum {
    DS_SAY = 1,
    DS_WHISPER,
    DS_SHOUT,
    DS_SPAWN,
    DS_DESPAWN,
    DS_SET_POS,
    DS_SET_ROT,
    DS_SET_SCALE,
    DS_SET_STANCE,
    DS_POS,
    DS_ROT,
    DS_SCALE,
    DS_STANCE,
    DS_LOOP_SOUND,
    DS_PLAY_SOUND,
    DS_STOP_SOUND,
    DS_TEXT2D,
    DS_TEXT3D,
    DS_CLEAR_TEXT,
    DS_REGION,
    DS_SET_REGION,
    DS_PARCEL,
    DS_SET_ANIM,
    DS_ANIM,
    DS_CLOCK,
    DS_SPEAKING,
    DS_CHAPTER,
    DS_MOUTH,
    DS_SPEAKER,
    DS_IMPORT_PACK,
    DS_SET_CAMERA,
    DS_CAMERA,
    DS_CAMERA_YAW,
    DS_CAMERA_PITCH,
    DS_ATTACH,
    DS_HOLD,
    DS_ATTACH_POINT,
    DS_HOLDS,
    DS_HAND,
    DS_HAND_POS,
    DS_SET_POSE,
    DS_POSE,
    DS_WEARER,
    DS_MAKE_VEC = 100,
    DS_MAG,
    DS_DIST,
    DS_LERP,
    DS_CLAMP,
    DS_FLOOR,
    DS_CEIL,
    DS_ROUND,
    DS_ABS,
    DS_MIN,
    DS_MAX,
    DS_SQRT
};

typedef struct DsHost {
    void* user;
    int (*builtin)(void* user, int id, int argc, DsValue* args, DsValue* out, char* err, int err_len);
} DsHost;

typedef struct DsProgram DsProgram;

DsProgram* ds_compile(const char* source, char* err, int err_len);
void ds_program_free(DsProgram* program);
int ds_find(const DsProgram* program, const char* name);
int ds_call(DsProgram* program, int func, DsHost* host, const char* self_name, DsValue* result, char* err,
            int err_len);

void ds_value_free(DsValue* value);
void ds_value_copy(DsValue* dst, const DsValue* src);
int ds_truth(const DsValue* value);
int ds_equal(const DsValue* a, const DsValue* b);
void ds_set_null(DsValue* value);
void ds_set_bool(DsValue* value, int bit);
void ds_set_num(DsValue* value, double n);
void ds_set_vec(DsValue* value, float x, float y, float z);
/* Copies the text. The value owns the copy. */
int ds_set_str(DsValue* value, const char* text);

int ds_builtin_lookup(const char* name, int* arity, int* native);

#ifdef __cplusplus
}
#endif

#endif
