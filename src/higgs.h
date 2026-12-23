#pragma once
#include "skse.h"

typedef struct Task Task;
struct Task { const struct TaskMethods *methods; };
struct TaskMethods { void (*run)(Task*); void (*dispose)(Task*); };
typedef struct { U32 version; void (*add)(Task*); } Tasks;

typedef struct Higgs Higgs;
struct Higgs { const struct HiggsMethods *api; };
struct HiggsMethods {
    U32 (*build)(Higgs*);
    Frame unused1[2];
    void (*onDrop)(Higgs*,void (*)(bool,void*));
    Frame unused4[3];
    void (*grab)(Higgs*,void*,bool);
    void *(*held)(Higgs*,bool);
    bool (*freeHand)(Higgs*,bool);
    Frame unused10[2];
    bool (*disabled)(Higgs*,bool);
    Frame unused13[3];
    bool (*twoHands)(Higgs*);
    Frame unused17[2];
    bool (*canGrab)(Higgs*,bool);
    Frame unused20[10];
    void (*before)(Higgs*,Frame);
    void (*after)(Higgs*,Frame);
    Frame unused32[4];
    // MS x64 member function returning NiTransform via hidden result buffer.
    void *(*getGrip)(Higgs*,void*,bool);
    void (*setGrip)(Higgs*,bool,const void*);
    bool (*read)(Higgs*,const char*,double*);
    bool (*write)(Higgs*,const char*,double);
};
_Static_assert(offsetof(struct HiggsMethods,write)==39*8,"HIGGS interface 001");
enum { HIGGS_11010=1101000, WEAPON=0x29,
       IRON_SWORD=0x12eb7, IRON_DAGGER=0x1397e };
static void *ptr(const void *base, size_t off) {
    void *value;
    __builtin_memcpy(&value,(const Byte*)base+off,sizeof value);
    return value;
}
static inline U32 number(const void *base, size_t off) {
    U32 value;
    __builtin_memcpy(&value,(const Byte*)base+off,sizeof value);
    return value;
}
static inline U32 id(const void *form) { return form ? number(form,0x14) : 0; }
static int weaponKind(const Byte *form) {
    return form && form[0x1a]==WEAPON ? form[0x19d] : -1;
}
