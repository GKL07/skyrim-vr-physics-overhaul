#define HOST_TEST
#include "../src/plugin.c"
static Byte actor[256], process[256], extra[24], changes[16], node[16], entry[24],
    lists[16], list[16], bits[24], sword[512], bow[512], ref[128], other[128], table[1024];
static void put(void *b,int off,void *v) { memcpy((Byte*)b+off,&v,8); }
static void num(void *b,int off,U32 n) { memcpy((Byte*)b+off,&n,4); }
static void *hands[2];
static int count=1,drops,grabs;
static bool busy,fail;
static Task *pending;
static Frame pre,post;
static double factor=1.2;
static void (*callback)(Message*);
static U32 build(Higgs *x) { (void)x; return HIGGS_11010; }
static bool freeHand(Higgs *x,bool left) { (void)x; return !busy && !hands[left]; }
static bool disabled(Higgs *x,bool left) { (void)x;(void)left;return false; }
static bool twoHands(Higgs *x) { (void)x;return false; }
static void *held(Higgs *x,bool left) { (void)x;return hands[left]; }
static void grab(Higgs *x,void *r,bool left) {
    (void)x; assert(r==ref); grabs++; if(!fail) hands[left]=r;
}
static bool get(Higgs *x,const char *name,double *v) {
    (void)x;assert(!strcmp(name,setting)); *v=factor;return true;
}
static bool set(Higgs *x,const char *name,double v) {
    (void)x;assert(!strcmp(name,setting)); factor=v;return true;
}
static void first(Higgs *x,Frame f) { (void)x;pre=f; }
static void last(Higgs *x,Frame f) { (void)x;post=f; }
static const struct HiggsMethods api={.build=build,.freeHand=freeHand,.disabled=disabled,
    .canGrab=freeHand,.twoHands=twoHands,.held=held,.grab=grab,.read=get,.write=set,
    .before=first,.after=last};
