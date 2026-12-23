// Keep equipped-weapon integrations in control of the weapon and its release.
// A loaded module is a conservative veto, not proof its gameplay is enabled.
#pragma once
enum Companion {
    PENETRATION=1, WIELD=2, PARRY=4, SWAP=8, THROW=16, OAR=32,
    PLANCK=64, COLLISION=128
};
static U32 companions(void) {
    static const struct { const char *file; U32 bit; } mods[]={
        {"ImmersiveWeaponPenetrationVR.dll",PENETRATION},
        {"TrueWieldVR.dll",WIELD},
        {"WeaponCollision.dll",PARRY},
        {"SwapDropAndHoldRedux.dll",SWAP},
        {"WeaponThrowVR.dll",THROW},
        {"OpenAnimationReplacer.dll",OAR},
        {"activeragdoll.dll",PLANCK},
        {"PhysicalCollisionVR.dll",COLLISION}
    };
    U32 mask=0;
    for (size_t i=0;i<sizeof mods/sizeof mods[0];i++) {
        if (present(mods[i].file)) {
            mask|=mods[i].bit;
            note(mods[i].file);
        }
    }
    return mask;
}
static bool veto(U32 mask) {
    return (mask & (PENETRATION|WIELD|PARRY|SWAP|THROW|COLLISION))!=0;
}

// PLANCK interface 001. Read-only. Immersive Weapon Penetration can change
// these thresholds from its MCM, so never cache or override them.
typedef struct Planck Planck;
struct Planck { const struct PlanckMethods *api; };
struct PlanckMethods {
    U32 (*build)(Planck*);
    Frame unused[12];
    bool (*read)(Planck*,const char*,double*);
};
_Static_assert(offsetof(struct PlanckMethods,read)==13*8,"PLANCK interface 001");
static void checkPlanck(Messaging *messaging,U32 owner) {
    Planck *(*get)(U32)=NULL;
    messaging->dispatch(owner,0x92f38745,&get,sizeof get,"PLANCK");
    Planck *planck=get ? get(1) : NULL;
    if (!planck || planck->api->build(planck)!=80300) {
        note("PLANCK 0.8.3 interface unavailable. Skipping settings check.");
        return;
    }
    double speed,angle;
    if (planck->api->read(planck,"hitStabSpeedThreshold",&speed) &&
        planck->api->read(planck,"hitStabDirectionThreshold",&angle) &&
        speed>=0 && angle>=-1 && angle<1)
        note("PLANCK stab settings readable. No overrides applied.");
    else note("Check PLANCK stab settings.");
}

typedef struct {
    U32 previous, recent, delay, heldId;
    bool protected;
} Slot;

static void trackEquipped(Slot *slot,U32 current) {
    if (slot->delay) slot->delay--;
    if (slot->previous!=current) {
        if (slot->previous) {
            slot->recent=slot->previous;
            slot->delay=45;
        }
        slot->previous=current;
    }
}
static bool matches(const Slot *slot,U32 base) {
    return base && (slot->previous==base || (slot->delay && slot->recent==base));
}
// HIGGS has a single global throw factor. Never boost either hand if one
// hand may be carrying an equipped mod's weapon through a release or regrip.
static bool protectTransfer(Slot slots[2],bool left,void *held,U32 otherProtectedId) {
    Slot *slot=&slots[left];
    U32 current=id(held);
    bool changed=slot->heldId!=current;
    if (changed || !held) {
        if (slot->heldId) note(left ? "Left HIGGS grip ended." : "Right HIGGS grip ended.");
        slot->heldId=current;
        slot->protected=false;
        if (held) note(left ? "Left HIGGS object detected." : "Right HIGGS object detected.");
    }
    if (held && !slot->protected) {
        U32 base=id(ptr(held,0x40));
        if (!current || !base || current==otherProtectedId || matches(&slots[0],base) || matches(&slots[1],base)) {
            note("Possible equipped weapon transfer. Leaving throw velocity unchanged.");
            slot->protected=true;
        }
    }
    return slot->protected;
}
