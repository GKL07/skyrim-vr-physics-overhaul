#pragma once
#include <math.h>
#include <string.h>

// NiTransform and the trailing payload of PLANCK interface 001.
typedef struct { float x,y,z; } Point;
typedef struct { float m[3][3]; } Matrix;
typedef struct { Matrix axes; Point pos; float scale; } Pose;
typedef struct {
    Byte *target, *source;
    U32 weapon, projectile, flags, pad;
    void *data;
    Point pos, velocity;
    void *bone;
    const char *name;
    bool left;
} Hit;
_Static_assert(sizeof(Pose)==0x34 && offsetof(Hit,pos)==0x28 && offsetof(Hit,left)==0x50,"VR layouts");
static Point add3(Point a,Point b) { return (Point){a.x+b.x,a.y+b.y,a.z+b.z}; }
static Point mul(Point a,float k) { return (Point){a.x*k,a.y*k,a.z*k}; }
static Point sub(Point a,Point b) { return add3(a,mul(b,-1)); }
static float dot(Point a,Point b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static float norm2(Point a) { return dot(a,a); }
static Point rotate(Matrix r,Point a) {
    Point v={0};
    for (int i=0;i<3;i++) {
        float *c=r.m[i];
        float value=c[0]*a.x+c[1]*a.y+c[2]*a.z;
        if (i==0) v.x=value;
        else if (i==1) v.y=value;
        else v.z=value;
    }
    return v;
}
static Matrix transpose(Matrix r) {
    Matrix t;
    for (int i=0;i<3;i++) for (int j=0;j<3;j++) t.m[i][j]=r.m[j][i];
    return t;
}
static Matrix product(Matrix a,Matrix b) {
    Matrix r={0};
    for (int i=0;i<3;i++) for (int j=0;j<3;j++)
        for (int k=0;k<3;k++) r.m[i][j]+=a.m[i][k]*b.m[k][j];
    return r;
}
static Point localPoint(Pose p,Point world) {
    return mul(rotate(transpose(p.axes),sub(world,p.pos)),1.f/p.scale);
}
static Point worldPoint(Pose p,Point local) {
    return add3(p.pos,mul(rotate(p.axes,local),p.scale));
}
static Point angles(Matrix r) {
    float y=asinf(fmaxf(-1.f,fminf(1.f,-r.m[0][2])));
    if (fabsf(r.m[0][2])>0.99999f)
        return (Point){0,y,-atan2f(r.m[1][0],r.m[1][1])};
    return (Point){atan2f(r.m[1][2],r.m[2][2]),y,atan2f(r.m[0][1],r.m[0][0])};
}
static bool validPose(Pose pose) {
    if (!(pose.scale>0.01f && pose.scale<20 && norm2(pose.pos)<1e14f)) return false;
    Matrix unit=product(pose.axes,transpose(pose.axes));
    for (int i=0;i<3;i++) for (int j=0;j<3;j++)
        if (!(fabsf(unit.m[i][j]-(i==j))<0.035f)) return false;
    return true;
}
static Pose world(void *obj) {
    Pose p;
    memcpy(&p,(Byte*)obj+0x7c,sizeof p);
    return p;
}
static void *root(void *ref) {
    void *loaded=ptr(ref,0x68);
    return loaded ? ptr(loaded,0x68) : NULL;
}
static bool belongs(void *bone,void *skeleton) {
    for (unsigned i=0;bone && i<64;i++,bone=ptr(bone,0x30))
        if (bone==skeleton) return true;
    return false;
}
static Byte *body(void *obj) {
    void *collision=ptr(obj,0x40);
    void *wrapper=collision ? ptr(collision,0x20) : NULL;
    return wrapper ? ptr(wrapper,0x10) : NULL;
}
// Havok biped part -> Skyrim armor biped slot mask.
static U32 coverage(unsigned part) {
    switch (part) {
    case 1: return 1|2|4096;
    case 2: case 3: case 4: case 5: case 8: case 11: case 14: return 4;
    case 6: case 12: return 8|16;
    case 7: case 13: return 8;
    case 9: case 15: return 128|256;
    case 10: case 16: return 128;
    default: return 0;
    }
}
static bool heavy(void *actor,U32 slots) {
    void *extra=ptr(actor,0x70);
    for (int i=0;extra && i<512;i++,extra=ptr(extra,8)) {
        if (ptr(extra,0)!=image+0x15a65d0) continue;
        void *changes=ptr(extra,16);
        if (!changes || ptr(changes,8)!=actor) return true;
        void *node=ptr(changes,0);
        for (int n=0;node && n<16384;n++,node=ptr(node,8)) {
            void *entry=ptr(node,0);
            Byte *armor=entry ? ptr(entry,0) : NULL;
            if (!armor || armor[0x1a]!=0x1a || !(number(armor,0x1b8)&slots) ||
                number(armor,0x1bc)!=1) continue;
            void *list=ptr(entry,8);
            for (int k=0;list && k<512;k++,list=ptr(list,8)) {
                void *data=ptr(list,0);
                Byte *bits=data ? ptr(data,8) : NULL;
                if (bits && (bits[2]&0xc0)) return true;
            }
            if (list) return true;
        }
        return node!=NULL;
    }
    return extra!=NULL;
}
// A PLANCK event identifies a hand, not a unique striking object. Require
// a blade in that hand, an outboard contact and recent forward blade travel.
static bool thrust(Pose weapon,Point travel,Hit *e,int kind,Point *direction,float *depth) {
    if ((kind!=1 && kind!=2 && kind!=5) || !validPose(weapon)) return false;
    Point ray=sub(e->pos,weapon.pos);
    float length=sqrtf(norm2(ray)), speed=sqrtf(norm2(e->velocity));
    float reach=kind==2 ? 42 : kind==1 ? 88 : 130;
    if (!(length>6 && length<=reach*weapon.scale && speed>55 && speed<3000)) return false;
    Point axis=mul(ray,1/length);
    Point local=rotate(transpose(weapon.axes),axis);
    // Stock meshes point down a major local axis. Reject glancing hits.
    if (!(fmaxf(fabsf(local.x),fmaxf(fabsf(local.y),fabsf(local.z)))>0.80f &&
          dot(e->velocity,axis)>0.78f*speed && dot(travel,axis)>0.45f &&
          norm2(travel)<3600)) return false;
    *direction=axis;
    *depth=fminf(length*0.55f,fminf(kind==2 ? 11.f : 22.f,10.f+speed*0.04f));
    return true;
}

// PLANCK supplies velocity at the contact. A wrist cut can have a stationary hilt.
static bool cutContact(Pose blade,Point travel,Hit *e,int kind) {
    if (!validPose(blade)) return false;
    Point ray=sub(e->pos,blade.pos);
    float length=sqrtf(norm2(ray)),speed=sqrtf(norm2(e->velocity));
    float limit=(kind==2 ? 42 : kind==1 ? 88 : 130)*blade.scale;
    if (!(length>6 && length<limit && speed>100 && speed<3000 &&
          norm2(travel)<3600)) return false;
    Point axis=mul(ray,1/length);
    Point local=rotate(transpose(blade.axes),axis);
    return fmaxf(fabsf(local.x),fmaxf(fabsf(local.y),fabsf(local.z)))>0.80f &&
           fabsf(dot(axis,e->velocity))<0.65f*speed;
}
