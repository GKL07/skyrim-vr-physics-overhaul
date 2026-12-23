#pragma once
// Skyrim VR 1.4.15 bhkPickData. The output collidable belongs to the
// closest hit. Never continue a cast through terrain or some other object.
typedef struct {
    _Alignas(16) float from[4],to[4];
    U32 shapeFilter,filter,pad[2];
    float normal[4],fraction;
    U32 extra,key,pad1,keys[8],level,pad2[3];
    void *collidable,*pad3;
    float ray[4];
    void *cache,*closest,*all,*temporary;
    U32 failed[4];
} Pick;
_Static_assert(offsetof(Pick,filter)==0x24 && offsetof(Pick,fraction)==0x40 &&
               offsetof(Pick,collidable)==0x80 && offsetof(Pick,ray)==0x90 &&
               sizeof(Pick)==0xd0 && _Alignof(Pick)==16,"VR bhkPickData");
#ifdef HOST_TEST
static void pickWorld(void *tes,Pick *pick);
static void *hitNode(void *col);
static void *hitRef(void *col);
#else
static void pickWorld(void *tes,Pick *pick) {
    typedef void *(*PickObject)(void*,Pick*);
    ((PickObject)(image+0x168b70))(tes,pick);
}
static void *hitNode(void *col) {
    typedef void *(*Find)(void*);
    return ((Find)(image+0xe01fe0))(col);
}
static void *hitRef(void *col) {
    typedef void *(*Find)(void*);
    return ((Find)(image+0x3b4940))(col);
}
#endif

static bool tipCheck;
static void acceptContact(Blade *b,bool hand,void *target,void *bone,Point axis,float depth,bool probe) {
    keepRef(b->ref);keepRef(target);keepNode(bone);keepNode(b->node);
    wound=(Wound){.phase=CONTACT,.hand=hand,.ref=b->ref,.node=b->node,
        .target=target,.bone=bone,.cell=ptr(b->ref,0x60),.axis=axis,.depth=depth,
        .entry=localPoint(world(bone),world(b->node).pos),.deadline=millis()+250,
        .localAxis=rotate(transpose(world(b->node).axes),axis),.probe=probe};
}
static void checkTip(void *p,bool hand) {
    Blade *b=&hands[hand];
    if (!tipCheck || !penetrate || wound.phase!=CLEAR || !b->ref ||
        b->samples<3 || b->dropped || millis()<b->nextProbe) return;
    int kind=weaponKind(ptr(b->ref,0x40));
    if (kind!=1 && kind!=2 && kind!=5) return;
    stats.blades++;
    Segment blade;
    if (!guardSegment(b,&blade)) return;
    stats.segments++;
    Point delta=sub(blade.tip,blade.base);
    float length=sqrtf(norm2(delta)),speed2=norm2(b->travel);
    if (!(length>7 && speed2>0.36f && speed2<2304)) return;
    Point axis=mul(delta,1/length);
    float forward=dot(b->travel,axis);
    // Require hilt motion down the actual long axis. Turning a stationary
    // wrist, lateral cuts and motion opposite the point cannot insert.
    if (!(forward>0.70f*sqrtf(speed2)) || h->api->twoHands(h) ||
        h->api->held(h,!hand)==b->ref || ptr(p,0x60)!=ptr(b->ref,0x60)) return;
    void *tes=ptr(image,0x2feb6f8);
    float scale;
    memcpy(&scale,image+0x15b78f4,4);
    if (!tes || !(scale>0.001f && scale<0.1f)) return;
    // Project a little beyond the mesh so a constrained tip that stopped
    // at the surface can still register. Only count the distal blade.
    Point start=add3(blade.tip,mul(axis,-fminf(length*0.55f,forward+12.f)));
    Point end=add3(blade.tip,mul(axis,3.f));
    start=mul(start,scale);end=mul(end,scale);
    Point ray=sub(end,start);
    Pick pick={.from={start.x,start.y,start.z,0},.to={end.x,end.y,end.z,0},
        .filter=6,.ray={ray.x,ray.y,ray.z,0},.fraction=1.f,
        .extra=UINT32_MAX,.key=UINT32_MAX,.keys={UINT32_MAX}};
    stats.probes++;
    pickWorld(tes,&pick);
    void *col=pick.collidable;
    if (!col || pick.failed[0] || !(pick.fraction>=0 && pick.fraction<1)) return;
    stats.objects++;
    U32 filter=number(col,0x2c),layerId=filter&127;
    if (layerId!=8 && layerId!=32 && layerId!=33) return;
    Byte *target=hitRef(col);
    if (!target || target==p || target[0x1a]!=0x3e ||
        ptr(target,0x60)!=ptr(p,0x60)) return;
    void *bone=hitNode(col);
    if (!bone || !belongs(bone,root(target)) || !validPose(world(bone))) return;
    stats.bipeds++;
    U32 mask=coverage((filter>>8)&31);
    if (!mask || heavy(target,mask)) {
        stats.protected++;
        b->nextProbe=millis()+140;
        return;
    }
    float depth=fminf(kind==2 ? 8 : 16,6.f+forward*1.5f);
    acceptContact(b,hand,target,bone,axis,depth,true);
}
