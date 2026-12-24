// Alpha 9. An eligible equip becomes a real dropped reference. No duplicate
// model, permanent collision hook, inventory return or permanent settings.
#include "vr.h"
#include "strike.h"
#include "enchant.h"
#ifdef HOST_TEST
#include "wheel_host.h"
#else
#define SVR_LOG_FILE L"SVRPhysics-alpha9.log"
#include "platform.h"
#define MODULE ((Byte*)GetModuleHandleW(NULL))
#define COUNT ((ItemCount)(image+0x1f7ed0))
#define RESOLVE resolve
static bool switchDown(void) {
    DWORD owner=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&owner);
    return owner==GetCurrentProcessId() && (GetAsyncKeyState(VK_F8)&0x8000)!=0;
}
static void hud(const char *line) {
    typedef void (*Notify)(const char*,const char*,bool);
    ((Notify)(image+0x908170))(line,NULL,true);
}
static uint64_t millis(void) { return GetTickCount64(); }
static bool motion(void *node,unsigned type) {
    typedef bool (*Motion)(void*,unsigned,bool,bool,bool);
    return ((Motion)(image+0xdfd160))(node,type,false,false,true);
}
static void layer(void *node,unsigned value) {
    typedef void (*Layer)(void*,unsigned);
    ((Layer)(image+0xe03350))(node,value);
    // Rebuild existing contact pairs as HIGGS and PLANCK do when changing
    // filter info. The layer field alone does not verify a pair was removed.
    void *collision=ptr(node,0x40);
    void *wrapper=collision ? ptr(collision,0x20) : NULL;
    Byte *rigid=wrapper ? ptr(wrapper,0x10) : NULL;
    if (rigid && ptr(rigid,0x10)) {
        typedef void (*Refresh)(void*);
        ((Refresh)(image+0xdf88d0))(wrapper);
    }
}
static void place(void *ref,Pose p) {
    typedef void (*Move)(void*,const Point*);
    Point a=angles(p.axes);
    ((Move)(image+0x2a7c50))(ref,&a);
    ((Move)(image+0x2a8010))(ref,&p.pos);
}
static bool subscribe(void *sink) {
    typedef Byte *(*Sources)(void);
    typedef void (*Listen)(void*,void*);
    Byte *sources=((Sources)(image+0x1964c0))();
    // TESHitEvent is source 17. This is named unk630 in the VR SDK,
    // but its actual offsetof is 0x5d8 (the next member is at 0x630).
    if (!sources) return false;
    ((Listen)(image+0x571c00))(sources+0x5d8,sink);
    return true;
}
#endif

typedef struct PlanckAPI PlanckAPI;
struct PlanckAPI { const struct PlanckVtable *api; };
struct PlanckVtable {
    U32 (*build)(PlanckAPI*);
    Frame unused[11];
    Hit *(*current)(PlanckAPI*);
};
static Messaging *bus;
static Tasks *tasks;
static U32 plugin,epoch;
static Higgs *h;
static PlanckAPI *planck;
static bool ready,playing,enabled,down,swap,show,penetrate,registered;
static U32 warmup,holdMs,handed;
static bool lodging;
#include "feedback.h"
static const char *notice;
static bool uiQueued;
static void announce(const char *text) {
    note(text);
    if (show) notice=text;
}
static void draw(Task *t) {
    (void)t;
    if (playing && notice) hud(notice);
    notice=NULL;
}
static void finishUI(Task *t) { (void)t; uiQueued=false; }
static const struct TaskMethods uiMethods={draw,finishUI};
static Task uiTask={&uiMethods};
static void sendUI(void) {
    if (notice && !uiQueued) {
        uiQueued=true;
        tasks->add(&uiTask);
    }
}
static bool eligible(const Byte *f) {
    int k=weaponKind(f);
    if (k<1 || k>6 || (number(f,0x10)&0x24) || (f[0x19e]&0x88) ||
        (f[0x199]&0x20)) return false; // non-playable, deleted, can't drop, bound
    return true;
}
static bool freeHand(bool left) {
    return !h->api->disabled(h,left) && !h->api->twoHands(h) &&
           h->api->freeHand(h,left) && !h->api->held(h,left);
}
static void keepNode(void *obj) { __atomic_add_fetch((U32*)((Byte*)obj+8),1,__ATOMIC_RELAXED); }
static void freeNode(void *obj) {
    if (obj && !__atomic_sub_fetch((U32*)((Byte*)obj+8),1,__ATOMIC_SEQ_CST)) {
        typedef void (*Delete)(void*);
        ((Delete)ptr(ptr(obj,0),8))(obj);
    }
}
static void keepRef(void *obj) { keepNode((Byte*)obj+0x20); }

