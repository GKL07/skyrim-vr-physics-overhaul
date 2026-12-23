#pragma once
// No spell, charge, perk, or inventory edits. Keeping the actual weapon
// equipped allows Skyrim and other plugins to process their own hits.
static bool guardSpellHand,guardEffects;
static const char enchantedNotice[]="Enchanted weapon - kept equipped";
static const char spellNotice[]="Spell in other hand - kept equipped";
static const char infusionNotice[]="Active infusion guard - kept equipped";

static const char *magicEquip(void *p,const Byte *weapon,bool left) {
    // TESObjectWEAP::enchantable at 0x88, enchantment pointer at +8.
    // A full-charge or infinite weapon need not have ExtraCharge.
    if (ptr(weapon,0x90)) return enchantedNotice;
    const Byte *other=equipped(p,!left);
    if (guardSpellHand && other && other[0x1a]==0x16) return spellNotice; // SPEL
    return NULL;
}
static bool enchantedInstance(const Byte *bits) {
    // Use presence even for a zero charge. Do not inspect, copy or
    // synthesize the enchantment object's effect list.
    return bits && ((bits[0x9b/8] & (1u<<(0x9b%8))) || // ExtraEnchantment
                    (bits[0x28/8] & (1u<<(0x28%8))));  // ExtraCharge
}

// TESForm::sourceFiles is a TESFileArray (BSStaticArray). Match by
// filename, including overrides, independent of the profile's load order.
static bool fromConduit(void *form) {
    void *files=form ? ptr(form,8) : NULL;
    void *entries=files ? ptr(files,0) : NULL;
    if (!entries) return false;
    U32 count=number(files,8);
    if (count>4096) return false;
    static const char expected[]="conduit.esp";
    for (U32 i=0;i<count;i++) {
        Byte *file=ptr(entries,i*sizeof(void*));
        if (!file) continue;
        for (size_t j=0;j<sizeof expected;j++) {
            Byte c=file[0x58+j];
            if (c>='A' && c<='Z') c+='a'-'A';
            if (c!=expected[j]) break;
            if (!c) return true;
        }
    }
    return false;
}

typedef struct EffectVisitor EffectVisitor;
struct EffectMethods {
    void (*destroy)(EffectVisitor*,unsigned);
    int (*visit)(EffectVisitor*,void*);
};
struct EffectVisitor {
    const struct EffectMethods *methods;
    void *weapon;
    bool protect;
};
static void destroyVisitor(EffectVisitor *v,unsigned flags) { (void)v;(void)flags; }
static int visitEffect(EffectVisitor *v,void *effect) {
    // SKSEVR BSContainer::ForEachResult: abort=0, continue=1.
    if (!effect || (number(effect,0x7c)&0x48000)) return 1; // inactive or dispelled
    if (ptr(effect,0x58)!=v->weapon) {
        // Do not classify permanent helper abilities as infusions.
        float duration,elapsed;
        memcpy(&duration,(Byte*)effect+0x74,sizeof duration);
        memcpy(&elapsed,(Byte*)effect+0x70,sizeof elapsed);
        if (!(duration>0 && elapsed<duration)) return 1;
        void *item=ptr(effect,0x48);
        if (!fromConduit(ptr(effect,0x40)) &&
            !(item && fromConduit(ptr(item,0x10)))) return 1;
    }
    v->protect=true;
    return 0;
}
#ifdef HOST_TEST
static void visitMagic(void *target,EffectVisitor *visitor);
#else
static void visitMagic(void *target,EffectVisitor *visitor) {
    // MagicTarget::ForEachActiveEffect (VR 1.4.15, ID 33756). Let
    // the game own traversal of its BSLocklessSimpleList.
    typedef void (*Visit)(void*,EffectVisitor*);
    ((Visit)(image+0x558580))(target,visitor);
}
#endif
static bool infused(void *p,void *weapon) {
    if (!guardEffects) return false;
    static const struct EffectMethods methods={destroyVisitor,visitEffect};
    EffectVisitor visitor={&methods,weapon,false};
    visitMagic((Byte*)p+0x98,&visitor);
    return visitor.protect;
}
