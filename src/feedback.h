#pragma once
#include <stdio.h>

// Time our callback and guard task separately from the HIGGS update interval.
// Log infrequently so we can measure a slow scene without a per-frame file open.
static uint64_t microseconds(void) {
#ifdef HOST_TEST
    return millis()*1000;
#else
    static uint64_t frequency;
    LARGE_INTEGER time;
    if (!frequency) {
        QueryPerformanceFrequency(&time);
        frequency=time.QuadPart;
    }
    QueryPerformanceCounter(&time);
    return (uint64_t)time.QuadPart/frequency*1000000+
           (uint64_t)time.QuadPart%frequency*1000000/frequency;
#endif
}
typedef struct {
    uint64_t start,prev,update,work,maxWork,guard,maxGuard,interval,maxInterval;
    U32 frames,gaps,guards,actors,grips,drawn,events,live,matched;
    U32 selfHits,guided,slips,dfRequests,dfConfirmed;
    U32 regrabs,edgeTests,slices,drives,stalled,weaponHits,suppressed;
    U32 blades,segments,probes,objects,bipeds,protected,entries,releases;
} Metrics;
static Metrics stats;
static bool telemetry;
static void summary(void) {
    if (!telemetry || !stats.frames) return;
    char line[512];
    unsigned frames=stats.frames,tasksRun=stats.guards ? stats.guards : 1;
    snprintf(line,sizeof line,
        "Sample ms=%u updates=%u held=%u drawn=%u gapsOver25ms=%u callbackUs=%u/%u guardUs=%u/%u tasks=%u actors=%u HIGGSintervalUs=%u/%u",
        (unsigned)(millis()-stats.start),frames,stats.grips,stats.drawn,stats.gaps,
        (unsigned)(stats.work/frames),(unsigned)stats.maxWork,
        (unsigned)(stats.guard/tasksRun),(unsigned)stats.maxGuard,stats.guards,stats.actors,
        (unsigned)(stats.interval/frames),(unsigned)stats.maxInterval);
    note(line);
    snprintf(line,sizeof line,
        "Contacts events=%u PLANCK=%u matched=%u bladeFrames=%u segments=%u casts=%u objects=%u bipeds=%u protected=%u inserted=%u lodged=%u",
        stats.events,stats.live,stats.matched,stats.blades,stats.segments,stats.probes,
        stats.objects,stats.bipeds,stats.protected,stats.entries,stats.releases);
    note(line);
    if (stats.grips || stats.regrabs || stats.drives || stats.weaponHits || stats.dfRequests || stats.slips) {
        snprintf(line,sizeof line,
            "Blade pickups=%u edgeTests=%u slices=%u drives=%u noDepth=%u weaponHits=%u fallbackSkipped=%u selfHits=%u guidedUpdates=%u slips=%u dfRequests=%u dfConfirmed=%u",
            stats.regrabs,stats.edgeTests,stats.slices,stats.drives,stats.stalled,
            stats.weaponHits,stats.suppressed,
            stats.selfHits,stats.guided,stats.slips,stats.dfRequests,stats.dfConfirmed);
        note(line);
    }
    stats=(Metrics){0};
}
static void measured(uint64_t elapsed,uint64_t *sum,uint64_t *peak) {
    *sum+=elapsed;
    if (elapsed>*peak) *peak=elapsed;
}

// HIGGS settings are shared. Change them only inside the paired callbacks,
// with at least one real melee weapon and no unrelated object in either hand.
typedef struct { const char *key; float target; double saved; bool changed; } Tune;
static Tune tuning[]={
    {"slowMovementMassProportion",0.015f,0,false},
    {"grabConstraintAngularTau",0.30f,0,false},
    {"grabConstraintLinearTau",0.26f,0,false},
    {"grabConstraintMaxForceToMassRatio",2200.f,0,false},
    {"grabConstraintLinearMaxForceWeapon",19000.f,0,false},
    {"GrabStartSpeed",600.f,0,false},
    {"GrabStartAngularSpeed",1080.f,0,false},
    // HIGGS switches to separate targets on contact, including a glancing hit.
    {"grabConstraintCollidingAngularTau",0.13f,0,false},
    {"grabConstraintCollidingLinearTau",0.11f,0,false},
    {"grabConstraintTauLerpSpeed",3.0f,0,false},
    {"grabConstraintAngularProportionalRecoveryVelocity",4.f,0,false},
    {"grabConstraintLinearProportionalRecoveryVelocity",3.5f,0,false}
};
static bool lightGrip,tuned,tuneFailed,tuneReported;
static void restoreTuning(void) {
    if (!tuned) return;
    tuned=false;
    for (unsigned i=0;i<sizeof tuning/sizeof *tuning;i++) {
        Tune *s=&tuning[i];
        if (!s->changed) continue;
        double now;
        if (!h->api->read(h,s->key,&now) ||
            (now==s->target && !h->api->write(h,s->key,s->saved))) {
            tuned=true;
            if (!tuneFailed) note("Grip restore incomplete. Restart Skyrim.");
            tuneFailed=true;
        } else s->changed=false;
    }
}
static void lighten(void) {
    if (!lightGrip || tuneFailed || tuned || !h->api->read || !h->api->write) return;
    bool melee=false;
    for (int i=0;i<2;i++) {
        Byte *ref=h->api->held(h,i);
        if (!ref) continue;
        if (ref[0x1a]!=0x3d) return;
        int kind=weaponKind(ptr(ref,0x40));
        if (kind<1 || kind>6) return;
        melee=true;
    }
    if (!melee) return;
    unsigned changed=0;
    for (unsigned i=0;i<sizeof tuning/sizeof *tuning;i++) {
        Tune *s=&tuning[i];
        if (!h->api->read(h,s->key,&s->saved)) continue;
        if (i==0 ? s->saved<=s->target : s->saved>=s->target) continue;
        if (h->api->write(h,s->key,s->target)) {
            tuned=true;s->changed=true;changed++;
        }
    }
    if (!tuneReported) {
        tuneReported=true;
        char line[120];
        snprintf(line,sizeof line,"Light grip active. HIGGS values adjusted during update=%u",changed);
        note(line);
    }
}
static void after(void) {
    uint64_t start=telemetry ? microseconds() : 0;
    restoreTuning();
    if (telemetry && stats.update) {
        measured(start-stats.update,&stats.interval,&stats.maxInterval);
        stats.update=0;
        measured(microseconds()-start,&stats.work,&stats.maxWork);
    }
}
