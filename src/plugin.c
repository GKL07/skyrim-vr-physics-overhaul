#include "vr.h"
#ifndef HOST_TEST
#include "platform.h"
#define MODULE ((Byte*)GetModuleHandleW(NULL))
#define COUNT ((ItemCount)(image+0x1f7ed0))
#define RESOLVE resolve
#else
#include "host.h"
#endif

#include "compat.h"
static Messaging *bus;
static Tasks *tasks;
static U32 plugin;
static Higgs *h;
static bool combat,physical,swapHands,playing,boosted,queued;
static U32 mode,percent,epoch;
static double oldFactor;
static const char setting[]="ThrowVelocityBoostFactor";
typedef struct {
    Slot slots[2];
    U32 last[2], warmup, frames, target, handle;
    bool left,spent;
    void *retained;
} Session;
static Session s;
static struct { U32 epoch, target; bool left; } request;

static bool blade(int k) {
    // The two-handed axe animation also covers hammers. Exclude it.
    return k==1 || k==2 || k==3 || k==5;
}
static bool eligible(void *ref) {
    if (((Byte*)ref)[0x1a]!=0x3d || !ptr(ref,0x40)) return false;
    int k=weaponKind(ptr(ref,0x40));
    if (k==7 || k==9) return false;
    return mode==2 || (mode==1 && blade(k));
}
static void restore(void) {
    if (!boosted) return;
    double current;
    // A failed read must not strand an elevated factor across updates.
    if (!h->api->read(h,setting,&current) ||
        current==(double)(float)(percent/100.0)) {
        if (!h->api->write(h,setting,oldFactor)) {
            mode=0;
            note("HIGGS factor restore failed. Restart Skyrim.");
        }
    }
    boosted=false;
}
static void boost(void) {
    if (!mode && !combat) return;
    // This HIGGS setting is global. Suppress it for mixed eligibility.
    void *a=h->api->held(h,false), *b=h->api->held(h,true);
    if (combat) {
        // Snapshot both grips first so a direct hand swap retains protection.
        U32 previousRight=s.slots[0].protected ? s.slots[0].heldId : 0;
        U32 previousLeft=s.slots[1].protected ? s.slots[1].heldId : 0;
        bool right=protectTransfer(s.slots,false,a,previousLeft);
        bool left=protectTransfer(s.slots,true,b,previousRight);
        if (right || left || !mode) return;
    }
    if ((!a && !b) || (a && !eligible(a)) || (b && !eligible(b))) return;
    if (h->api->read(h,setting,&oldFactor) && oldFactor<percent/100.0)
        boosted=h->api->write(h,setting,percent/100.0);
}
static bool available(bool hand) {
    return !h->api->disabled(h,hand) && !h->api->twoHands(h) &&
           h->api->freeHand(h,hand) && !h->api->held(h,hand);
}
static bool testItem(void *form) {
    return (id(form)==IRON_SWORD && weaponKind(form)==1) ||
           (id(form)==IRON_DAGGER && weaponKind(form)==2);
}
static void run(Task *task) {
    (void)task;
    if (combat || !playing || request.epoch!=epoch || s.spent) return;
    bool left=request.left;
    void *p=player(), *form=equipped(p,left);
    if (!testItem(form) || id(form)!=request.target ||
        id(equipped(p,!left))==request.target || !available(left^swapHands)) {
        note("Skipped: hand busy or equipment changed.");
        return;
    }
    void *list=instance(p,form,left,COUNT);
    if (!list) {
        note("Skipped: expected one plain, worn iron test item.");
        return;
    }
    if (!physical) {
        note("Monitor: eligible item. No inventory change.");
        return;
    }
    // Single attempt per game load. No cloning or retrying ambiguous drops.
    s.spent=true;
    s.target=request.target;
    s.left=left^swapHands;
    s.frames=120;
    s.handle=drop(p,form,list);
    if (!s.handle || s.handle==UINT32_MAX) {
        s.handle=0;
        note("No drop handle. Check inventory and floor. Reload test save.");
    } else note("Skyrim returned a drop handle.");
}
static void dispose(Task *task) { (void)task; queued=false; }
static const struct TaskMethods methods={run,dispose};
static Task task={&methods};

