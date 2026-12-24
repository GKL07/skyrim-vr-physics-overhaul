#pragma once

// Geometry is in Skyrim world units. Use the loose model's bounding sphere
// to find its long direction even when the mesh isn't authored along +Y.
typedef struct { Point base,tip; } Segment;
static float reach(int type) {
    static const float lengths[]={0,76,31,55,55,103,75};
    return type>0 && type<7 ? lengths[type] : 0;
}
static bool guardSegment(Blade *b,Segment *out) {
    if (!b->ref || b->dropped || b->samples<2 || root(b->ref)!=b->node) return false;
    Pose pose=world(b->node);
    float limit=reach(weaponKind(ptr(b->ref,0x40)))*pose.scale;
    if (!validPose(pose) || !(limit>0 && limit<180)) return false;
    Point center;
    float radius;
    memcpy(&center,(Byte*)b->node+0xe4,sizeof center);
    memcpy(&radius,(Byte*)b->node+0xf0,sizeof radius);
    Point axis=sub(center,pose.pos);
    float length=sqrtf(norm2(axis));
    bool sphere=length>3 && length<limit && radius>3 && radius<limit*1.5f;
    float tip=length+radius;
    if (sphere) axis=mul(axis,1/length);
    // OBND can give a more accurate tip than the radius of a sphere
    // enclosing the entire guard and blade. Replaced meshes can disagree
    // with the record, so require a plausible axis and comparable reach.
    int16_t bounds[6];
    memcpy(bounds,(Byte*)ptr(b->ref,0x40)+0x20,sizeof bounds);
    int k=0;
    for (int i=1;i<3;i++)
        if (bounds[i+3]-bounds[i]>bounds[k+3]-bounds[k]) k=i;
    float extent=bounds[k+3]-bounds[k];
    bool longAxis=extent>=10 && fabsf((float)(bounds[k+3]+bounds[k]))>=extent*0.25f;
    for (int i=0;i<3;i++) if (i!=k && bounds[i+3]-bounds[i]>extent*0.6f) longAxis=false;
    float sign=bounds[k+3]+bounds[k]>0 ? 1.f : -1.f;
    Point direction={k==0 ? sign:0,k==1 ? sign:0,k==2 ? sign:0};
    Point model=rotate(pose.axes,direction);
    float reachFromModel=(sign>0 ? bounds[k+3] : -bounds[k])*pose.scale;
    if (longAxis && reachFromModel>10 && reachFromModel<limit*1.5f &&
        (!sphere || (dot(axis,model)>0.95f && fabsf(tip-reachFromModel)<tip*0.25f))) {
        axis=model;
        tip=reachFromModel;
    } else if (!sphere) return false;
    out->base=add3(pose.pos,mul(axis,5));
    out->tip=add3(pose.pos,mul(axis,fminf(limit,tip)));
    return true;
}
static float clampUnit(float x) { return fmaxf(0,fminf(1,x)); }
static bool crossed(Segment a,Segment b) {
    Point u=sub(a.tip,a.base),v=sub(b.tip,b.base),w=sub(a.base,b.base);
    float uu=dot(u,u),vv=dot(v,v),uv=dot(u,v),uw=dot(u,w),vw=dot(v,w);
    float det=uu*vv-uv*uv;
    if (!(uu>16 && vv>16 && det>0.04f*uu*vv)) return false;
    float s=clampUnit((uv*vw-uw*vv)/det);
    float t=clampUnit((vw+uv*s)/vv);
    s=clampUnit((uv*t-uw)/uu);
    return norm2(sub(add3(w,mul(u,s)),mul(v,t)))<6.f*6.f;
}
static const char *weaponName,*stopName,*recoilName;
#ifndef HOST_TEST
static void intern(const char **out,const char *text) {
    typedef void *(*Ctor)(const char**,const char*);
    ((Ctor)(image+0xc6db20))(out,text);
}
static bool dead(void *actor) {
    typedef bool (*Dead)(void*,bool);
    return ((Dead)ptr(ptr(actor,0),0x9a*8))(actor,true);
}
static void *enemyWeapon(void *actor) {
    void *node=root(actor);
    typedef void *(*Find)(void*,const char**);
    return ((Find)ptr(ptr(node,0),0x2b*8))(node,&weaponName);
}
static bool signalGraph(void *actor,const char **event) {
    Byte *manager=(Byte*)actor+0x38;
    typedef bool (*Notify)(void*,const char**);
    return ((Notify)ptr(ptr(manager,0),8))(manager,event);
}
#endif
static bool blocking,parryQueued;
static U32 parryEpoch;
static struct { U32 actor; uint64_t until; } cooldown[8];
static unsigned cursor;
static bool parry(Byte *actor,void *p,Segment *guards,unsigned count) {
    if (!actor || actor==p || actor[0x1a]!=0x3e || !root(actor) ||
        ptr(actor,0x60)!=ptr(p,0x60)) return false;
    unsigned state=number(actor,0xc0)>>28;
    if (state!=2 && state!=3) return false; // swing or hit
    float length=reach(weaponKind(equipped(actor,false)));
    U32 target=number(actor,0xfc);
    if (!length || !target || !id(actor) || dead(actor)) return false;
    for (int i=0;i<8;i++)
        if (cooldown[i].actor==id(actor) && cooldown[i].until>millis()) return false;
    void *victim=RESOLVE(target);
    bool incoming=victim==p;
    release(victim);
    if (!incoming) return false;
    void *node=enemyWeapon(actor);
    if (!node) return false;
    Pose pose=world(node);
    if (!validPose(pose) || pose.scale>2) return false;
    Point offset=rotate(pose.axes,(Point){0,length*pose.scale,0});
    Segment swing={pose.pos,add3(pose.pos,offset)};
    for (unsigned i=0;i<count;i++) {
        if (!crossed(guards[i],swing)) continue;
        unsigned index=cursor++%8;
        cooldown[index].actor=id(actor);
        cooldown[index].until=millis()+450;
        // Ask the animation graph to interrupt before damage. Do not patch
        // WeaponCollision's melee call site or refund health after a late hit.
        bool stopped=signalGraph(actor,&stopName);
        bool recoil=signalGraph(actor,&recoilName);
        if (stopped || recoil) announce("Blade contact - recoil requested");
        else note("Blade contact - attack graph declined interruption.");
        return true;
    }
    return false;
}
static U32 scanCursor;
static uint64_t nextGuard;
static void scanGuard(Task *t) {
    (void)t;
    void *p=player();
    if (!enabled || !playing || parryEpoch!=epoch || !p || !root(p) ||
        !ptr(p,0x60) || h->api->twoHands(h)) return;
    Segment guards[2];
    unsigned count=0;
    for (int i=0;i<2;i++)
        if (hands[i].ref && hands[i].ref==h->api->held(h,i) &&
            ptr(hands[i].ref,0x60)==ptr(p,0x60) && guardSegment(&hands[i],&guards[count])) count++;
    if (!count) return;
    void *processes=ptr(image,0x1f831b0);
    if (!processes) return;
    U32 *data=ptr(processes,0x30),size=number(processes,0x40);
    if (!data || !size || size>number(processes,0x38) || size>512) return;
    // Bounded round-robin instead of resolving all high actors every frame.
    U32 handles[8],n=size<8 ? size : 8;
    for (unsigned i=0;i<n;i++) handles[i]=data[(scanCursor+i)%size];
    scanCursor=(scanCursor+n)%size;
    for (unsigned i=0;i<n;i++) {
        if (!handles[i]) continue;
        stats.actors++;
        void *actor=RESOLVE(handles[i]);
        bool hit=parry(actor,p,guards,count);
        release(actor);
        if (hit) break;
    }
}
static void checkGuard(Task *t) {
    uint64_t start=telemetry ? microseconds() : 0;
    scanGuard(t);
    stats.guards++;
    if (telemetry) measured(microseconds()-start,&stats.guard,&stats.maxGuard);
}
static void finishGuard(Task *t) { (void)t; parryQueued=false; }
static const struct TaskMethods guardMethods={checkGuard,finishGuard};
static Task guardTask={&guardMethods};
static void scheduleGuard(void) {
    if (!blocking || parryQueued || (!hands[0].ref && !hands[1].ref)) return;
    uint64_t now=millis();
    if (now<nextGuard) return;
    nextGuard=now+22;
    parryQueued=true;
    parryEpoch=epoch;
    tasks->add(&guardTask);
}

