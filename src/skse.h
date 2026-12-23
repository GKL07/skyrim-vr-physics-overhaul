// Windows x64 ABI subset. See README for the exact upstream revisions.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef uint32_t U32;
typedef unsigned char Byte;
typedef void (*Frame)(void);
typedef struct { U32 version; const char *name; U32 pluginVersion; } Info;
typedef struct {
    U32 version, runtime, editorVersion, editor;
    void *(*query)(U32);
    U32 (*handle)(void);
} Skse;
typedef struct { const char *sender; U32 type, size; void *data; } Message;
typedef struct {
    U32 version;
    bool (*listen)(U32,const char*,void (*)(Message*));
    bool (*dispatch)(U32,U32,void*,U32,const char*);
} Messaging;
enum { VR_1415=0x010400F1, SKSE_MESSAGING=5 };
_Static_assert(sizeof(void*)==8 && offsetof(Skse,query)==16 && offsetof(Skse,handle)==24,"SKSE x64");
_Static_assert(offsetof(Messaging,listen)==8 && offsetof(Message,data)==16,"SKSE messaging");
_Static_assert(sizeof(Info)==24 && offsetof(Info,name)==8,"SKSE plugin metadata");
