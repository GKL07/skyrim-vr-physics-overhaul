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
static void acceptContact(Blade *b,bool hand,void *target,void *bone,Point axis,float depth,
                          bool probe,bool slice,Point pos,Point velocity,U32 mask,float lead) {
    if (wound.phase!=CLEAR || !validPose(world(bone)) || !validPose(world(b->node))) return;
    float speed=sqrtf(norm2(velocity));
    if (!(speed>0.01f && speed<10000) || !(norm2(pos)<1e14f)) return;
    Pose blade=world(b->node);
    float contact=dot(sub(pos,blade.pos),axis);
    if (!(contact>4 && contact<170)) return;
    keepRef(b->ref);keepRef(target);keepNode(bone);keepNode(b->node);
    wound=(Wound){.phase=CONTACT,.hand=hand,.ref=b->ref,.node=b->node,
        .target=target,.bone=bone,.cell=ptr(b->ref,0x60),.axis=axis,.depth=depth,
        .entry=localPoint(world(bone),blade.pos),.deadline=millis()+250,
        .localAxis=rotate(transpose(blade.axes),axis),.probe=probe,.slice=slice,
        .surface=localPoint(world(bone),pos),.tipDistance=contact-lead,.mask=mask,
        .impact=pos,.direction=mul(velocity,1.f/speed)};
}

// Return true on any obstruction. Only an eligible actor starts a response.
static bool castBlade(void *p,Blade *b,bool hand,Point start,Point end,Point axis,
                      Point velocity,float depth,bool slice,float lookAhead) {
    void *tes=ptr(image,0x2feb6f8);
    float scale;
    memcpy(&scale,image+0x15b78f4,4);
    if (!tes || !(scale>0.001f && scale<0.1f)) return false;
    Point origin=start,path=sub(end,start);
    if (!(norm2(path)>0.01f && norm2(path)<120*120)) return false;
    // A cast sampling a moving blade may hit that exact blade first.
    // Restart just inside its surface once, retaining the original end.
    // Never bypass a shield, another weapon or any piece of scenery.
    void *col=NULL;
    float fraction=0;
    Point to=mul(end,scale);
    Byte *rigid=body(b->node);
    for (int i=0;i<2;i++) {
        Point from=mul(add3(origin,mul(path,fraction)),scale);
        Point ray=sub(to,from);
        Pick pick={.from={from.x,from.y,from.z,0},.to={to.x,to.y,to.z,0},
            .filter=6,.ray={ray.x,ray.y,ray.z,0},.fraction=1.f,
            .extra=UINT32_MAX,.key=UINT32_MAX,.keys={UINT32_MAX}};
        stats.probes++;
        if (slice) stats.edgeTests++;
        pickWorld(tes,&pick);
        col=pick.collidable;
        if (!col || pick.failed[0] || !(pick.fraction>=0 && pick.fraction<1)) return false;
        stats.objects++;
        fraction+=(1.f-fraction)*pick.fraction;
        if (!rigid || col!=rigid+0x20) break;
        stats.selfHits++;
        fraction+=0.08f/sqrtf(norm2(path));
        if (i || fraction>=1) return false;
    }
    U32 filter=number(col,0x2c),layerId=filter&127;
    if (layerId!=8 && layerId!=32 && layerId!=33) return true;
    Byte *target=hitRef(col);
    if (!target || target==p || target[0x1a]!=0x3e ||
        ptr(target,0x60)!=ptr(p,0x60)) return true;
    void *bone=hitNode(col);
    if (!bone || !belongs(bone,root(target)) || !validPose(world(bone))) return true;
    stats.bipeds++;
    U32 mask=coverage((filter>>8)&31);
    if (!mask || heavy(target,mask) || (!dead(target) && guarding(target))) {
        stats.protected++;
        b->nextProbe=millis()+140;
        return true;
    }
    Point pos=add3(origin,mul(path,fraction));
    // A predictive ray can reach the skin before the point has arrived.
    // Subtract that gap from measured penetration even if the grip moves.
    float lead=fmaxf(0,lookAhead-(1.f-fraction)*dot(path,axis));
    acceptContact(b,hand,target,bone,axis,depth,true,slice,pos,velocity,mask,slice ? 0 : lead);
    return true;
}
static void checkTip(void *p,bool hand) {
    Blade *b=&hands[hand];
    if (!tipCheck || (!penetrate && !slicing) || !b->ref || b->samples<2 || b->dropped) return;
    int kind=weaponKind(ptr(b->ref,0x40));
    if (kind!=1 && kind!=2 && kind!=5) return;
    stats.blades++;
    Segment blade;
    if (!guardSegment(b,&blade)) { b->haveEdge=false;return; }
    stats.segments++;
    Point playerPos;
    memcpy(&playerPos,(Byte*)p+0x54,sizeof playerPos);
    uint64_t now=millis(),dt=now-b->oldTime;
    Segment prior={add3(b->oldBase,playerPos),add3(b->oldTip,playerPos)};
    bool continuous=b->haveEdge && dt>0 && dt<=100;
    b->oldBase=sub(blade.base,playerPos);b->oldTip=sub(blade.tip,playerPos);
    b->oldTime=now;b->haveEdge=true;
    if (b->samples<3 || wound.phase!=CLEAR || now<b->nextProbe ||
        h->api->twoHands(h) || h->api->held(h,!hand)==b->ref ||
        ptr(p,0x60)!=ptr(b->ref,0x60)) return;
    Point delta=sub(blade.tip,blade.base);
    float length=sqrtf(norm2(delta)),speed2=norm2(b->travel);
    if (!(length>7 && speed2<64*64)) return;
    Point axis=mul(delta,1/length);
    float forward=dot(b->travel,axis);
    // Cover the last tip position at lower frame rates. Reject movement
    // back towards the hilt. Allow a short lead for the motor to respond.
    if (penetrate && forward>0.6f && forward>0.61f*sqrtf(speed2)) {
        float depth=fminf(kind==2 ? 11 : 22,11.f+forward*1.5f);
        Point start=add3(blade.tip,mul(axis,-fminf(length*0.74f,forward+14.f)));
        float lead=fminf(kind==2 ? 4.f : 8.f,2.f+forward*0.6f);
        Point end=add3(blade.tip,mul(axis,lead));
        if (castBlade(p,b,hand,start,end,axis,b->travel,depth,false,lead)) return;
    }
    if (!continuous || !slicing) return;
    // Follow the middle and outer edge between updates. Only cast for a
    // transverse stroke. A wrist pivot can move the edge with a still hilt.
    for (int i=0;i<2;i++) {
        float along=i==0 ? 0.87f : 0.53f;
        Point old=add3(prior.base,mul(sub(prior.tip,prior.base),along));
        Point point=add3(blade.base,mul(delta,along));
        Point movement=sub(point,old);
        float distance=sqrtf(norm2(movement));
        if (!(distance>0.8f && distance<65 && distance*1000>dt*72.f &&
              fabsf(dot(movement,axis))<0.70f*distance)) continue;
        // Give a fast edge a short lead so a contact can release the
        // collision before the next Havok step stops the full weapon.
        float lead=fminf(6.f,1.3f+0.45f*distance);
        Point end=add3(point,mul(movement,lead/distance));
        castBlade(p,b,hand,old,end,axis,movement,0,true,0);
        if (wound.phase!=CLEAR || now<b->nextProbe) return;
    }
}