static Higgs mock={&api};
static Higgs *getApi(U32 revision) { assert(revision==1);return &mock; }
static int16_t countItems(void *c,void *f) { assert(c==changes && f==sword);return count; }
static void *lookup(U32 n) { assert(n==42);num(ref,0x28,2);return ref; }
static void removeItem(void *a,U32 *out,void *f,int n,int reason,void *l,void *to,void *loc,void *rot) {
    assert(a==actor && f==sword && n==1 && reason==3 && l==list && !to && !loc && !rot);
    drops++; *out=42;
    put(process,0xf8,NULL);put(process,0xf0,NULL);
}
static bool listen(U32 n,const char *sender,void (*cb)(Message*)) {
    assert(n==77 && !strcmp(sender,"SKSE"));callback=cb;return true;
}
static U32 planckBuild(Planck *p) { (void)p;return 80300; }
static int reads;
static bool planckRead(Planck *p,const char *name,double *value) {
    (void)p;
    assert(!strcmp(name,"hitStabSpeedThreshold") || !strcmp(name,"hitStabDirectionThreshold"));
    reads++;
    *value=0.8;
    return true;
}
static Planck *getPlanck(U32 revision) {
    static const struct PlanckMethods methods={.build=planckBuild,.read=planckRead};
    static Planck planck={&methods};
    assert(revision==1);
    return &planck;
}
static bool dispatch(U32 n,U32 type,void *data,U32 size,const char *receiver) {
    if (type==0x92f38745) {
        assert(n==77 && size==8 && !strcmp(receiver,"PLANCK"));
        *(Planck *(**)(U32))data=getPlanck;
        return true;
    }
    assert(n==77 && type==0xf9279a57 && size==8 && !strcmp(receiver,"HIGGS"));
    *(Higgs *(**)(U32))data=getApi;return true;
}
static void add(Task *t) { assert(!pending);pending=t; }
static void flush(void) {
    assert(pending);pending->methods->run(pending);pending->methods->dispose(pending);pending=NULL;
}
static void *query(U32 n) {
    static Messaging m={2,listen,dispatch};
    static Tasks t={2,add};
    return n==4?(void*)&t:n==5?(void*)&m:NULL;
}
static U32 handle(void) { return 77; }
static void send(U32 type) { Message m={"SKSE",type,0,(void*)1};callback(&m); }
static void frames(int n) { while(n--) {pre();post();} }
static void equip(void *f) { put(process,0xf8,f); frames(1); }
static void setup(void) {
    put(module,0x2feb9f0,actor);put(actor,0,table);put(table,0x56*8,removeItem);
    num(actor,0x14,0x14);actor[0x1a]=0x3e;put(actor,0xf0,process);put(actor,0x60,actor);
    put(actor,0x70,extra);put(extra,0,module+0x15a65d0);put(extra,16,changes);
    put(changes,8,actor);put(changes,0,node);put(node,0,entry);put(entry,0,sword);
    put(entry,8,lists);put(lists,0,list);put(list,8,bits);bits[2]=0x40;
    num(sword,0x14,IRON_SWORD);sword[0x1a]=WEAPON;sword[0x19d]=1;
    num(bow,0x14,123);bow[0x1a]=WEAPON;bow[0x19d]=7;
    put(ref,0x40,sword);put(ref,0x60,actor);ref[0x1a]=0x3d;
    put(other,0x40,bow);other[0x1a]=0x3d;
}
int main(void) {
    (void)resolve;
    setup();
    Skse sk={.query=query,.handle=handle};Info info;
    sk.runtime=0x010400f0;
    assert(!SKSEPlugin_Query(&sk,&info) && !SKSEPlugin_Load(&sk));
    sk.runtime=0x010400f1;
    sk.editor=1;assert(!SKSEPlugin_Query(&sk,&info));sk.editor=0;
    assert(SKSEPlugin_Query(&sk,&info) && SKSEPlugin_Load(&sk));
    assert(combat && !physical);
    combat=false; // isolated monitor
    send(1);send(3);equip(sword);frames(100);assert(!pending);
    equip(bow);assert(!pending);equip(sword);flush();assert(!drops);
    physical=true;
    equip(NULL);equip(sword);send(2);send(3);flush();assert(!drops);
    frames(100);equip(NULL);equip(sword);equip(bow);flush();assert(!drops);
    busy=true;equip(sword);flush();busy=false;assert(!drops);
    count=2;equip(NULL);equip(sword);flush();count=1;assert(!drops);
    bits[17]=1;equip(NULL);equip(sword);flush();bits[17]=0;assert(!drops);
    bits[4]=32;assert(!plain(bits,false));bits[4]=0;
    equip(NULL);equip(sword);flush();frames(5);
    assert(drops==1 && grabs==1 && hands[0]==ref && number(ref,0x28)==1);
    equip(sword);assert(!pending);
    mode=1;pre();assert(factor==2.5);post();assert(factor==1.2);
    hands[1]=other;mode=2;pre();assert(factor==1.2);post();
    bow[0x19d]=4;mode=1;pre();assert(factor==1.2);post();
    mode=2;pre();assert(factor==2.5);post();assert(factor==1.2);
    mode=0;pre();assert(factor==1.2);post();
    hands[0]=hands[1]=NULL;send(2);send(3);equip(NULL);frames(100);
    fail=true;bits[2]=0x80;put(process,0xf0,sword);frames(1);flush();frames(150);
    assert(grabs==2 && drops==2 && !s.handle && !s.retained && number(ref,0x28)==1);
    // Exercise the policy with real companion DLL basenames and mocked SKSE.
    const char *guards[]={"TrueWieldVR.dll","ImmersiveWeaponPenetrationVR.dll",
        "WeaponCollision.dll","SwapDropAndHoldRedux.dll","WeaponThrowVR.dll","PhysicalCollisionVR.dll"};
    for (size_t i=0;i<sizeof guards/sizeof guards[0];i++) {
        loadedDll=guards[i];h=NULL;physical=true;combat=false;
        send(1);assert(combat && !physical);
    }
    loadedDll="OpenAnimationReplacer.dll";
    assert(companions()==OAR && !veto(OAR|PLANCK));
    loadedDll="activeragdoll.dll";h=NULL;send(1);assert(reads==2);
    send(3);equip(NULL);frames(100);equip(sword);frames(100);
    assert(!pending && drops==2 && grabs==2);
    // A release can move the item across hands after it disappears from the slot.
    mode=1;num(ref,0x14,0xff000001);equip(NULL);frames(3);hands[1]=ref;
    pre();assert(factor==1.2 && s.slots[1].protected);post();
    frames(100);pre();assert(factor==1.2);post();
    hands[1]=NULL;hands[0]=ref;
    pre();assert(factor==1.2 && s.slots[0].protected);post();
    hands[0]=NULL;frames(1);hands[1]=ref;
    pre();assert(factor==2.5 && !s.slots[1].protected);post();assert(factor==1.2);
    factor=3.0;pre();assert(factor==3.0);post();factor=1.2;
    equip(sword);pre();assert(factor==1.2);post();
    send(2);assert(!s.slots[1].protected && factor==1.2);
    puts("PASS: runtime gate, equipped combat, module vetoes, PLANCK check and transfer protection");
    puts("PASS: mock SKSE, inventory, HIGGS handoff, reload, timeout and throw modes");
}
