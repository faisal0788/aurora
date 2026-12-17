#pragma once
#include "studio/slots.h"
#include <math.h>

// A dirty rectangle describes the pixels the host just repainted, not
// the dimensions of the object. Only the model and foundation determine
// object size. The first cell is at the back corner of the diamond.
typedef struct {unsigned char width,depth,narrow;} Footprint;
static Footprint footprintFor(int mesh){
    static const Footprint map[AU_SLOT_COUNT]={
#define AU_FOOTPRINT(id,slot,f,x,y,narrow) [slot]={x,y,narrow},
#include "studio/footprints.inc"
#undef AU_FOOTPRINT
#define CV_PLAN(id,slot,w,d,color) [slot]={w/20,d/20,0},
#include "studio/civil_plans.inc"
#undef CV_PLAN
    };
    return (unsigned)mesh<AU_SLOT_COUNT?map[mesh]:(Footprint){0};
}
static inline void foundationCenter(int x,int y,Footprint plan,float *east,float *south){
    // Host locations are cell centers in 1/256ths of a cell.
    float u=x/256.f+.5f*(plan.width-1),v=y/256.f+.5f*(plan.depth-1);
    *east=(u-v)*30.f;
    *south=(u+v)*30.f;
}
static inline int fitBuilding(Actor *a,int viewW,int viewH,int scrollX,int scrollY){
    Footprint plan=footprintFor(a->mesh);
    if(!plan.width||!plan.depth)return 0;
    int cols=plan.width,rows=plan.depth;
    float east,south;
    foundationCenter(a->anchorU,a->anchorV,plan,&east,&south);
    a->x=(viewW-168)/2-scrollX+lroundf(east);
    a->y=(viewH-32)/2-scrollY+lroundf(south*.5f-a->anchorZ*(15.f/104.f))-1;
    if(a->mesh>=400){
        static const struct {float span,center,bottom,xy,z;} fit[]={
#include "studio/civil_fit.inc"
        };
        a->scale=fit[a->mesh-400].xy;
        a->vertical=fit[a->mesh-400].z;
    }else{
        // The 4x4 yard spans 210 logical pixels. Keep the same calibrated
        // pad and contact margin per cell for smaller footprints.
        float size=26.25f*(cols+rows)/(plan.narrow?56.f:97.f);
        a->scale=a->vertical=fminf(2.65f,fmaxf(.49f,size));
        if(a->mesh==304)a->vertical*=1.21f; // Allied cooling stacks
    }
    return 1;
}
static inline void fitVehicle(Actor *a){
    // Units keep their physical dimensions during turns, mining, docking,
    // damage and clipping. Motion and turret angles are handled by the rig.
    static const float scale[]={
        .884f,.884f,.884f,.933f,.962f,.962f,.962f,.962f,
        1.f,1.f,1.f,.98f,1.f,.91f,1.f,1.f,1.f,.98f,.96f,1.f,
        1.f,1.f,1.f,1.f,1.12f,1.f,1.f,1.1f,1.f,1.f
    };
    // These two aircraft share Air Command's 42.43-unit dock pitch.
    // Keep a fixed size throughout the flight, including at touchdown.
    if(a->mesh==170||a->mesh==173){
        a->scale=a->vertical=a->mesh==170?.6375f:.70f;
        return;
    }
    int id=a->model;
    a->scale=(unsigned)id<sizeof(scale)/sizeof(scale[0])?scale[id]:1.f;
    a->vertical=id<3?.835f:id==3?.912f:id<8?.944f:a->scale;
    // Drawn a little larger than the original sprites for readability.
    a->scale*=1.12f;a->vertical*=1.12f;
}
static inline void fitPerson(Actor *a){
    a->scale=a->model==34?1.20:.932;a->vertical=a->model==34?1.26:1.044;
    if(a->model==45)a->scale=a->vertical=1.36;
    // Infantry are drawn larger than the original sprites.
    a->scale*=1.3f;a->vertical*=1.3f;
}
