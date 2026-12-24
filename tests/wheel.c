#define HOST_TEST
#include "../src/wheel.c"
static Byte actor[0x600],process[256],extra[24],changes[16],node[16],entry[24],
    lists[16],list[16],bits[24],sword[512],bow[512],ref[256],table[1024],
    loaded[128],bladeNode[256],weaponCollision[64],wrapper[32],rigid[512],
    enemy[256],enemy3d[128],skeleton[256],bone[256],boneCol[64],bWrap[32],bBody[512],
    enemyExtra[24],armorChanges[16],armorNode[16],armorEntry[24],armor[512];
static Pose identity={.axes={.m={{1,0,0},{0,1,0},{0,0,1}}},.scale=1}, grip;
static int count=1,drops,grabs,cuts,signals;
static Byte processes[96],otherProcess[256],enemySword[256],damage[144];
static U32 handles[]={99};
static bool removed;
static bool enemyBlocks,hostile=true;
static int weaponStrikes;
static bool guarding(void *a) { assert(a==enemy);return enemyBlocks; }
static bool damageAllowed(void *p,void *a) { assert(p==actor && a==enemy);return hostile; }
static bool deliverHit(void *p,void *a,void *form,bool offhand,Point pos,Point dir) {
    assert(p==actor && a==enemy && form==sword && !offhand);
    assert(norm2(pos)<10000 && fabsf(norm2(dir)-1.f)<0.001f);
    weaponStrikes++;
    return true;
}
static Byte magic[160],spell[40],otherSpell[40],baseEffect[40],effectInfo[40],
    mod[400],patch[400],files[16],owners[16];
static bool hasEffect;
static void visitMagic(void *target,EffectVisitor *visitor) {
    assert(target==actor+0x98);
    if (hasEffect) visitor->methods->visit(visitor,magic);
}
static void *enemyWeapon(void *a) { assert(a==enemy);return enemySword; }
static bool signalGraph(void *a,const char **name) {
    assert(a==enemy && !strcmp(*name,signals%2 ? "recoilStart" : "AttackStop"));
    signals++;
    return true;
}
static size_t apiVersion(Framework *api) { (void)api;return 0x10002; }
static bool already(Framework *api,void *a,const char **name) {
    (void)api;assert(a==enemy && *name==ptr(bone,0x10));return removed;
}
static void requestCut(Framework *api,void *a,const char **name,void *p,void *form,const void *params) {
    assert(!already(api,a,name) && p==actor && form==sword && !params && killed);
    cuts++;
}
static const struct DfMethods dfApi={apiVersion,requestCut,NULL,already};
static Framework mockDf={&dfApi};
static bool busy,miss;
static void *heldRef[2];
static Task *queue[8];
static int queued;
static Frame pre,post;
static double settings[]={0.675,0.03,0.03,500.,9000.,200.,360.,0.01,0.01,0.5,2.,2.};
static bool readSetting(Higgs *x,const char *key,double *out) {
    (void)x;
    for (unsigned i=0;i<sizeof settings/sizeof *settings;i++) if (!strcmp(tuning[i].key,key)) { *out=settings[i];return true; }
    return false;
}
static bool writeSetting(Higgs *x,const char *key,double value) {
    (void)x;
    for (unsigned i=0;i<sizeof settings/sizeof *settings;i++) if (!strcmp(tuning[i].key,key)) { settings[i]=value;return true; }
    return false;
}
static void last(Higgs *x,Frame f) { (void)x;post=f; }
static int casts;
static float fraction=0.85f;
static void *picked,*nextPick;
static void pickWorld(void *tes,Pick *pick) {
    assert(tes==module && pick->filter==6 && pick->fraction==1.0f);
    assert(pick->ray[0]!=0 || pick->ray[1]!=0 || pick->ray[2]!=0);
    casts++;
    pick->collidable=picked;
    if (picked) pick->fraction=fraction;
    if (nextPick && picked) { picked=nextPick; nextPick=NULL; }
}
static void *hitNode(void *col) { assert(col==bBody+0x20);return bone; }
static void *hitRef(void *col) { assert(col==bBody+0x20);return enemy; }