typedef struct {
    U32 last,stable;
    bool pending;
} SlotWatch;
static SlotWatch watch[2];
static struct { U32 epoch,id; bool left,queued; } request;
static struct { U32 handle,target,frames; bool hand; void *ref; } transfer;
typedef struct {
    void *ref,*node;
    Point previous,older,travel;
    Point oldBase,oldTip;
    uint64_t oldTime;
    bool haveEdge;
    unsigned samples;
    bool dropped;
    uint64_t nextProbe;
} Blade;
static Blade hands[2];
#include "combat.h"

typedef enum { CLEAR, CONTACT, DRIVING, INSERTED, SLICING, LODGED } Phase;
typedef struct {
    Phase phase;
    bool hand;
    void *target,*bone,*ref,*node,*cell;
    Pose grip, shifted, offset;
    Matrix entryAxes;
    Point handEntry;
    bool guided;
    uint64_t started,seatTime;
    float lastDepth;
    Point entry,axis,localAxis,surface,impact,direction;
    float tipDistance,peak;
    U32 mask;
    bool slice;
    float depth;
    unsigned oldMode,oldLayer;
    bool probe,muted,rejected;
    uint64_t nextMove;
    uint64_t deadline;
} Wound;
enum { MAX_LODGED=4 };
static Wound wound,lodged[MAX_LODGED];
static bool slicing,looseTracking,guideBlade;
static bool empty(void *f) { return !f || weaponKind(f)==0; }
#include "damage.h"
#include "tip.h"
static bool samePose(Pose a,Pose b) {
    if (!(norm2(sub(a.pos,b.pos))<0.001f && fabsf(a.scale-b.scale)<0.001f)) return false;
    for (int i=0;i<3;i++) for (int j=0;j<3;j++)
        if (fabsf(a.axes.m[i][j]-b.axes.m[i][j])>0.001f) return false;
    return true;
}
#include "guide.h"
static void unmute(Wound *w) {
    if (!w->muted) return;
    if (root(w->ref)==w->node && body(w->node) && (number(body(w->node),0x4c)&127)==15)
        layer(w->node,w->oldLayer);
    w->muted=false;
}
static void reportDrive(Wound *w) {
    if (!telemetry) return;
    char msg[144];
    snprintf(msg,sizeof msg,"Thrust source=%s requested=%.1f peakDepth=%.1f seated=%u guided=%u ms=%u",
             w->probe ? "tip" : "PLANCK",w->depth,w->peak,(unsigned)(w->phase==INSERTED),
             (unsigned)w->guided,(unsigned)(millis()-w->started));
    note(msg);
}
static void releaseWound(Wound *w) {
    if (w->phase==CLEAR) return;
    unmute(w);
    if (w->phase==LODGED) {
        if (root(w->ref)==w->node && body(w->node) && body(w->node)[0x160]==4 &&
            !motion(w->node,w->oldMode)) note("Motion restore failed. Exit without saving.");
        note("Released lodged blade.");
    } else if ((w->phase==DRIVING || w->phase==INSERTED) && h->api->held(h,w->hand)==w->ref) {
        Pose now;
        h->api->getGrip(h,&now,w->hand);
        if (samePose(now,w->shifted)) h->api->setGrip(h,w->hand,&w->grip);
    }
    if (w->phase==DRIVING || w->phase==INSERTED) reportDrive(w);
    if (w->phase==DRIVING && !w->rejected) stats.stalled++;
    if (hands[w->hand].ref==w->ref) hands[w->hand].nextProbe=millis()+140;
    freeNode(w->bone);
    freeNode(w->node);
    release(w->target);
    release(w->ref);
    *w=(Wound){0};
}
static bool clearWound(void) {
    bool any=wound.phase!=CLEAR;
    releaseWound(&wound);
    for (int i=0;i<MAX_LODGED;i++) {
        if (lodged[i].phase!=CLEAR) any=true;
        releaseWound(&lodged[i]);
    }
    return any;
}
static void forget(Blade *b) {
    release(b->ref);
    freeNode(b->node);
    *b=(Blade){0};
}
static void dropped(bool left,void *ref) {
    // HIGGS is still processing the release. Defer any scene change.
    if (hands[left].ref==ref) hands[left].dropped=true;
}
static void sample(void *p,bool hand) {
    Blade *b=&hands[hand];
    if (!b->ref && (!looseTracking || transfer.handle)) return;
    Byte *held=h->api->held(h,hand);
    if (b->ref && (held!=b->ref || root(b->ref)!=b->node || b->dropped)) {
        forget(b);
        return;
    }
    if (!b->ref) {
        // A drop ends an Alpha 7 grip permanently. Reacquire the real
        // current HIGGS reference without a second inventory operation.
        if (!held || held[0x1a]!=0x3d || !id(held) || !root(held) ||
            ptr(held,0x60)!=ptr(p,0x60) || h->api->twoHands(h) ||
            !empty(equipped(p,hand^swap)) || h->api->held(h,!hand)==held) return;
        Byte *form=ptr(held,0x40);
        int kind=weaponKind(form);
        if ((kind!=1 && kind!=2 && kind!=5) || !eligible(form) || ptr(form,0x90) ||
            enchantedInstance(ptr(held,0x78))) return;
        for (int i=0;i<MAX_LODGED;i++) if (lodged[i].ref==held) return;
        keepRef(held);keepNode(root(held));
        *b=(Blade){.ref=held,.node=root(held)};
        stats.regrabs++;
        note("Tracking loose HIGGS blade.");
    }
    Point playerPos;
    memcpy(&playerPos,(Byte*)p+0x54,sizeof playerPos);
    Point pos=sub(world(b->node).pos,playerPos); // subtract smooth locomotion
    if (b->samples>=2) b->travel=sub(pos,b->older);
    b->older=b->previous;
    b->previous=pos;
    if (b->samples<3) b->samples++;
}