// Dismembering Framework 1.2.3, API 1.0.2. Retain only scene references,
// never PLANCK's borrowed event or HitData. DF validates its own node set.
typedef struct Framework Framework;
struct Framework { const struct DfMethods *api; };
struct DfMethods {
    size_t (*version)(Framework*);
    void (*cut)(Framework*,void*,const char**,void*,void*,const void*);
    Frame unused;
    bool (*already)(Framework*,void*,const char**);
};
static Framework *df;
static bool dismember;
static struct { bool queued; void *actor,*bone,*ref,*cell; U32 epoch,mask; uint64_t until; } cut;
static void cancelCut(void) {
    freeNode(cut.bone);release(cut.actor);release(cut.ref);
    cut.actor=cut.bone=cut.ref=NULL;
}
static void checkCut(Task *t) {
    (void)t;
    void *p=player();
    if (!cut.actor || !p || !playing || !enabled || cut.epoch!=epoch ||
        ptr(p,0x60)!=cut.cell || ptr(cut.actor,0x60)!=cut.cell ||
        !belongs(cut.bone,root(cut.actor)) || !dead(cut.actor) ||
        heavy(cut.actor,cut.mask)) return;
    const char *name=ptr(cut.bone,0x10);
    void *weapon=ptr(cut.ref,0x40);
    if (!name || !*name || !weapon || df->api->already(df,cut.actor,&name)) return;
    // The documented null-params overload targets this exact bone and
    // forces execution. Both the death and armor checks above are required.
    df->api->cut(df,cut.actor,&name,p,weapon,NULL);
    stats.dfRequests++;
    name=cut.bone ? ptr(cut.bone,0x10) : NULL;
    bool confirmed=name && cut.actor && df->api->already(df,cut.actor,&name);
    if (confirmed) stats.dfConfirmed++;
    if (telemetry && name) {
        char msg[144];
        snprintf(msg,sizeof msg,"DF requested bone=%.80s marked=%u",name,(unsigned)confirmed);
        note(msg);
    }
}
static void finishCut(Task *t) { (void)t; cancelCut(); cut.queued=false; }
static const struct TaskMethods cutMethods={checkCut,finishCut};
static Task cutTask={&cutMethods};
// A melee event may arrive before the engine finishes applying damage.
// Recheck one candidate on subsequent updates. Never operate on a survivor.
static void processCut(void) {
    if (!cut.actor || cut.queued) return;
    if (millis()>cut.until || cut.epoch!=epoch || ptr(cut.actor,0x60)!=cut.cell ||
        !belongs(cut.bone,root(cut.actor))) { cancelCut();return; }
    if (!dead(cut.actor)) return;
    cut.queued=true;
    tasks->add(&cutTask);
}
static void scheduleCut(Hit *e,void *ref,void *cell,U32 mask) {
    if (!df || cut.queued || !ptr(e->bone,0x10)) return;
    cancelCut();
    keepRef(e->target);keepRef(ref);keepNode(e->bone);
    cut.actor=e->target;cut.ref=ref;cut.bone=e->bone;
    cut.cell=cell;cut.epoch=epoch;cut.mask=mask;cut.until=millis()+450;
    processCut();
}