static void (*callback)(Message*);
static void (*dropCb)(bool,void*);
static Hit *event;
static U32 build(Higgs *x) { (void)x;return HIGGS_11010; }
static bool available(Higgs *x,bool l) { (void)x;return !busy && !heldRef[l]; }
static bool disabled(Higgs *x,bool l) { (void)x;(void)l;return false; }
static bool both(Higgs *x) { (void)x;return false; }
static void *held(Higgs *x,bool l) { (void)x;return heldRef[l]; }
static void grab(Higgs *x,void *r,bool l) { (void)x;assert(r==ref);grabs++;if (!miss) heldRef[l]=r; }
static void *getGrip(Higgs *x,void *out,bool l) { (void)x;(void)l;memcpy(out,&grip,sizeof grip);return out; }
static void setGrip(Higgs *x,bool l,const void *p) { (void)x;(void)l;memcpy(&grip,p,sizeof grip); }
static void first(Higgs *x,Frame f) { (void)x;pre=f; }
static void dropEvent(Higgs *x,void (*cb)(bool,void*)) { (void)x;dropCb=cb; }
static Higgs *higgsApi(U32 rev) {
    static const struct HiggsMethods api={.build=build,.freeHand=available,.disabled=disabled,
        .canGrab=available,.twoHands=both,.held=held,.grab=grab,.before=first,
        .after=last,.read=readSetting,.write=writeSetting,.onDrop=dropEvent,.getGrip=getGrip,.setGrip=setGrip};
    static Higgs mock={&api};
    assert(rev==1);return &mock;
}
static int16_t countItems(void *c,void *f) { assert(c==changes && f==sword);return count; }
static void *lookup(U32 n) {
    if (n==99) { keepRef(enemy);return enemy; }
    if (n==77) { keepRef(actor);return actor; }
    assert(n==42 && number(ref,0x28)==1);keepRef(ref);return ref;
}
static void removeItem(void *a,U32 *out,void *f,int n,int reason,void *l,void *to,void *where,void *rot) {
    assert(a==actor && f==sword && n==1 && reason==3 && l==list && !to && !where && !rot);
    drops++;*out=42;put(process,0xf8,NULL);put(process,0xf0,NULL);
}
static bool listen(U32 n,const char *sender,void (*cb)(Message*)) {
    assert(n==77 && !strcmp(sender,"SKSE"));callback=cb;return true;
}
static U32 planckBuild(PlanckAPI *p) { (void)p;return 80300; }
static Hit *current(PlanckAPI *p) { (void)p;return event; }
static PlanckAPI *getPlanck(U32 rev) {
    static const struct PlanckVtable api={.build=planckBuild,.current=current};
    static PlanckAPI mock={&api};
    assert(rev==1);return &mock;
}
static bool dispatch(U32 n,U32 type,void *data,U32 size,const char *name) {
    assert(n==77 && size==8);
    if (type==0x46440000) {
        assert(!strcmp(name,"DismemberingFramework")); *(Framework**)data=&mockDf;
    } else if (type==0x92f38745) { assert(!strcmp(name,"PLANCK")); *(PlanckAPI *(**)(U32))data=getPlanck; }
    else { assert(type==0xf9279a57 && !strcmp(name,"HIGGS")); *(Higgs *(**)(U32))data=higgsApi; }
    return true;
}
static void add(Task *t) { assert(queued<8);queue[queued++]=t; }
static void flush(void) {
    for (int i=0;i<queued;i++) {
        Task *t=queue[i];
        t->methods->run(t);t->methods->dispose(t);
    }
    queued=0;
}
static void *query(U32 n) {
    static Messaging m={2,listen,dispatch};
    static Tasks t={2,add};
    return n==4?(void*)&t:n==5?(void*)&m:NULL;
}
static U32 handle(void) { return 77; }
static void send(U32 type) { Message m={"SKSE",type,0,(void*)1};callback(&m); }
static void frames(int n) { while(n--) {clockMs+=14;pre();post();flush();} }
static void equip(void *f,int n) { put(process,0xf8,f);frames(n); }
static void pose(Byte *obj,float y) {
    Pose p=identity;p.pos.y=y;memcpy(obj+0x7c,&p,sizeof p);
}
static void setup(void) {
    put(module,0x2feb9f0,actor);put(actor,0,table);put(table,0x56*8,removeItem);
    num(actor,0x14,0x14);actor[0x1a]=0x3e;put(actor,0xf0,process);put(actor,0x60,actor);
    put(actor,0x70,extra);put(extra,0,module+0x15a65d0);put(extra,16,changes);
    put(changes,8,actor);put(changes,0,node);put(node,0,entry);put(entry,0,sword);
    put(entry,8,lists);put(lists,0,list);put(list,8,bits);bits[2]=0x40;
    num(sword,0x14,IRON_SWORD);sword[0x1a]=WEAPON;sword[0x19d]=1;
    num(bow,0x14,123);bow[0x1a]=WEAPON;bow[0x19d]=7;
    put(ref,0x40,sword);put(ref,0x60,actor);ref[0x1a]=0x3d;num(ref,0x14,0xff001122);
    put(actor,0x68,loaded);put(ref,0x68,loaded);put(loaded,0x68,bladeNode);
    put(bladeNode,0x40,weaponCollision);put(weaponCollision,0x20,wrapper);put(wrapper,0x10,rigid);
    layer(bladeNode,5);motion(bladeNode,3);
    enemy[0x1a]=0x3e;put(enemy,0x60,actor);put(enemy,0x68,enemy3d);put(enemy3d,0x68,skeleton);
    put(bone,0x30,skeleton);put(bone,0x40,boneCol);put(boneCol,0x20,bWrap);put(bWrap,0x10,bBody);
    num(bBody,0x4c,8|(3<<8));num(bone,8,1);num(bladeNode,8,1);
    num(enemy,0x28,1);num(ref,0x28,1);
    num(actor,0x28,1);num(enemy,0x14,100);put(bone,0x10,"NPC Spine2 [Spn2]");
    put(enemy,0xf0,otherProcess);put(otherProcess,0xf8,sword);
    put(module,0x1f831b0,processes);put(processes,0x30,handles);
    num(processes,0x38,1);num(processes,0x40,1);
    Point center={0,23,0};float radius=33;
    memcpy(bladeNode+0xe4,&center,sizeof center);memcpy(bladeNode+0xf0,&radius,sizeof radius);
    pose(bone,30);pose(bladeNode,0);grip=identity;
    put(enemy,0x70,enemyExtra);put(enemyExtra,0,module+0x15a65d0);put(enemyExtra,16,armorChanges);
    put(armorChanges,8,enemy);put(armorChanges,0,armorNode);put(armorNode,0,armorEntry);
    put(armorEntry,0,armor);put(armorEntry,8,lists);armor[0x1a]=0x1a;num(armor,0x1b8,4);
}
static void verifyClean(void) {
    for (int i=0;i<MAX_LODGED;i++) assert(lodged[i].phase==CLEAR);
    assert(wound.phase==CLEAR && number(bone,8)==1 && number(bladeNode,8)==1);
    assert(number(ref,0x28)==1 && number(enemy,0x28)==1);
    assert(rigid[0x160]==3 && number(rigid,0x4c)==5);
}
static void hit(Hit *e) { assert(!sink.methods->event(listener,e,NULL)); }
static void stab(Hit *e) {
    pose(bladeNode,0);frames(3);pose(bladeNode,3);frames(1);
    hit(e);assert(wound.phase==CONTACT);
    frames(1);assert(wound.phase==DRIVING && grip.pos.y>3);
    pose(bladeNode,3+grip.pos.y);frames(1);assert(wound.phase==INSERTED);
}
static void testMagic(void) {
    // A fully charged base enchantment can have an otherwise plain list.
    // Also exercise a transient pointer during the initial debounce.
    equip(NULL,1);put(sword,0x90,baseEffect);equip(sword,1);
    put(sword,0x90,NULL);frames(14);
    assert(!drops && equipped(actor,false)==sword);
    equip(NULL,1);equip(sword,4);pre();assert(request.queued);
    put(sword,0x90,baseEffect);flush();assert(!drops && !request.queued);
    put(sword,0x90,NULL);
    // ExtraEnchantment and ExtraCharge are protected independently.
    bits[19]=8;assert(enchantedInstance(bits));equip(NULL,1);equip(sword,14);
    assert(!drops && bits[19]==8 && equipped(actor,false)==sword);
    bits[19]=0;bits[5]=1;assert(enchantedInstance(bits));
    equip(NULL,1);equip(sword,14);assert(!drops && bits[5]==1);
    bits[5]=0;assert(!enchantedInstance(bits));
    equip(NULL,1);equip(sword,4);pre();bits[19]=8;flush();
    assert(!drops && equipped(actor,false)==sword);bits[19]=0;

    spell[0x1a]=0x16;num(spell,0x14,0x27000123);
    equip(NULL,1);equip(sword,4);pre();assert(request.queued);
    put(process,0xf0,spell);flush();assert(!drops);
    put(process,0xf0,NULL);frames(10);assert(!drops);
    // Left-handed blade paired with a right-hand spell.
    bits[2]=0x80;equip(spell,1);put(process,0xf0,sword);frames(2);
    equip(NULL,15);assert(equipped(actor,true)==sword && !drops);
    put(process,0xf0,NULL);bits[2]=0x40;frames(1);

    // Simulate a mod effect with a load-order override and mixed case.
    memcpy(mod+0x58,"CoNdUiT.EsP",12);
    memcpy(patch+0x58,"conduit.esp.bak",16);
    put(files,0,owners);num(files,8,2);put(owners,0,patch);put(owners,8,mod);
    put(spell,8,files);put(magic,0x40,spell);
    assert(fromConduit(spell));num(files,8,1);assert(!fromConduit(spell));num(files,8,2);
    hasEffect=true;
    assert(!infused(actor,sword)); // permanent helper
    float duration=20;memcpy(magic+0x74,&duration,4);
    assert(infused(actor,sword));num(magic,0x7c,0x8000);assert(!infused(actor,sword));
    num(magic,0x7c,0x40000);assert(!infused(actor,sword));num(magic,0x7c,0);
    memcpy(magic+0x70,&duration,4);assert(!infused(actor,sword));num(magic,0x70,0);
    equip(sword,14);assert(!drops && equipped(actor,false)==sword);
    put(magic,0x40,otherSpell);assert(!infused(actor,sword));
    put(magic,0x48,effectInfo);put(effectInfo,0x10,baseEffect);
    put(baseEffect,8,files);assert(infused(actor,sword));
    // Both kinds at once. Unequipping the spell / expiring the infusion
    // must not enqueue a deferred handoff of the same weapon.
    bits[19]=8;bits[5]=1;equip(NULL,1);equip(sword,14);
    assert(!drops && !grabs && bits[19]==8 && bits[5]==1);
    hasEffect=false;frames(95);assert(equipped(actor,false)==sword && !drops);
    bits[5]=bits[19]=0;
    equip(NULL,1);equip(sword,4);pre();hasEffect=true;flush();assert(!drops);
    put(effectInfo,0x10,NULL);put(magic,0x58,sword);num(magic,0x74,0);
    assert(infused(actor,sword));guardEffects=false;assert(!infused(actor,sword));
    guardEffects=true;hasEffect=false;
    put(process,0xf0,spell);
    assert(magicEquip(actor,sword,false)==spellNotice);
    guardSpellHand=false;assert(!magicEquip(actor,sword,false));
    put(sword,0x90,baseEffect);assert(magicEquip(actor,sword,false)==enchantedNotice);
    put(sword,0x90,NULL);put(process,0xf0,NULL);guardSpellHand=true;
    equip(NULL,1);assert(!drops && !grabs);
    puts("PASS: base, custom, charge, opposite spell, active Conduit, combined effects and queued changes");
}
static void tipStart(void) {
    clockMs+=200;
    void *contact=picked;picked=NULL;
    pose(bladeNode,0);frames(3);picked=contact;pose(bladeNode,3);frames(1);
}
static void testTip(Hit *e) {
    assert(holdMs==0 && tipCheck && lodging);
    pose(bladeNode,0);
    float radius=33;
    num(bladeNode,0xf0,0);
    int16_t model[6]={-3,-65,-4,3,7,4};
    memcpy(sword+0x20,model,sizeof model);
    Segment seg;
    assert(guardSegment(&hands[0],&seg) && seg.tip.y<seg.base.y);
    memcpy(bladeNode+0xf0,&radius,4);
    assert(guardSegment(&hands[0],&seg) && seg.tip.y>seg.base.y);
    int16_t actual[6]={-3,-8,-4,3,51,4};
    memcpy(sword+0x20,actual,sizeof actual);
    assert(guardSegment(&hands[0],&seg) && fabsf(seg.tip.y-world(bladeNode).pos.y-51)<0.01f);
    memset(sword+0x20,0,sizeof actual);
    put(module,0x2feb6f8,module);
    float scale=1.f/70;memcpy(module+0x15b78f4,&scale,4);
    pose(bladeNode,0);frames(3);pose(bladeNode,3);
    float locomotion=3;
    memcpy(actor+0x58,&locomotion,4);frames(1);
    assert(!casts);num(actor,0x58,0);
    picked=rigid+0x20;tipStart();assert(casts && wound.phase==CLEAR && stats.selfHits);
    int countBefore=casts;
    picked=rigid+0x20;nextPick=bBody+0x20;tipStart();
    assert(casts==countBefore+2 && wound.phase==DRIVING);
    send(4);assert(wound.phase==CLEAR);
    countBefore=casts;
    Byte obstacle[80]={0};num(obstacle,0x2c,5);
    picked=obstacle;nextPick=bBody+0x20;tipStart();
    assert(casts==countBefore+1 && wound.phase==CLEAR);
    picked=bBody+0x20;
    num(armor,0x1b8,4);num(armor,0x1bc,1);
    tipStart();assert(wound.phase==CLEAR && stats.protected);
    num(armor,0x1bc,0);
    hands[0].nextProbe=0;hands[0].travel=(Point){4,0,0};
    int prior=casts;checkTip(actor,false);assert(prior==casts && wound.phase==CLEAR);
    tipStart();assert(wound.phase==DRIVING && wound.probe);
    event=e;e->flags|=8;hit(e);frames(1);assert(wound.phase==CLEAR);e->flags&=~8;
    U32 priorDepth=stats.entries;
    tipStart();assert(wound.phase==DRIVING);frames(31);
    assert(wound.phase==CLEAR && stats.entries==priorDepth && stats.stalled && number(rigid,0x4c)==5);
    // Predictive contact 3.59 units ahead. Moving the sword and target
    // together, then advancing just to the surface, cannot count as entry.
    clockMs+=600;fraction=0.99f;tipStart();picked=NULL;fraction=0.85f;
    assert(wound.phase==DRIVING && !strike.actor);
    pose(bladeNode,7);pose(bone,34);frames(1);
    assert(wound.phase==DRIVING && !strike.actor);
    pose(bladeNode,10.5f);frames(1);
    assert(wound.phase==DRIVING && !strike.actor && wound.peak<0.1f);
    Pose graze=identity;graze.pos=(Point){11,17,0};
    memcpy(bladeNode+0x7c,&graze,sizeof graze);frames(1);
    assert(wound.phase==DRIVING && !strike.actor);
    pose(bladeNode,17);frames(1);
    assert(wound.phase==INSERTED && strike.actor && wound.peak>6 && wound.peak<7);
    send(4);pose(bone,30);assert(!strike.actor && samePose(grip,identity));
    picked=bBody+0x20;
    tipStart();assert(wound.phase==DRIVING);frames(1);
    assert(wound.phase==DRIVING && grip.pos.y>7 && number(rigid,0x4c)==15);
    pose(bladeNode,3+grip.pos.y);frames(1);assert(wound.phase==INSERTED);
    clockMs+=15000;frames(1);assert(wound.phase==INSERTED);
    pose(bladeNode,-5);frames(1);
    assert(wound.phase==CLEAR && samePose(grip,identity) && number(rigid,0x4c)==5);
    tipStart();frames(1);assert(wound.phase==DRIVING);
    pose(bladeNode,3+grip.pos.y);frames(1);assert(wound.phase==INSERTED);
    picked=NULL;
    puts("PASS: blade tip sweep without PLANCK, obstruction, armor, lateral motion, block and extraction");
}
// Exercise independent cleanup paths without repeating the whole equip flow.
static void testCleanup(void) {
    Byte second[256],secondLoaded[128],secondNode[256],secondCol[64],secondWrapper[32],secondBody[512];
    memcpy(second,ref,sizeof second);memcpy(secondNode,bladeNode,sizeof secondNode);
    memcpy(secondBody,rigid,sizeof secondBody);
    put(second,0x68,secondLoaded);put(secondLoaded,0x68,secondNode);
    put(secondNode,0x40,secondCol);put(secondCol,0x20,secondWrapper);put(secondWrapper,0x10,secondBody);
    num(second,0x14,0xff001123);
    for (int i=0;i<3;i++) {
        keepRef(enemy);keepNode(bone);keepRef(ref);keepNode(bladeNode);
        Wound temp={.phase=INSERTED,.target=enemy,.bone=bone,.ref=ref,.node=bladeNode,.cell=actor};
        assert(lodge(&temp,world(bone),world(bladeNode)));
        assert(lodged[0].phase==LODGED);
        if (!i) {
            keepRef(enemy);keepNode(bone);keepRef(second);keepNode(secondNode);
            temp=(Wound){.phase=INSERTED,.target=enemy,.bone=bone,.ref=second,.node=secondNode,.cell=actor};
            assert(lodge(&temp,world(bone),world(secondNode)) && lodged[1].phase==LODGED);
            send(4);assert(secondBody[0x160]==3 && number(secondBody,0x4c)==5);
            assert(number(second,0x28)==1 && number(secondNode,8)==1);
        } else if (i==1) {
            put(enemy,0x60,enemy);frames(1);put(enemy,0x60,actor);
        } else {
            put(bone,0x30,NULL);frames(1);put(bone,0x30,skeleton);
        }
        verifyClean();
    }
    puts("PASS: independent lodges, save, cell change, detached bone and physics restoration");
}
static void edgeStroke(void) {
    clockMs+=650;
    picked=NULL;
    pose(bladeNode,0);Point center={0,23,0};memcpy(bladeNode+0xe4,&center,12);
    frames(4);
    // A rotating sword with a stationary hilt.
    center.x=6;center.y=22;memcpy(bladeNode+0xe4,&center,12);
    picked=bBody+0x20;
    frames(1);picked=NULL;
}
static void testEdge(Hit *e) {
    assert(weaponHits && looseTracking && slicing && !hands[0].ref);
    put(sword,0x90,spell);heldRef[0]=ref;frames(3);assert(!hands[0].ref);
    put(sword,0x90,NULL);
    bits[19]=8;put(ref,0x78,bits);frames(2);assert(!hands[0].ref);
    bits[19]=0;put(ref,0x78,NULL);frames(4);assert(hands[0].ref==ref);
    assert(drops==1 && grabs==1);
    num(actor,0xc4,3<<5);
    enemyBlocks=true;edgeStroke();assert(wound.phase==CLEAR);
    enemyBlocks=false;num(armor,0x1bc,1);edgeStroke();assert(wound.phase==CLEAR);
    num(armor,0x1bc,0);
    edgeStroke();assert(wound.phase==SLICING && strike.actor && number(rigid,0x4c)==15);
    frames(8);assert(weaponStrikes==1 && !strike.actor);
    frames(6);assert(wound.phase==CLEAR && number(rigid,0x4c)==5);
    edgeStroke();assert(strike.actor);event=e;hit(e);frames(15);
    assert(weaponStrikes==1 && !strike.actor); // live event consumes the hit
    edgeStroke();assert(strike.actor);hostile=false;frames(15);
    assert(weaponStrikes==1);hostile=true;
    edgeStroke();assert(strike.actor);send(4);frames(15);assert(weaponStrikes==1);
    edgeStroke();assert(strike.actor);clockMs+=90;pre();post();
    assert(strike.queued);send(4);flush();assert(!strike.queued && weaponStrikes==1);
    edgeStroke();dropCb(false,ref);heldRef[0]=NULL;frames(15);
    assert(weaponStrikes==1 && number(rigid,0x4c)==5);
    verifyClean();
    puts("PASS: loose-grip recovery, wrist cut, blocked and armored edge, single hit, save and release cancellation");
}
static void testGuide(Hit *eventHit) {
    assert(guideBlade && samePose(grip,identity));
    Byte rawHand[256]={0};
    put(actor,0x3f0+53*8,rawHand);pose(rawHand,3);
    stab(eventHit);
    assert(wound.guided && stats.guided && cut.actor==enemy);
    float initial=grip.pos.y;
    // The target moves sideways and the hand stays put. The motor target
    // should follow it while maintaining depth.
    Pose moved=world(bone);moved.pos.x=6;
    memcpy(bone+0x7c,&moved,sizeof moved);frames(1);
    assert(wound.phase==INSERTED && fabsf(grip.pos.x-6)<0.01f);
    // Pushing changes world depth while the hilt stays in the grip.
    pose(rawHand,6);frames(1);
    assert(fabsf(grip.pos.y-initial)<0.01f);
    pose(rawHand,-9);frames(1);
    assert(wound.phase==CLEAR && samePose(grip,identity) && number(rigid,0x4c)==5);
    pose(bone,30);pose(rawHand,3);
    stab(eventHit);grip.pos.x=8;frames(1);
    assert(wound.phase==CLEAR && grip.pos.x==8); // respect another grip owner
    grip=identity;
    stab(eventHit);pose(rawHand,90);frames(1);
    assert(wound.phase==CLEAR && samePose(grip,identity));
    put(actor,0x3f0+53*8,NULL);send(4);
    puts("PASS: bone guide, lateral follow, axial push, pull-out, grip ownership and tracking jump");
}
static void testFatal(Hit *e) {
    int before=cuts;
    stab(e);frames(5);assert(cuts==before && cut.actor);
    killed=true;frames(2);assert(cuts==before+1 && !cut.actor);
    killed=false;send(4);
    stab(e);frames(35);assert(!cut.actor);
    killed=true;frames(1);assert(cuts==before+1);
    killed=false;send(4);
    stab(e);send(4);killed=true;frames(1);
    assert(!cut.actor && cuts==before+1);
    // A corpse cut from a swept edge may never send a PLANCK event.
    Wound old={.probe=true,.ref=ref,.target=enemy,.cell=actor,.bone=bone,.mask=4};
    queueDamage(&old);flush();assert(!strike.actor && cuts==before+2);
    num(armor,0x1b8,4);num(armor,0x1bc,1);
    queueDamage(&old);flush();assert(cuts==before+2);
    num(armor,0x1bc,0);killed=false;send(4);
    puts("PASS: delayed fatal contact, timeout, save, corpse probe and protected body part");
}
static void testTuning(void) {
    assert(lightGrip && post);
    pre();assert(tuned && settings[0]<0.1 && settings[1]>0.1 && settings[3]>1000 && settings[7]>0.1 && settings[9]==3);
    post();flush();assert(!tuned && settings[0]==0.675 && settings[1]==0.03 && settings[3]==500 && settings[7]==0.01 && settings[9]==0.5);
    heldRef[1]=enemy;pre();assert(!tuned);post();flush();heldRef[1]=NULL;
    pre();settings[3]=1800;post();flush();assert(settings[3]==1800);settings[3]=500;
    lightGrip=false;pre();assert(!tuned);post();flush();lightGrip=true;
    U32 crowd[100];
    for (int i=0;i<100;i++) crowd[i]=99;
    put(processes,0x30,crowd);num(processes,0x38,100);num(processes,0x40,100);
    U32 visits=stats.actors,runs=stats.guards;
    frames(20);
    assert(stats.guards-runs==10 && stats.actors-visits==80);
    put(processes,0x30,handles);num(processes,0x38,1);num(processes,0x40,1);
    puts("PASS: scoped light grip, mixed grips, rollback and bounded guard work in a crowd");
}
int main(void) {
    setup();
    Skse sk={.query=query,.handle=handle};Info info;
    assert(!SKSEPlugin_Query(&sk,&info));sk.runtime=0x010400f1;
    assert(SKSEPlugin_Query(&sk,&info) && SKSEPlugin_Load(&sk));
    send(1);send(8);send(3);assert(listener==&sink && pre && dropCb && enabled);
    equip(sword,170);assert(!drops);
    testMagic();
    equip(bow,12);assert(!drops);
    sword[0x199]=0x20;equip(sword,10);sword[0x199]=0;assert(!drops);
    sword[0x19e]=8;assert(!eligible(sword));sword[0x19e]=0;
    equip(NULL,1);equip(sword,4);pre();assert(request.queued);
    put(process,0xf8,bow);flush();assert(!drops);
    equip(NULL,1);equip(sword,4);pre();send(2);send(3);flush();frames(160);assert(!drops);
    count=2;equip(NULL,1);equip(sword,10);count=1;assert(!drops);
    bits[17]=1;equip(NULL,1);equip(sword,10);bits[17]=0;assert(!drops);
    busy=true;equip(NULL,1);equip(sword,90);busy=false;frames(2);assert(!drops);
    equip(NULL,1);equip(sword,12);assert(grabs==1 && drops==1 && heldRef[0]==ref);
    assert(df==&mockDf && blocking);
    testTuning();
    Pose incoming={.axes={.m={{0,1,0},{-1,0,0},{0,0,1}}},.pos={-30,32,10},.scale=1};
    memcpy(enemySword+0x7c,&incoming,sizeof incoming);
    num(enemy,0xc0,2u<<28);frames(1);assert(!signals);
    num(enemy,0xfc,77);frames(1);assert(!signals); // near miss
    incoming.pos.z=0;memcpy(enemySword+0x7c,&incoming,sizeof incoming);
    num(enemy,0xc0,0);frames(1);assert(!signals); // idle
    num(enemy,0xc0,2u<<28);frames(3);assert(signals==2 && number(actor,0x28)==1);
    num(enemy,0xc0,0);
    Hit e={.target=enemy,.source=actor,.flags=0x59914000,.pos={0,30,0},.velocity={0,160,0},.bone=bone};
    pose(bladeNode,2);frames(1);hit(&e);assert(wound.phase==CLEAR);
    event=&e;e.flags|=8;hit(&e);assert(wound.phase==CLEAR);e.flags&=~8;
    e.velocity=(Point){160,0,0};hit(&e);assert(wound.phase==CONTACT);
    frames(1);assert(wound.phase==SLICING && number(rigid,0x4c)==15 && samePose(grip,identity));
    frames(14);assert(wound.phase==CLEAR && number(rigid,0x4c)==5);e.velocity=(Point){0,160,0};
    e.left=true;hit(&e);assert(wound.phase==CLEAR);e.left=false;
    num(armor,0x1bc,1);hit(&e);assert(wound.phase==CLEAR);
    num(armor,0x1b8,8); // heavy gloves do not cover a torso hit
    stab(&e);pose(bladeNode,-5);frames(1);assert(wound.phase==CLEAR && samePose(grip,identity));
    e.data=damage;num(damage,0x80,32);
    stab(&e);assert(cuts==0);send(4); // fatal flag alone, still alive
    killed=true;removed=true;stab(&e);assert(cuts==0);send(4);
    removed=false;stab(&e);assert(cuts==1);send(4);
    e.velocity=(Point){145,0,0};hands[0].travel=(Point){2,0,0};
    hit(&e);flush();assert(wound.phase==CONTACT && wound.slice && cuts==2);send(4);
    hit(&e);send(4);flush();assert(cuts==2 && !cut.actor);
    e.velocity=(Point){0,160,0};e.data=NULL;killed=false;
    testGuide(&e);testFatal(&e);
    testTip(&e);float seated=world(bladeNode).pos.y;
    dropCb(false,ref);heldRef[0]=NULL;pose(bladeNode,seated-9);frames(1);
    assert(lodged[0].phase==LODGED && rigid[0x160]==4 && number(rigid,0x4c)==15);
    frames(1);
    float beforeMove=world(bladeNode).pos.y;assert(fabsf(beforeMove-seated)<0.001f);
    poses=0;
    pose(bone,35);frames(2);assert(poses==1 && fabsf(world(bladeNode).pos.y-beforeMove-5)<0.001f);
    clockMs+=3600000;frames(2);assert(lodged[0].phase==LODGED && poses==1);
    pressed=true;frames(1);pressed=false;frames(1);verifyClean();
    assert(enabled);
    testCleanup();
    testEdge(&e);
    grip=identity;holdMs=12000;
    miss=true;equip(sword,180);assert(drops==2 && grabs==2 && !transfer.handle);verifyClean();
    miss=false;bits[2]=0x80;put(process,0xf0,sword);frames(15);
    assert(heldRef[1]==ref && drops==3 && grabs==3);
    e.left=true;stab(&e);dropCb(true,ref);heldRef[1]=NULL;frames(1);
    assert(lodged[0].phase==LODGED);clockMs+=13000;frames(1);
    assert(enabled);verifyClean();
    send(2);verifyClean();heldRef[1]=NULL;
    send(3);frames(160);pressed=true;frames(1);pressed=false;frames(10);
    equip(sword,10);assert(!enabled && drops==3);
    assert(fabsf(angles(identity.axes).x)<0.001);
    puts("PASS: physical equips, both hands, revalidation, PLANCK thrust, armor, extraction, indefinite lodging, timed release, F8, swing interruption and DF gating");
}