static int onHit(void *self,Hit *e,void *source) {
    (void)self; (void)source;
    // Check the live event pointer before reading any extended fields.
    if (!e || !playing || !enabled || !planck || (!hands[0].ref && !hands[1].ref)) return 0;
    stats.events++;
    bool melee=e->source==player() && e->source && e->target && e->target!=e->source && !e->projectile;
    if (melee) rememberHit(e->target);
    if ((e->flags&0xffffff00)!=0x59914000 || planck->api->current(planck)!=e) {
        // A regular TESHitEvent has no bone payload. Only associate it with
        // an active, independently measured contact from that same weapon.
        if (melee && wound.probe && wound.target==e->target &&
            (wound.phase==INSERTED || wound.phase==SLICING) &&
            e->weapon && e->weapon==id(ptr(wound.ref,0x40)) &&
            h->api->held(h,wound.hand)==wound.ref && !(e->flags&12)) {
            Hit contact={.target=wound.target,.bone=wound.bone};
            scheduleCut(&contact,wound.ref,wound.cell,wound.mask);
        }
        return 0;
    }
    stats.live++;
    if (!e->target || e->target[0x1a]!=0x3e ||
        !e->source || e->source!=player() || e->source==e->target || e->projectile ||
        !e->bone || h->api->twoHands(h)) return 0;
    Blade *b=&hands[e->left];
    if (!b->ref || b->dropped || b->samples<3 || h->api->held(h,e->left)!=b->ref ||
        h->api->held(h,!e->left)==b->ref ||
        root(b->ref)!=b->node || !belongs(e->bone,root(e->target))) return 0;
    stats.matched++;
    bool pending=wound.phase!=CLEAR && wound.probe && wound.ref==b->ref &&
                 wound.target==e->target;
    if (e->flags&12) {
        b->nextProbe=millis()+180;
        if (pending) {
            wound.rejected=true;
            if (cut.actor==e->target && cut.ref==b->ref) cancelCut();
        }
        return 0;
    }
    if (wound.phase!=CLEAR && !pending) return 0;
    void *cell=ptr(b->ref,0x60);
    if (!cell || ptr(e->source,0x60)!=cell || ptr(e->target,0x60)!=cell) return 0;
    Pose blade=world(b->node),bone=world(e->bone);
    Point axis;
    float depth;
    int kind=weaponKind(ptr(b->ref,0x40));
    if (!validPose(bone) || (kind!=1 && kind!=2 && kind!=5)) return 0;
    bool stab=thrust(blade,b->travel,e,kind,&axis,&depth);
    bool slash=!stab && cutContact(blade,b->travel,e,kind);
    if (!pending && !stab && !slash) {
        note("PLANCK contact - blade direction, speed or reach outside limits.");
        return 0;
    }
    Byte *hitBody=body(e->bone);
    if (!hitBody) { note("PLANCK contact - bone has no rigid body.");return 0; }
    U32 filter=number(hitBody,0x4c);
    U32 mask=coverage((filter>>8)&31);
    if (!mask || heavy(e->target,mask)) {
        stats.protected++;
        b->nextProbe=millis()+180;
        if (pending) {
            wound.rejected=true;
            if (cut.actor==e->target && cut.ref==b->ref) cancelCut();
        }
        note("Strike skipped: protected or unknown body part.");
        return 0;
    }
    scheduleCut(e,b->ref,cell,mask);
    if (!pending && ((stab && penetrate) || (slash && slicing))) {
        Point ray=sub(e->pos,blade.pos);
        if (slash) { axis=mul(ray,1.f/sqrtf(norm2(ray)));depth=0; }
        acceptContact(b,e->left,e->target,e->bone,axis,depth,false,slash,
                      e->pos,e->velocity,mask,0);
    }
    return 0; // Continue normal damage dispatch. Never apply a second hit.
}
static void destroySink(void *self,unsigned flags) { (void)self; (void)flags; }
static const struct SinkMethods {
    void (*destroy)(void*,unsigned);
    int (*event)(void*,Hit*,void*);
} sinkMethods={destroySink,onHit};
static struct { const struct SinkMethods *methods; } sink={&sinkMethods};

