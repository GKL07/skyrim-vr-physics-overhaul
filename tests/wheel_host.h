#include <stdio.h>
#include <assert.h>
#define EXPORT
static Byte module[0x3000000];
#define MODULE module
static int16_t countItems(void*,void*);
static void *lookup(U32);
#define COUNT countItems
#define RESOLVE lookup
static bool pressed;
static bool switchDown(void) { return pressed; }
static void paths(void) {}
static void note(const char *line) { puts(line); }
static void hud(const char *line) { (void)line; }
static U32 option(const wchar_t *key,U32 fallback) {
    if (*key=='P' || *key=='B' || *key=='D') return 1;
    if (*key=='L' && key[1]=='o') return 12;
    return fallback;
}
static uint64_t clockMs;
static uint64_t millis(void) { return clockMs; }
static void *listener;
static bool subscribe(void *sink) { listener=sink; return true; }
static void num(void *p,int off,U32 val) { memcpy((Byte*)p+off,&val,4); }
static void put(void *p,int off,void *val) { memcpy((Byte*)p+off,&val,8); }
static bool motion(void *node,unsigned type) {
    body(node)[0x160]=type;
    return true;
}
static void layer(void *node,unsigned type) { num(body(node),0x4c,type); }
static int poses;
static void place(void *ref,Pose pose) {
    poses++;
    memcpy((Byte*)root(ref)+0x7c,&pose,sizeof pose);
}

static void intern(const char **out,const char *text) { *out=text; }
static bool killed;
static bool dead(void *actor) { (void)actor;return killed; }
static void *enemyWeapon(void *actor);
static bool signalGraph(void *actor,const char **event);
