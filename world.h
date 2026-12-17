#pragma once
#include <SDL2/SDL.h>
#include <string.h>
#define DRAW_LIST 1024
typedef struct {
    int id,role,model,mesh,x,y,x0,y0,x1,y1,color,selected,anim,ground,owner,first,amount;
    float a,b,health,phase,scale,vertical;
    char name[25];
    float sx,sy,travel,velocity,lean,turn,build,pulse;
    unsigned sample;
    int localSelection,mission;
    // Host coordinates of the first foundation cell, aircraft or airborne unit.
    int anchorU,anchorV,anchorZ,ownStructure;
    float recoil,animTime,fallen,workRate,gate,healthTrail;
    int poseIndex,historySlot,resetPose;
    float pitch,bank,bounce,rotorPhase,rotorPower,unloading,powerLoss;
    int pickX,pickY,hasPick;
    float elevation;
    // Built from the object list, not from a draw of the 2D frame.
    int synthetic;
    // Height above the ground in view units, parachute and invulnerability state.
    float air;
    int chute,curtain;
    // Player-owned ore trucks only. The render thread never reads the host.
    float load,gemShare,bedFill;
    int capacity,submitted;
} Actor;
// The host can recycle an address for a different building. Its address
// and class alone cannot identify a stored foundation.
static inline int sameFoundation(const Actor *a,unsigned id,unsigned owner,int x,int y,int z,const char *name){
    return a->role==2&&(unsigned)a->id==id&&(unsigned)a->owner==owner&&
           a->anchorU==x&&a->anchorV==y&&a->anchorZ==z&&!strncmp(a->name,name,24);
}
extern Actor live[DRAW_LIST];
extern int live_count,mesh_ready;
extern int battlefieldX,battlefieldY;
extern int sceneX,sceneY;
// Conservative extents from the last camera. The producer still checks
// ownership and visibility independently of the presentation lens.
typedef struct {int left,top,right,bottom,active;} ViewExtent;
extern ViewExtent orbitExtent;
extern SDL_SpinLock extentLock;
static inline ViewExtent cameraExtent(void){
    SDL_AtomicLock(&extentLock);
    ViewExtent e=orbitExtent;
    SDL_AtomicUnlock(&extentLock);
    return e;
}
static inline int outsideExtent(ViewExtent e,int x,int y,int w,int h){
    return x < -1500-e.left || y < -950-e.top ||
           x > w+1500+e.right || y > h+950+e.bottom;
}
void sampleGroundColors(const uint32_t *out,int k,int w,int h);
int economyMode(void);
int nativeBacking(void);
void warmWorld(void);
void loadingResources(int w,int h);
void prepare_world(int w,int h);
void render_world(int w,int h,int k,int ww,int wh,SDL_Rect dst,SDL_Texture *source);