static bool lodge(Wound *w,Pose bone,Pose blade) {
    Byte *rigid=body(w->node);
    if (!lodging || !rigid || !id(w->ref)) return false;
    Wound *slot=NULL;
    for (int i=0;i<MAX_LODGED;i++) if (!lodged[i].phase) { slot=&lodged[i];break; }
    if (!slot) { announce("Four lodged blades - F8 to release");return false; }
    unmute(w);
    rigid=body(w->node);
    if (!rigid) return false;
    unsigned type=rigid[0x160],old=number(rigid,0x4c)&127;
    // Only a single standard loose weapon rigid body. Never move the actor.
    if ((type!=1 && type!=2 && type!=3 && type!=6) || (old!=4 && old!=5)) return false;
    w->oldLayer=old; w->oldMode=type;
    w->offset.pos=localPoint(bone,blade.pos);
    w->offset.axes=product(transpose(bone.axes),blade.axes);
    w->offset.scale=blade.scale;
    if (!motion(w->node,4)) {
        if (body(w->node) && body(w->node)[0x160]==4) motion(w->node,type);
        return false;
    }
    reportDrive(w);
    w->phase=LODGED;
    w->deadline=holdMs ? millis()+holdMs : UINT64_MAX;
    w->muted=true;
    layer(w->node,15); // no collision impulses into the ragdoll
    if (!body(w->node) || body(w->node)[0x160]!=4 || (number(body(w->node),0x4c)&127)!=15) return false;
    *slot=*w;
    *w=(Wound){0}; // transfer all owned references to this independent slot
    stats.releases++;
    announce("Blade lodged - F8 to free blades");
    return true;
}
static bool advanceWound(void *p,Wound *w) {
    if (w->phase==CLEAR) return true;
    if (w->rejected || millis()>w->deadline || w->cell!=ptr(p,0x60) || w->cell!=ptr(w->ref,0x60) ||
        w->cell!=ptr(w->target,0x60) || root(w->ref)!=w->node ||
        !belongs(w->bone,root(w->target))) return false;
    Pose bone=world(w->bone),blade=world(w->node);
    if (!validPose(bone) || !validPose(blade)) return false;
    if (w->phase==LODGED) {
        if (!body(w->node) || body(w->node)[0x160]!=4 || (number(body(w->node),0x4c)&127)!=15 ||
            h->api->held(h,true)==w->ref || h->api->held(h,false)==w->ref) return false;
        if (millis()<w->nextMove) return true;
        w->nextMove=millis()+16;
        Pose next={product(bone.axes,w->offset.axes),worldPoint(bone,w->offset.pos),w->offset.scale};
        if (!validPose(next) || norm2(sub(next.pos,blade.pos))>48*48) return false;
        if (!samePose(next,blade)) place(w->ref,next);
        return true;
    }
    Blade *b=&hands[w->hand];
    if (b->ref!=w->ref || h->api->held(h,!w->hand)==w->ref || h->api->twoHands(h)) return false;
    bool held=h->api->held(h,w->hand)==w->ref;
    if (w->phase==SLICING) return held && !b->dropped;
    if (w->phase==CONTACT) {
        if (!held || b->dropped) return false;
        Byte *rigid=body(w->node);
        if (!rigid) return false;
        w->oldLayer=number(rigid,0x4c)&127;
        if (w->oldLayer!=4 && w->oldLayer!=5) return false;
        w->muted=true;
        layer(w->node,15);
        if (!body(w->node) || (number(body(w->node),0x4c)&127)!=15) {
            note("Contact cancelled: could not change blade collision.");
            return false;
        }
        if (w->slice) {
            w->phase=SLICING;
            w->deadline=millis()+185;
            stats.slices++;
            queueDamage(w);
            announce(w->probe ? "Slice - moving edge" : "Slice - PLANCK");
            return true;
        }
        h->api->getGrip(h,&w->grip,w->hand);
        if (!validPose(w->grip)) return false;
        w->started=millis();
        if (guideBlade) beginGuide(p,w,bone,blade);
        w->shifted=w->grip;
        if (w->guided) {
            if (!alignBlade(p,w,bone)) return false;
        } else {
            Point advance=mul(w->localAxis,w->depth*w->grip.scale/blade.scale);
            w->shifted.pos=add3(w->grip.pos,rotate(w->grip.axes,advance));
            h->api->setGrip(h,w->hand,&w->shifted);
        }
        w->phase=DRIVING;
        w->deadline=millis()+400;
        stats.drives++;
        return true;
    }
    // On release HIGGS can impart a throw velocity before the next
    // callback. Recover the last seated pose only over a short distance.
    if (w->phase==INSERTED && !held && b->dropped && w->lastDepth>1 &&
        millis()-w->seatTime<=95) {
        Pose saved={product(bone.axes,w->offset.axes),worldPoint(bone,w->offset.pos),w->offset.scale};
        if (validPose(saved) && norm2(sub(saved.pos,blade.pos))<14*14)
            return lodge(w,bone,saved);
    }
    if (w->guided && held && !b->dropped && !alignBlade(p,w,bone)) {
        stats.slips++;
        return false;
    }
    Point axis=rotate(blade.axes,w->localAxis);
    if (!(dot(axis,w->axis)>0.78f)) return false;
    // Track the point on the blade that actually touched the surface,
    // relative to the struck bone, rather than counting a motor request.
    Point point=add3(blade.pos,mul(axis,w->tipDistance));
    Point delta=sub(point,worldPoint(bone,w->surface));
    float depth=dot(delta,w->axis);
    float lateral=norm2(delta)-depth*depth;
    if (!(depth>-10 && depth<62 && lateral<16*16)) return false;
    w->peak=fmaxf(w->peak,depth);
    if (w->phase==DRIVING && depth>=4.f && lateral<8*8 &&
        dot(sub(blade.pos,worldPoint(bone,w->entry)),w->axis)>1) {
        w->phase=INSERTED;
        w->deadline=UINT64_MAX;
        stats.entries++;
        queueDamage(w);
        announce(w->probe ? "Blade seated - tip" : "Blade seated - PLANCK");
    }
    if (w->phase==INSERTED && held && !b->dropped) {
        w->lastDepth=depth;
        w->seatTime=millis();
        w->offset=(Pose){product(transpose(bone.axes),blade.axes),localPoint(bone,blade.pos),blade.scale};
    }
    if (!held || b->dropped) {
        bool stuck=!held && b->dropped && w->phase==INSERTED && depth>1 && lodge(w,bone,blade);
        if (!stuck) note("Released without lodging. Check measured depth and motion.");
        return stuck;
    }
    return w->phase==DRIVING || depth>0;
}

