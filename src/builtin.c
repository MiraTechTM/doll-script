#include "ds.h"

#include <string.h>

typedef struct Builtin {
    const char* name;
    int id;
    int arity;
    int native;
} Builtin;

static const Builtin kBuiltins[] = {
    {"dsSay", DS_SAY, 1, 0},
    {"dsWhisper", DS_WHISPER, 1, 0},
    {"dsShout", DS_SHOUT, 1, 0},
    {"dsSpawn", DS_SPAWN, 1, 0},
    {"dsDespawn", DS_DESPAWN, 1, 0},
    {"dsSetPos", DS_SET_POS, 4, 0},
    {"dsSetRot", DS_SET_ROT, 4, 0},
    {"dsSetScale", DS_SET_SCALE, 4, 0},
    {"dsSetStance", DS_SET_STANCE, 2, 0},
    {"dsPos", DS_POS, 1, 0},
    {"dsRot", DS_ROT, 1, 0},
    {"dsScale", DS_SCALE, 1, 0},
    {"dsStance", DS_STANCE, 1, 0},
    {"dsLoopSound", DS_LOOP_SOUND, 1, 0},
    {"dsPlaySound", DS_PLAY_SOUND, 1, 0},
    {"dsStopSound", DS_STOP_SOUND, 1, 0},
    {"dsText2D", DS_TEXT2D, 4, 0},
    {"dsText3D", DS_TEXT3D, 5, 0},
    {"dsClearText", DS_CLEAR_TEXT, 1, 0},
    {"dsRegion", DS_REGION, 0, 0},
    {"dsSetRegion", DS_SET_REGION, 1, 0},
    {"dsParcel", DS_PARCEL, 2, 0},
    {"dsSetAnim", DS_SET_ANIM, 3, 0},
    {"dsAnim", DS_ANIM, 1, 0},
    {"dsClock", DS_CLOCK, 0, 0},
    {"dsSpeaking", DS_SPEAKING, 0, 0},
    {"dsChapter", DS_CHAPTER, 0, 0},
    {"dsMouth", DS_MOUTH, 0, 0},
    {"dsSpeaker", DS_SPEAKER, 0, 0},
    {"dsImportPack", DS_IMPORT_PACK, 2, 0},
    {"dsSetCamera", DS_SET_CAMERA, 5, 0},
    {"dsCamera", DS_CAMERA, 0, 0},
    {"dsCameraYaw", DS_CAMERA_YAW, 0, 0},
    {"dsCameraPitch", DS_CAMERA_PITCH, 0, 0},
    {"dsAttach", DS_ATTACH, 2, 0},
    {"dsHold", DS_HOLD, 2, 0},
    {"dsAttachPoint", DS_ATTACH_POINT, 1, 0},
    {"dsHolds", DS_HOLDS, 1, 0},
    {"dsHand", DS_HAND, 5, 0},
    {"dsHandPos", DS_HAND_POS, 2, 0},
    {"dsSetPose", DS_SET_POSE, 4, 0},
    {"dsPose", DS_POSE, 1, 0},
    {"dsWearer", DS_WEARER, 0, 0},
    {"dsVec", DS_MAKE_VEC, 3, 1},
    {"dsMag", DS_MAG, 1, 1},
    {"dsDist", DS_DIST, 2, 1},
    {"dsLerp", DS_LERP, 3, 1},
    {"dsClamp", DS_CLAMP, 3, 1},
    {"dsFloor", DS_FLOOR, 1, 1},
    {"dsCeil", DS_CEIL, 1, 1},
    {"dsRound", DS_ROUND, 1, 1},
    {"dsAbs", DS_ABS, 1, 1},
    {"dsMin", DS_MIN, 2, 1},
    {"dsMax", DS_MAX, 2, 1},
    {"dsSqrt", DS_SQRT, 1, 1},
};

int ds_builtin_lookup(const char* name, int* arity, int* native) {
    size_t i;
    if (!name) return 0;
    for (i = 0; i < sizeof kBuiltins / sizeof kBuiltins[0]; i++) {
        if (strcmp(kBuiltins[i].name, name) == 0) {
            if (arity) *arity = kBuiltins[i].arity;
            if (native) *native = kBuiltins[i].native;
            return kBuiltins[i].id;
        }
    }
    return 0;
}
