// Alpha 4 uses HIGGS's native constraint solver for loose objects.
// No player pointer, equipped-slot reads, inventory mutation or PLANCK calls.
#include "higgs.h"
#ifdef HOST_TEST
#include "grip_host.h"
#else
#define SVR_LOG_FILE L"SVRPhysics-alpha4.log"
#include "platform.h"
static bool switchDown(void) {
    DWORD owner=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&owner);
    return owner==GetCurrentProcessId() && (GetAsyncKeyState(VK_F8)&0x8000)!=0;
}
static void hud(const char *line) {
    // VR 1.4.15 only. CommonLibVR SendHUDMessage::ShowHUDMessage, ID 52050.
    typedef void (*Notify)(const char*,const char*,bool);
    Byte *base=(Byte*)GetModuleHandleW(NULL);
    if (base) ((Notify)(base+0x908170))(line,NULL,true);
}
#endif

static Messaging *bus;
static Tasks *tasks;
static U32 owner, mode, percent, acceleration, delay, generation;
static bool enabled, running, down, announced, failed, showHud;
static Higgs *h;

// Use SKSE's task queue so the player-update callback never touches the UI.
static const char *pending;
static U32 queuedGeneration;
static void display(Task *t) {
    (void)t;
    if (running && queuedGeneration==generation && pending) hud(pending);
}
static void done(Task *t) { (void)t; pending=NULL; }
static const struct TaskMethods methods={display,done};
static Task task={&methods};
static void report(const char *text) {
    note(text);
    if (showHud && !pending) {
        pending=text;
        queuedGeneration=generation;
        tasks->add(&task);
    }
}

typedef struct {
    const char *key;
    double previous, applied;
    bool owned;
} Setting;
enum { PHYSICS, FORCE, ANGLE, LINEAR, THROW, COUNT };
static Setting settings[COUNT]={
    [PHYSICS]={.key="ForcePhysicsGrab"},
    [FORCE]={.key="grabConstraintMaxForceToMassRatio"},
    [ANGLE]={.key="grabConstraintAngularTau"},
    [LINEAR]={.key="grabConstraintLinearTau"},
    [THROW]={.key="ThrowVelocityBoostFactor"}
};
static void fail(void) {
    if (!failed) report("SVR Physics 4 paused - HIGGS setting error. Restart Skyrim.");
    failed=true;
}
static void apply(int index, double target) {
    if (failed) return;
    Setting *s=&settings[index];
    if (!h->api->read(h,s->key,&s->previous)) { fail(); return; }
    // HIGGS stores the factor and motor tunings as floats.
    s->applied=(double)(float)target;
    if (index==PHYSICS || index==THROW) {
        if (s->previous>=s->applied) return;
    } else if (s->previous<=s->applied) return;
    if (!h->api->write(h,s->key,s->applied)) { fail(); return; }
    s->owned=true;
}
static void restore(void) {
    for (int i=COUNT-1;i>=0;i--) {
        Setting *s=&settings[i];
        if (!s->owned) continue;
        double now;
        bool read=h->api->read(h,s->key,&now);
        // Avoid overwriting a later change from a different plugin.
        if ((!read || now==s->applied) && !h->api->write(h,s->key,s->previous)) {
            fail();
            continue;
        }
        s->owned=false;
        if (!read) fail();
    }
}
static int kind(const Byte *ref) {
    if (!ref || ref[0x1a]!=0x3d) return -2;
    return weaponKind(ptr(ref,0x40));
}
static bool blade(int k) { return k==1 || k==2 || k==3 || k==5; }
static bool throwable(int k) {
    return k!=-2 && k!=7 && k!=9 && (mode==2 || (mode==1 && blade(k)));
}
static void status(void) {
    report(enabled ? "SVR Physics 4 ON - grip a loose sword. F8 toggles."
                   : "SVR Physics 4 OFF - release and re-grab. F8 toggles.");
}
static void before(void) {
    if (!running || failed) return;
    if (delay) {
        if (--delay) return;
        status();
    }
    bool key=switchDown();
    if (key && !down) {
        enabled=!enabled;
        announced=false;
        status();
    }
    down=key;
    if (!enabled) return;
    // HIGGS selects the grab mechanism before reporting the grabbed item.
    // This flag necessarily affects all new loose grabs during this update.
    apply(PHYSICS,1);
    void *a=h->api->held(h,false), *b=h->api->held(h,true);
    if (a || b) {
        int ka=kind(a),kb=kind(b);
        // Motor and throw settings are shared. Skip mixed grips to protect
        // actors, non-weapon objects and bows held by the other controller.
        if ((!a || blade(ka)) && (!b || blade(kb))) {
            apply(FORCE,acceleration);
            apply(ANGLE,0.012);
            apply(LINEAR,0.016);
            if (!announced && !failed && !pending) {
                report("SVR Physics 4 - loose blade detected");
                announced=true;
            }
        }
        if ((!a || throwable(ka)) && (!b || throwable(kb))) apply(THROW,percent/100.0);
    }
    if (failed) restore();
}
static void message(Message *m) {
    if (!m) return;
    if (m->type==1 && !h) {
        Higgs *(*get)(U32)=NULL;
        bus->dispatch(owner,0xf9279a57,&get,sizeof get,"HIGGS");
        Higgs *api=get ? get(1) : NULL;
        if (!api || !api->api || api->api->build(api)!=HIGGS_11010) {
            note("Inactive - expected HIGGS 1.10.10 interface 001.");
            return;
        }
        h=api;
        h->api->before(h,before);
        h->api->after(h,restore);
        note("HIGGS 1.10.10 connected.");
    }
    if (m->type==2 || m->type==3 || m->type==7) {
        running=false;
        generation++;
        restore();
        down=false;
        announced=false;
        delay=180;
        running=m->type==7 || (m->type==3 && m->data);
        if (running) note("Waiting for 180 player updates.");
    }
}
EXPORT bool SKSEPlugin_Query(const Skse *skse,Info *info) {
    if (!info) return false;
    *info=(Info){1,"SVRPhysics",4};
    return skse && !skse->editor && skse->runtime==VR_1415;
}
EXPORT bool SKSEPlugin_Load(const Skse *skse) {
    if (!skse || skse->editor || skse->runtime!=VR_1415 || !skse->query || !skse->handle) return false;
    paths();
    note("=== SVRPhysics v0.1.0-alpha.4 ===");
    bus=skse->query(SKSE_MESSAGING);
    tasks=skse->query(4);
    owner=skse->handle();
    if (!bus || !bus->listen || !bus->dispatch || !tasks || !tasks->add || owner==UINT32_MAX) return false;
    enabled=option(L"StartEnabled",1)==1;
    showHud=option(L"ShowHUD",1)==1;
    mode=option(L"ThrowMode",1);
    percent=option(L"ThrowPercent",250);
    acceleration=option(L"BladeAcceleration",55);
    if (mode>2 || percent<100 || percent>400) mode=0;
    if (acceleration<30 || acceleration>500) acceleration=55;
    return bus->listen(owner,"SKSE",message);
}