static void cancelTransfer(void) {
    release(transfer.ref);
    memset(&transfer,0,sizeof transfer);
}
static void run(Task *t) {
    (void)t;
    if (!playing || !enabled || request.epoch!=epoch || transfer.handle) return;
    bool left=request.left,hand=left^swap;
    void *p=player(),*form=equipped(p,left);
    if (!eligible(form) || id(form)!=request.id || !freeHand(hand) ||
        !ptr(p,0x60) || !root(p) || hands[hand].ref ||
        (weaponKind(form)<5 && equipped(p,!left)==form)) {
        announce("Handoff skipped - equipment changed or hand busy");
        return;
    }
    // The other hand, the worn instance and active effects can all change
    // after slot observation. Make the final decision on the SKSE task.
    const char *keep=magicEquip(p,form,left);
    if (keep) { announce(keep);return; }
    void *list=singleList(p,form,COUNT);
    Byte *bits=list ? ptr(list,8) : NULL;
    if (enchantedInstance(bits)) { announce(enchantedNotice);return; }
    if (!plain(bits,left)) {
        announce("Handoff skipped - use one plain, unmodified weapon");
        return;
    }
    if (infused(p,form)) { announce(infusionNotice);return; }
    // No write to inventory precedes this single drop.
    U32 handle=drop(p,form,list);
    if (!handle || handle==UINT32_MAX) {
        announce("Drop not confirmed - check floor and inventory");
        return;
    }
    transfer.handle=handle;
    transfer.target=request.id;
    transfer.frames=150;
    transfer.hand=hand;
    note("Skyrim issued the drop handle.");
}
static void disposed(Task *t) { (void)t; request.queued=false; }
static const struct TaskMethods methods={run,disposed};
static Task dropTask={&methods};

