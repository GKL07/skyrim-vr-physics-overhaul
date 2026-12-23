#define HOST_TEST
#include "../src/startup.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *last;
static int count;
static void logStage(const char *line) { last=line; ++count; }
static void (*receive)(Message*);
static bool listen(U32 id,const char *sender,void (*cb)(Message*)) {
    assert(id==17 && !strcmp(sender,"SKSE"));
    receive=cb;
    return true;
}
static Messaging bus={.version=2,.listen=listen};
static void *query(U32 id) { assert(id==5); return &bus; }
static U32 handle(void) { return 17; }
int main(void) {
    Info info;
    Skse sk={.runtime=0x010400f0,.query=query,.handle=handle};
    assert(!SKSEPlugin_Query(&sk,&info) && !SKSEPlugin_Load(&sk));
    sk.runtime=0x010400f1;
    assert(SKSEPlugin_Query(&sk,&info) && info.pluginVersion==3);
    assert(SKSEPlugin_Load(&sk) && receive);
    const U32 sequence[]={0,1,6,8,2,3,2,3,7,4};
    const char *labels[]={"PostLoad","PostPostLoad","InputLoaded","DataLoaded",
        "PreLoadGame","PostLoadGame - no success flag","PreLoadGame",
        "PostLoadGame - success reported","NewGame","SaveGame"};
    for (size_t i=0;i<sizeof sequence/sizeof *sequence;i++) {
        int old=count;
        Message msg={"SKSE",sequence[i],0,i==5 ? NULL : (void*)1};
        receive(&msg);
        assert(count==old+1 && !strncmp(last,labels[i],strlen(labels[i])));
    }
    int old=count;
    receive(NULL);
    receive(&(Message){.type=99});
    assert(count==old);
    bus.listen=NULL;
    assert(!SKSEPlugin_Load(&sk));
    puts("PASS: diagnostic lifecycle, reload, unsupported runtime and missing messaging");
}