static void observe(void *p) {
    for (int hand=0;hand<2;hand++) {
        void *form=equipped(p,hand);
        U32 current=id(form), previous=s.last[hand];
        s.last[hand]=current;
        if (combat) {
            trackEquipped(&s.slots[hand],current);
            if (current!=previous) {
                if (blade(weaponKind(form)))
                    note(hand ? "Left slot: blade stays equipped." : "Right slot: blade stays equipped.");
                else if (previous)
                    note(hand ? "Left slot changed or cleared." : "Right slot changed or cleared.");
            }
            continue;
        }
        if (s.warmup || s.spent || queued || current==previous || !testItem(form)) continue;
        note(hand ? "Left slot: iron test item." : "Right slot: iron test item.");
        request.epoch=epoch;
        request.left=hand;
        request.target=current;
        queued=true;
        tasks->add(&task);
    }
    if (s.warmup) s.warmup--;
}
static void handoff(void *p) {
    if (!s.handle) return;
    if (s.retained && h->api->held(h,s.left)==s.retained) {
        note("HIGGS confirmed the same physical reference.");
        s.handle=0;
    } else if (!s.frames--) {
        note("Grab timed out. Check the floor and reload the test save.");
        s.handle=0;
    }
    if (!s.handle) {
        release(s.retained);
        s.retained=NULL;
        return;
    }
    if (s.retained) return;
    void *now=equipped(p,s.left^swapHands);
    if (now && weaponKind(now)!=0) {
        if (id(now)!=s.target) {
            s.handle=0;
            note("New equipment. Cancelled grab. Check floor.");
        }
        return;
    }
    if (!h->api->canGrab(h,s.left) || !available(s.left)) return;
    Byte *ref=RESOLVE(s.handle);
    if (!ref) return;
    if (ref[0x1a]!=0x3d || id(ptr(ref,0x40))!=s.target ||
        ptr(ref,0x60)!=ptr(p,0x60) || h->api->held(h,!s.left)==ref) {
        note("Unexpected drop reference or cell. Cancelled grab.");
        release(ref);
        s.handle=0;
        return;
    }
    // Keep our lookup reference until the queued HIGGS grab is confirmed.
    s.retained=ref;
    h->api->grab(h,ref,s.left);
    note("Requested HIGGS grab.");
}
static void before(void) {
    if (!playing) return;
    void *p=player();
    if (!p || !ptr(p,0xf0) || !ptr(p,0x60)) return;
    if (!combat) handoff(p);
    observe(p);
    boost();
}
static void reset(bool active) {
    restore();
    playing=false;
    epoch++;
    release(s.retained);
    s=(Session){.warmup=90};
    playing=active;
    if (active) note(combat ? "Equipped combat session started." : "Session started. Ignoring first 90 player updates.");
}
static void message(Message *msg) {
    if (!msg) return;
    if (msg->type==1 && !h) {
        note("Detected modules:");
        U32 mask=companions();
        if (veto(mask)) {
            if (physical) note("Physical handoff blocked by a combat or equipment module.");
            physical=false;
            combat=true;
        }
        if (combat) {
            note("Equipped combat. No inventory transfers by SVRPhysics.");
            if (!(mask&PARRY)) note("WeaponCollision.dll absent. Companion parry unavailable.");
            if (!(mask&PENETRATION) || !(mask&WIELD))
                note("Penetration/TrueWield pair incomplete. Check MO2.");
            if (mask&PLANCK) checkPlanck(bus,plugin);
        }
        Higgs *(*getApi)(U32)=NULL;
        bus->dispatch(plugin,0xf9279a57,&getApi,sizeof getApi,"HIGGS");
        Higgs *api=getApi ? getApi(1) : NULL;
        if (!api || api->api->build(api)!=HIGGS_11010) {
            note("Inactive. Expected HIGGS 1.10.10 interface 001.");
            return;
        }
        h=api;
        h->api->before(h,before);
        h->api->after(h,restore);
        note("HIGGS 1.10.10 connected.");
    }
    if (!h) return;
    if (msg->type==2) reset(false); // PreLoadGame
    if (msg->type==3) reset(msg->data!=NULL); // PostLoadGame
    if (msg->type==7) reset(true); // NewGame
}
EXPORT bool SKSEPlugin_Query(const Skse *skse,Info *info) {
    *info=(Info){1,"SVRPhysics",2};
    return !skse->editor && skse->runtime==VR_1415;
}
EXPORT bool SKSEPlugin_Load(const Skse *skse) {
    if (skse->editor || skse->runtime!=VR_1415) return false;
    image=MODULE;
    bus=skse->query(5);
    tasks=skse->query(4);
    plugin=skse->handle();
    if (!image || !bus || !tasks || !bus->listen || !bus->dispatch || !tasks->add) return false;
    paths();
    combat=option(L"EquippedCombat",1)!=0;
    physical=!combat && option(L"PhysicalIron",0)==1;
    swapHands=option(L"LeftHandedMode",0)==1;
    mode=option(L"ThrowMode",0);
    percent=option(L"ThrowPercent",250);
    if (mode>2 || percent<100 || percent>400) mode=0;
    note("=== SVRPhysics v0.1.0-alpha.2 ===");
    if (physical) note("Physical iron requested. Checking modules before enabling.");
    note(!mode ? "Boost off." : mode==1 ? "Blade boost." : "All-item boost except archery.");
    return bus->listen(plugin,"SKSE",message);
}