static void handoff(void *p) {
    if (!transfer.handle) return;
    bool hand=transfer.hand;
    void *held=h->api->held(h,hand);
    if (transfer.ref && held==transfer.ref) {
        void *node=root(held);
        if (node) {
            forget(&hands[hand]);
            keepNode(node);
            hands[hand]=(Blade){.ref=held,.node=node};
            transfer.ref=NULL; // transfer ownership of the lookup reference
            cancelTransfer();
            announce("SVR Physics - physical weapon in hand");
            Byte *rigid=body(node);
            if (rigid) {
                char line[128];
                snprintf(line,sizeof line,"Grip hand=%s kind=%d motion=%u layer=%u",
                         hand ? "left":"right",weaponKind(ptr(held,0x40)),
                         (unsigned)rigid[0x160],number(rigid,0x4c)&127);
                note(line);
            } else note("Grip: no root rigid body. Lodging unavailable.");
            return;
        }
    }
    void *now=equipped(p,hand^swap);
    if (!transfer.frames-- || (held && held!=transfer.ref) ||
        (!empty(now) && id(now)!=transfer.target) || h->api->disabled(h,hand)) {
        cancelTransfer();
        announce("Grab missed - check the floor");
        return;
    }
    if (transfer.ref || !empty(now) || !freeHand(hand) || !h->api->canGrab(h,hand)) return;
    Byte *ref=RESOLVE(transfer.handle);
    if (!ref) return;
    if (ref[0x1a]!=0x3d || id(ptr(ref,0x40))!=transfer.target ||
        ptr(ref,0x60)!=ptr(p,0x60) || h->api->held(h,!hand)==ref) {
        release(ref);
        cancelTransfer();
        announce("Unexpected reference - check the floor");
        return;
    }
    if (!root(ref)) { release(ref);return; }
    transfer.ref=ref;
    h->api->grab(h,ref,hand);
    note("HIGGS grab requested.");
}

