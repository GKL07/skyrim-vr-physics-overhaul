#define HOST_TEST
#include "../src/grip.c"

static double original[]={0,500,0.03,0.03,1.2};
static double config[COUNT];
static int fault=-1;
static int build=HIGGS_11010;
static Byte weapon[512], second[512], right[128], left[128];
static void *hand[2];
static Task *queued;
static Frame pre,post;
static void (*callback)(Message*);
static void queue(Task *t) { assert(!queued); queued=t; }
static void flush(void) {
    assert(queued);
    queued->methods->run(queued);
    queued->methods->dispose(queued);
    queued=NULL;
}
static int indexOf(const char *key) {
    for (int i=0;i<COUNT;i++) if (!strcmp(key,settings[i].key)) return i;
    assert(0);
    return -1;
}
static bool get(Higgs *api,const char *key,double *out) {
    (void)api;
    *out=config[indexOf(key)];
    return true;
}
static bool set(Higgs *api,const char *key,double value) {
    (void)api;
    int i=indexOf(key);
    if (i==fault) return false;
    config[i]=value;
    return true;
}
static void *held(Higgs *api,bool l) { (void)api; return hand[l]; }
static U32 version(Higgs *api) { (void)api; return build; }
static void onPre(Higgs *api,Frame f) { (void)api; pre=f; }
static void onPost(Higgs *api,Frame f) { (void)api; post=f; }
static Higgs *getApi(U32 revision) {
    static const struct HiggsMethods v={
        .build=version,.held=held,.before=onPre,.after=onPost,.read=get,.write=set
    };
    static Higgs mock={&v};
    assert(revision==1);
    return &mock;
}
static bool listen(U32 id,const char *source,void (*fn)(Message*)) {
    assert(id==72 && !strcmp(source,"SKSE"));
    callback=fn;
    return true;
}
static bool dispatch(U32 id,U32 type,void *arg,U32 bytes,const char *name) {
    assert(id==72 && type==0xf9279a57 && bytes==8 && !strcmp(name,"HIGGS"));
    *(Higgs *(**)(U32))arg=getApi;
    return true;
}
static U32 handle(void) { return 72; }
static void *query(U32 id) {
    static Tasks t={2,queue};
    static Messaging m={2,listen,dispatch};
    assert(id==4 || id==5);
    return id==4 ? (void*)&t : (void*)&m;
}
static void attach(Byte *ref,Byte *form,int k) {
    ref[0x1a]=0x3d;
    memcpy(ref+0x40,&form,sizeof form);
    form[0x1a]=WEAPON;
    form[0x19d]=k;
}
static void clean(void) { assert(!memcmp(original,config,sizeof config)); }
static void frames(int n) {
    while (n--) { pre();post();clean(); }
}
static void send(U32 type) { callback(&(Message){"SKSE",type,0,(void*)1}); }
int main(void) {
    Info info;
    Skse sk={.query=query,.handle=handle};
    assert(!SKSEPlugin_Query(&sk,&info) && !SKSEPlugin_Load(&sk));
    sk.runtime=0x010400f1;
    assert(SKSEPlugin_Query(&sk,&info) && info.pluginVersion==4 && SKSEPlugin_Load(&sk));
    assert(enabled && mode==1);
    memcpy(config,original,sizeof config);
    build--;send(1);assert(!pre && !post);
    build++;send(1);assert(pre && post);
    frames(2);assert(!queued);
    send(3);frames(179);assert(!queued);
    pre();assert(config[PHYSICS]==1 && config[FORCE]==500);post();clean();
    flush();assert(strstr(shown,"ON"));
    attach(right,weapon,1);hand[0]=right;
    pre();assert(config[THROW]==2.5 && config[FORCE]==55 && config[ANGLE]<0.02 && config[LINEAR]<0.02);
    post();clean();flush();assert(strstr(shown,"blade"));
    frames(10);assert(!queued);
    keyDown=true;pre();clean();post();flush();assert(strstr(shown,"OFF"));
    frames(30);assert(!enabled);
    keyDown=false;frames(1);keyDown=true;frames(1);assert(enabled);flush();keyDown=false;
    frames(1);if (queued) flush();
    attach(left,second,7);hand[1]=left;mode=2;
    pre();assert(config[THROW]==1.2 && config[FORCE]==500);post();clean();
    second[0x19d]=9;pre();assert(config[THROW]==1.2);post();clean();
    second[0x19d]=4;pre();assert(config[THROW]==2.5 && config[FORCE]==500);post();clean();
    left[0x1a]=0x3e;pre();assert(config[THROW]==1.2);post();clean();
    hand[1]=NULL;mode=0;pre();assert(config[FORCE]==55 && config[THROW]==1.2);post();clean();
    mode=1;pre();config[THROW]=3.5;post();assert(config[THROW]==3.5);
    pre();assert(config[THROW]==3.5);post();config[THROW]=1.2;clean();
    pre();send(2);clean();frames(10);
    send(7);frames(180);shown=NULL;send(2);flush();assert(!shown);
    send(3);frames(180);flush();
    fault=LINEAR;pre();assert(failed);clean();post();frames(10);
    puts("PASS: grip toggle, HUD, dual grips, bow exclusions, settings rollback and game reloads");
}
