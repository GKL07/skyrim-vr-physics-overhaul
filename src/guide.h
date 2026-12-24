#pragma once
// VR 1.4.15 PlayerCharacter::unk3F0, kNode_LeftHandBone / RightHandBone.
// This callback runs before HIGGS substitutes the physics-adjusted hands.
static bool handPose(void *p,bool left,Pose *out) {
    void *node=ptr(p,0x3f0+(left ? 52u : 53u)*8);
    if (!node) return false;
    *out=world(node);
    return validPose(*out);
}

static void beginGuide(void *p,Wound *w,Pose bone,Pose blade) {
    Pose hand;
    if (!handPose(p,w->hand,&hand)) return;
    Point natural=worldPoint(hand,w->grip.pos);
    if (norm2(sub(natural,blade.pos))>26*26) return;
    Matrix rotation=product(hand.axes,w->grip.axes);
    if (dot(rotate(rotation,w->localAxis),w->axis)<0.80f) return;
    w->handEntry=localPoint(bone,hand.pos);
    w->entryAxes=product(transpose(bone.axes),blade.axes);
    w->guided=true;
}

// Slider in the struck bone's frame. Only the player's axial hand travel
// feeds the blade in and out. Keep the physics motor and the real sword,
// with no writes to the hand, skeleton or actor physics.
static bool alignBlade(void *p,Wound *w,Pose bone) {
    Pose hand,current;
    if (!handPose(p,w->hand,&hand)) return false;
    h->api->getGrip(h,&current,w->hand);
    if (!validPose(current) || !samePose(current,w->shifted)) return false;
    Matrix rotation=product(bone.axes,w->entryAxes);
    Point axis=rotate(rotation,w->localAxis);
    Point handDelta=sub(hand.pos,worldPoint(bone,w->handEntry));
    float travel=dot(handDelta,axis);
    float sideways=norm2(handDelta)-travel*travel;
    Point freeAxis=rotate(product(hand.axes,w->grip.axes),w->localAxis);
    if (!(travel>-10 && travel<48 && sideways<23*23 && dot(axis,freeAxis)>0.68f)) return false;
    // Keep a little resistance while withdrawing, then let the hilt free.
    float limit=fminf(w->tipDistance*0.72f,36.f);
    float drive=fminf(limit,w->depth+travel*(travel<0 ? 1.65f : 1.f));
    Point desired=add3(worldPoint(bone,w->entry),mul(axis,drive));
    if (norm2(sub(desired,worldPoint(hand,w->grip.pos)))>32*32) return false;
    Pose target={product(transpose(hand.axes),rotation),localPoint(hand,desired),w->grip.scale};
    if (!validPose(target)) return false;
    if (!samePose(current,target)) {
        h->api->setGrip(h,w->hand,&target);
        w->shifted=target;
    }
    w->axis=axis;
    stats.guided++;
    return true;
}