static void observe(void *p) {
    for (int i=0;i<2;i++) {
        // Right first: two-handed weapons may occupy both logical slots.
        void *form=equipped(p,i);
        SlotWatch *s=&watch[i];
        if (id(form)!=s->last || warmup || !enabled) {
            s->last=id(form);
            s->stable=0;
            s->pending=!warmup && enabled && eligible(form) &&
                !(i && weaponKind(form)>=5 && equipped(p,false)==form);
            if (s->pending) note(i ? "Observed left melee equip." : "Observed right melee equip.");
        }
        if (!s->pending) continue;
        // Latch the decision for this equip. Removing a spell later
        // must not suddenly drop the weapon carrying the infusion.
        const char *keep=magicEquip(p,form,i);
        if (keep) {
            s->pending=false;
            announce(keep);
            continue;
        }
        if (++s->stable<5) continue;
        if (s->stable>75) { s->pending=false;announce("Equip skipped - HIGGS hand busy");continue; }
        if (request.queued || transfer.handle || !freeHand(i^swap)) continue;
        s->pending=false;
        if (weaponKind(form)>=5 && watch[!i].last==id(form)) watch[!i].pending=false;
        request.id=s->last;
        request.left=i;
        request.epoch=epoch;
        request.queued=true;
        tasks->add(&dropTask);
    }
}
static void clean(void) {
    restoreTuning();
    cancelDamage();
    memset(recent,0,sizeof recent);
    summary();
    scanCursor=0;
    nextGuard=0;
    epoch++;
    cancelCut();
    memset(cooldown,0,sizeof cooldown);
    clearWound();
    cancelTransfer();
    for (int i=0;i<2;i++) forget(&hands[i]);
    memset(watch,0,sizeof watch);
    notice=NULL;
}
static void update(void) {
    if (!playing || !ready) return;
    void *p=player();
    if (!p || !ptr(p,0xf0) || !ptr(p,0x60) || !root(p)) {
        if (!warmup) { clean();warmup=120; }
        return;
    }
    if (warmup) {
        observe(p);
        if (--warmup==0) {
            announce(!enabled ? "SVR Physics 9 OFF - F8 to enable" :
                     penetrate && (tipCheck || (planck && registered)) ? "SVR Physics 9 - equip a plain sword" :
                     "SVR Physics 9 - handoff only, no penetration");
            sendUI();
        }
        return;
    }
    bool key=switchDown();
    if (key && !down) {
        cancelDamage();cancelCut();
        if (clearWound()) {
            announce("Blades freed");
        } else {
            enabled=!enabled;
            clean();
            warmup=6;
            announce(enabled ? "Physical equips ON" : "Physical equips OFF");
        }
    }
    down=key;
    if (enabled && !warmup) {
        for (int i=0;i<MAX_LODGED;i++)
            if (lodged[i].phase && !advanceWound(p,&lodged[i])) releaseWound(&lodged[i]);
        if (!advanceWound(p,&wound)) releaseWound(&wound);
        sample(p,false);sample(p,true);
        handoff(p);
        if (hands[0].ref || hands[1].ref) {
            stats.grips++;
            if (((number(p,0xc4)>>5)&7)>=3) stats.drawn++;
            checkTip(p,false);checkTip(p,true);
        }
        if (wound.phase==CONTACT && wound.probe && !advanceWound(p,&wound)) releaseWound(&wound);
        processCut();
        processDamage();
        scheduleGuard();
        observe(p);
    }
    sendUI();
}
static void before(void) {
    if (!playing || !ready) return;
    if (telemetry && stats.frames && millis()-stats.start>=5000) summary();
    uint64_t start=telemetry ? microseconds() : 0;
    update();
    if (enabled && !warmup) lighten();
    if (telemetry) {
        if (!stats.frames) stats.start=millis();
        if (stats.prev && start-stats.prev>25000) stats.gaps++;
        stats.prev=start;
        stats.frames++;
        stats.update=microseconds();
        measured(stats.update-start,&stats.work,&stats.maxWork);
    }
}
static void message(Message *m) {
    if (!m) return;
    if (m->type==1 && !h) {
        Higgs *(*get)(U32)=NULL;
        bus->dispatch(plugin,0xf9279a57,&get,sizeof get,"HIGGS");
        Higgs *api=get ? get(1) : NULL;
        if (!api || api->api->build(api)!=HIGGS_11010) {
            note("Inactive - HIGGS 1.10.10 required.");
            return;
        }
        h=api;
        h->api->before(h,before);
        h->api->after(h,after);
        h->api->onDrop(h,dropped);
        if (penetrate || dismember || slicing) {
            PlanckAPI *(*getPlanck)(U32)=NULL;
            bus->dispatch(plugin,0x92f38745,&getPlanck,sizeof getPlanck,"PLANCK");
            PlanckAPI *candidate=getPlanck ? getPlanck(1) : NULL;
            if (candidate && candidate->api->build(candidate)==80300) planck=candidate;
        }
        note("HIGGS connected. Grip overrides scoped to melee updates.");
    }
    if (!h) return;
    if (m->type==8) {
        if (blocking && !weaponName) {
            intern(&weaponName,"WEAPON");
            intern(&stopName,"AttackStop");
            intern(&recoilName,"recoilStart");
            blocking=weaponName && stopName && recoilName;
        }
        ready=true;
        if (planck && !registered) {
            registered=subscribe(&sink);
            note(registered ? "Requested PLANCK hit events." : "Hit event source missing.");
        }
    }
    if (m->type==2 || m->type==3 || m->type==7) {
        playing=false;
        clean();
        warmup=150;
        down=false;
        playing=m->type==7 || (m->type==3 && m->data);
        if (playing) {
            swap=handed==2 ? image[0x1e71778]!=0 : handed==1;
            if (dismember && registered && !df) {
                Framework *api=NULL;
                bus->dispatch(plugin,0x46440000,&api,sizeof api,"DismemberingFramework");
                if (api && api->api->version(api)==0x10002) df=api;
                note(df ? "Dismembering Framework API 1.0.2 ready." : "Dismembering Framework unavailable.");
            }
            note("Game loaded. Sampling equipment baseline.");
        }
    }
    if (m->type==4) { cancelDamage();cancelCut();clearWound(); }
}
EXPORT bool SKSEPlugin_Query(const Skse *skse,Info *info) {
    if (!info) return false;
    *info=(Info){1,"SVRPhysics",9};
    return skse && !skse->editor && skse->runtime==VR_1415;
}
EXPORT bool SKSEPlugin_Load(const Skse *skse) {
    if (!skse || skse->editor || skse->runtime!=VR_1415 || !skse->handle || !skse->query) return false;
    image=MODULE;
    bus=skse->query(SKSE_MESSAGING);
    tasks=skse->query(4);
    plugin=skse->handle();
    if (!image || !bus || !bus->listen || !bus->dispatch || !tasks || !tasks->add || plugin==UINT32_MAX) return false;
    paths();
    note("=== SVRPhysics v0.1.0-alpha.9 ===");
    // Fail closed if the INI is missing. No inherited Alpha 2 options.
    enabled=option(L"PhysicalEquips",0)==1;
    show=option(L"ShowHUD",1)==1;
    penetrate=option(L"Penetration",0)==1;
    lodging=option(L"Lodging",1)==1;
    holdMs=option(L"LodgeSeconds",0);
    holdMs=holdMs<=3600 ? holdMs*1000 : 0;
    tipCheck=option(L"TipCheck",1)==1;
    guideBlade=option(L"GuideBlade",1)==1;
    slicing=option(L"Slicing",1)==1;
    looseTracking=option(L"TrackPickups",1)==1;
    weaponHits=option(L"WeaponHits",0)==1;
    lightGrip=option(L"LightGrip",1)==1;
    telemetry=option(L"Diagnostics",1)==1;
    handed=option(L"LeftHandedMode",2);
    guardSpellHand=option(L"GuardSpellHand",1)==1;
    guardEffects=option(L"GuardActiveEffects",1)==1;
    blocking=option(L"Blocking",0)==1;
    dismember=option(L"Dismemberment",0)==1;
    return bus->listen(plugin,"SKSE",message);
}
