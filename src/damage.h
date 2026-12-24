#pragma once

// A short queue gives the game's own hit event priority. This is never
// invoked directly from a physics callback or inside another hit event.
static bool weaponHits;
static struct { U32 actor; uint64_t until; } recent[8];
static unsigned recentIndex;
static void rememberHit(void *target) {
    U32 key=id(target);
    if (!key) return;
    unsigned i=0;
    for (;i<8;i++) if (recent[i].actor==key) break;
    if (i==8) i=recentIndex++%8;
    recent[i].actor=key;
    recent[i].until=millis()+550;
}
static bool hasHit(void *target) {
    U32 key=id(target);
    for (int i=0;i<8;i++)
        if (recent[i].actor==key && millis()<recent[i].until) return true;
    return false;
}
#ifdef HOST_TEST
static bool guarding(void *actor);
static bool damageAllowed(void *p,void *actor);
static bool deliverHit(void *p,void *actor,void *weapon,bool offhand,Point pos,Point dir);
#else
static bool guarding(void *actor) {
    typedef bool (*Block)(void*);
    return ((Block)(image+0x611680))(actor);
}
static bool damageAllowed(void *p,void *actor) {
    typedef bool (*Ghost)(void*);
    typedef bool (*Check)(void*,void*);
    return !((Ghost)(image+0x5daae0))(actor) &&
           ((Check)(image+0x5f0560))(actor,p) && ((Check)(image+0x5efc20))(p,actor);
}
static bool deliverHit(void *p,void *actor,void *weapon,bool offhand,Point pos,Point dir) {
    // VR HitData::Populate accepts an InventoryEntryData. This borrowed,
    // plain weapon entry never enters either inventory. Let the engine
    // compute damage and apply it through Actor::GetHit.
    struct Entry { void *form,*extraLists; int count,pad; } entry={weapon,NULL,1,0};
    _Static_assert(sizeof entry==0x18,"InventoryEntryData VR");
    _Alignas(16) Byte data[0x90]={0};
    typedef void (*Lifetime)(void*);
    typedef void (*Populate)(void*,void*,void*,struct Entry*,bool);
    typedef void (*GetHit)(void*,void*);
    ((Lifetime)(image+0x76d000))(data);
    ((Populate)(image+0x76d400))(data,p,actor,&entry,offhand);
    float damage;
    memcpy(&damage,data+0x50,4);
    bool accepted=ptr(data,0x30)==weapon && damage>0 && isfinite(damage) &&
                  !(number(data,0x80)&(1u|2u|0x4000u));
    if (accepted) {
        memcpy(data,&pos,sizeof pos);
        memcpy(data+0x0c,&dir,sizeof dir);
        ((GetHit)(image+0x62f270))(actor,data);
    }
    ((Lifetime)(image+0x76d0f0))(data);
    return accepted;
}
#endif

static struct {
    void *actor,*bone,*ref,*cell;
    bool hand,queued;
    U32 epoch,mask;
    uint64_t due;
    Point pos,dir;
} strike;
static void cancelDamage(void) {
    freeNode(strike.bone);release(strike.actor);release(strike.ref);
    strike.actor=strike.ref=strike.bone=NULL;
}
static void queueDamage(Wound *w) {
    if (!w->probe) return;
    if (dead(w->target)) {
        Hit contact={.target=w->target,.bone=w->bone};
        scheduleCut(&contact,w->ref,w->cell,w->mask);
        return;
    }
    if (!weaponHits || !registered || strike.queued || strike.actor) return;
    if (hasHit(w->target)) { stats.suppressed++;return; }
    keepRef(w->target);keepRef(w->ref);keepNode(w->bone);
    strike.actor=w->target;strike.ref=w->ref;strike.bone=w->bone;
    strike.cell=w->cell;strike.mask=w->mask;strike.hand=w->hand;
    strike.pos=w->impact;strike.dir=w->direction;
    strike.epoch=epoch;strike.due=millis()+85;
}
static void runDamage(Task *task) {
    (void)task;
    void *p=player(),*actor=strike.actor;
    if (!actor || !p || !enabled || !playing || strike.epoch!=epoch ||
        millis()>strike.due+150 || !ptr(p,0x60) || ptr(p,0x60)!=strike.cell ||
        ptr(actor,0x60)!=strike.cell || ptr(strike.ref,0x60)!=strike.cell ||
        !belongs(strike.bone,root(actor)) || !root(strike.ref) ||
        ((number(p,0xc4)>>5)&7)<3 || h->api->twoHands(h) ||
        h->api->held(h,strike.hand)!=strike.ref || !empty(equipped(p,strike.hand^swap)) ||
        (wound.ref==strike.ref && wound.rejected) || !id(actor) || hasHit(actor) ||
        dead(actor) || guarding(actor) || heavy(actor,strike.mask) ||
        !damageAllowed(p,actor) || norm2(sub(world(strike.bone).pos,strike.pos))>60*60) {
        stats.suppressed++;
        return;
    }
    Byte *weapon=ptr(strike.ref,0x40);
    if (!eligible(weapon) || ptr(weapon,0x90) || enchantedInstance(ptr(strike.ref,0x78))) return;
    rememberHit(actor);
    if (deliverHit(p,actor,weapon,strike.hand^swap,strike.pos,strike.dir)) {
        stats.weaponHits++;
        note("Submitted native weapon hit for unreported contact.");
        if (strike.actor) {
            Hit impact={.target=actor,.bone=strike.bone};
            scheduleCut(&impact,strike.ref,strike.cell,strike.mask);
        }
    } else {
        stats.suppressed++;
        note("Weapon hit skipped by HitData validation.");
    }
}
static void finishDamage(Task *task) {
    (void)task;
    cancelDamage();strike.queued=false;
}
static const struct TaskMethods damageMethods={runDamage,finishDamage};
static Task damageTask={&damageMethods};
static void processDamage(void) {
    if (!strike.actor || strike.queued || millis()<strike.due) return;
    strike.queued=true;
    tasks->add(&damageTask);
}
