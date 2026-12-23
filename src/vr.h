#pragma once
#include "higgs.h"

static Byte *image;
static void *player(void) {
    Byte *p=ptr(image,0x2feb9f0);
    return id(p)==0x14 && p[0x1a]==0x3e ? p : NULL;
}
static void *equipped(void *p, bool left) {
    void *process=p ? ptr(p,0xf0) : NULL;
    return process ? ptr(process,left ? 0xf0 : 0xf8) : NULL;
}

// InventoryChanges holds the actual worn instance, unlike an equipment
// snapshot. Only accept one list with worn, optional favorite and unique ID.
static bool plain(const Byte *bits,bool left) {
    if (!bits || bits[2]!=(left ? 0x80 : 0x40)) return false;
    for (int i=0;i<23;i++) {
        if (i==2) continue;
        unsigned allowed=i==9 ? 2u : i==19 ? 128u : 0u;
        if (bits[i] & ~allowed) return false;
    }
    return true;
}
typedef int16_t (*ItemCount)(void*,void*);
static void *singleList(void *p,void *form,ItemCount count) {
    void *extra=ptr(p,0x70);
    for (int i=0;extra && i<512;i++,extra=ptr(extra,8)) {
        if (ptr(extra,0)!=image+0x15a65d0) continue;
        void *changes=ptr(extra,16);
        if (!changes || ptr(changes,8)!=p || count(changes,form)!=1) return NULL;
        void *node=ptr(changes,0);
        for (int n=0;node && n<16384;n++,node=ptr(node,8)) {
            void *entry=ptr(node,0);
            if (!entry || ptr(entry,0)!=form) continue;
            void *lists=ptr(entry,8);
            if (!lists || ptr(lists,8)) return NULL;
            return ptr(lists,0);
        }
        break;
    }
    return NULL;
}
static inline void *instance(void *p,void *form,bool left,ItemCount count) {
    void *list=singleList(p,form,count);
    return list && plain(ptr(list,8),left) ? list : NULL;
}
// Actor::RemoveItem with the hidden handle result argument and kDropping.
// Same calling convention as HIGGS Hand::SpawnEquippedSelectedObject.
typedef void (*Remove)(void*,U32*,void*,int,int,void*,void*,void*,void*);
static U32 drop(void *p,void *form,void *list) {
    U32 handle=0;
    Remove remove=(Remove)ptr(ptr(p,0),8*0x56);
    remove(p,&handle,form,1,3,list,NULL,NULL,NULL);
    return handle;
}
typedef bool (*Resolve)(const U32*,void**);
static inline void *resolve(U32 handle) {
    void *ref=NULL;
    ((Resolve)(image+0x143180))(&handle,&ref);
    return ref;
}
// Balance the NiPointer returned by LookupReferenceByHandle.
static void release(void *ref) {
    if (!ref) return;
    Byte *obj=(Byte*)ref+0x20;
    U32 remaining=__atomic_sub_fetch((U32*)(obj+8),1,__ATOMIC_SEQ_CST);
    if (!(remaining & 0x3ff)) {
        typedef void (*DeleteThis)(void*);
        ((DeleteThis)ptr(ptr(obj,0),8))(obj);
    }
}
