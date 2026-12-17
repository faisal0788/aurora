// Scene coordinates are independent of the view. Integrate observed changes
// exactly once per tick. All interpolation, audio and trails run downstream.
#define HISTORY 2048
#include "studio/dynamics.h"
typedef struct {
    unsigned id,seen,sample;
    int model,valid;
    float x,y,a,b,prevX,prevY,prevA,prevB,distance,step,velocity,health,tilt;
    float period,bedFill,workRate,gate,scale,vertical,healthTrail;
    int mesh,color,previousProgress;
    unsigned gateUntil,unloadUntil;
    unsigned at,hit,marked,animSince,missionStart,fired;
    int anim,mission,role;
    float elevation,prevElevation,grade;
    AURide ride;
} Track;
static Track history[HISTORY];
int sceneX,sceneY;
static int camW,camH,weather,lighting,ambience=1,quality=1,balanced,pan;
static unsigned frameStamp,modeUntil;
static float zoomSpeed,mag=1,goal=1,left,topEdge,pivotX,pivotY,zoomX,zoomY,night,wetness;
static float limit(float a,float b,float c){return fmaxf(b,fminf(c,a));}
#include "orbit.inc"
#include "sky-events.inc"
#include "ground-color.inc"
static int hoveredModel;
// The game owns scrolling speed, limits and the AutoScroll preference.
// Give it a physical screen edge even when zoom projects that point into
// the middle of the map. Do this only on free motion, never on a click.
static int cameraEdge(int *x,int *y,int w,int h){
    int dx=(*x>=w-5)-(*x<5),dy=(*y>=h-5)-(*y<5);
    if(!dx&&!dy)return 0;
    float u=ca*dx+sa*dy,v=ca*dy-sa*dx;
    // Nearest of the host's eight directions in the rotated view.
    int ex=fabsf(u)>.414214f*fabsf(v),ey=fabsf(v)>.414214f*fabsf(u);
    *x=ex?(u>0?w-1:0):w/2;
    *y=ey?(v>0?h-1:0):h/2;
    return 1;
}
// A high-rate mouse can send dozens of samples per frame. Only the last
// consecutive hover needs a GPU pick. Do not cross button or key events.
void batchMotion(SDL_Event *e){
    if(!flight||!enabled||referenceView||pan||e->motion.state||!playing())return;
    SDL_Event next;
    for(int n=0;n<128;n++){
        if(SDL_PeepEvents(&next,1,SDL_PEEKEVENT,SDL_FIRSTEVENT,SDL_LASTEVENT)!=1||
           next.type!=SDL_MOUSEMOTION||next.motion.state||
           next.motion.windowID!=e->motion.windowID||next.motion.which!=e->motion.which)break;
        if(SDL_PeepEvents(&next,1,SDL_GETEVENT,SDL_MOUSEMOTION,SDL_MOUSEMOTION)!=1)break;
        *e=next;
    }
}
static float circleDelta(float a){return atan2f(sinf(a),cosf(a));}
static float Xw(float x){return (x-left)*mag;}
static float Yw(float y){return (y-topEdge)*mag;}
static void centerCamera(void){
    waiting.button=rejectedButtons=0;
    zoomSpeed=0;hoveredModel=0;beyondUntil=0;resetOrbit();goal=mag=1;left=topEdge=0;pan=0;
}
static void boundCamera(void){
    left=limit(left,0,camW*(1-1/mag));
    topEdge=limit(topEdge,0,camH*(1-1/mag));
}
void cameraPoint(int *x,int *y,int w,int h,int reverse,float fx,float fy,int freeMove){
    if(!reverse)hoveredModel=0;
    if(referenceView||!enabled||!mesh_ready||(!flight&&mag<=1)||!playing())return;
    if(flight&&freeMove&&!pan&&!cinematic&&cameraEdge(x,y,w,h))return;
    if(*x>=w-168||*y>=h-32||*x<0||*y<0)return;
    if(flight){
        if(reverse){
            if(!nativeLens())mapPointer(x,y,1);
            return;
        }
        Hit hit=readPick(fx,fy);
        if(hit.kind==MODEL_HIT&&!mouseUI.n)hoveredModel=live[hit.index].id;
        if(!useNativePixel(hit)&&!toNative(fx,fy,x,y)&&freeMove&&!follow)extendHover(hit);
        // A stationary pointer over a moving scene can project onto the
        // host's top or left edge. Only the physical edge may start a pan.
        // Orders and drag endpoints still receive the precise world point.
        if(freeMove){
            if(*x<14)*x=14;
            if(*y<14)*y=14;
        }
        return;
    }
    *x=lroundf(limit(reverse?Xw(*x):left+*x/mag,0,w-169));
    *y=lroundf(limit(reverse?Yw(*y):topEdge+*y/mag,0,h-33));
}
// Camera buttons in the bottom bar. Drawn by instruments(), pressed here so
// the click never reaches the game's own bar underneath.
enum {CAM_LEFT,CAM_RIGHT,CAM_LOWER,CAM_RAISE,CAM_OUT,CAM_IN,CAM_RESET,CAM_COUNT};
static SDL_Rect camButton[CAM_COUNT];
static int camHeld=-1;
static unsigned camNext;
static void camAct(int n){
    if(n==CAM_RESET){centerCamera();return;}
    if(n==CAM_OUT||n==CAM_IN){
        pivotZ=focus.z;pivotX=camW*.5f;pivotY=camH*.5f;zoomX=left+pivotX/mag;zoomY=topEdge+pivotY/mag;
        goal=limit(goal*powf(1.195f,n==CAM_IN?1:-1),flight?.75f:1,flight?6:3.6);
        return;
    }
    if(!flight)return;
    if(n==CAM_LEFT)yawTarget-=15;
    if(n==CAM_RIGHT)yawTarget+=15;
    if(n==CAM_LOWER)tiltTarget=limit(tiltTarget-5,18,72);
    if(n==CAM_RAISE)tiltTarget=limit(tiltTarget+5,18,72);
}
static int camPress(const SDL_Event *e,SDL_Window *win){
    if(e->type==SDL_MOUSEBUTTONUP&&e->button.button==SDL_BUTTON_LEFT&&camHeld>=0){camHeld=-1;return 1;}
    if(e->type!=SDL_MOUSEBUTTONDOWN||e->button.button!=SDL_BUTTON_LEFT)return 0;
    int pw,ph,ww,wh;
    SDL_GetWindowSize(win,&ww,&wh);SDL_GetRendererOutputSize(renderer,&pw,&ph);
    if(!ww||!wh)return 0;
    SDL_Point p={e->button.x*pw/ww,e->button.y*ph/wh};
    for(int n=0;n<CAM_COUNT;n++)if(camButton[n].w&&SDL_PointInRect(&p,&camButton[n])){
        camHeld=n;camNext=SDL_GetTicks()+380;camAct(n);modeUntil=SDL_GetTicks()+1200;
        return 1;
    }
    return 0;
}
int lensEvent(const SDL_Event *e,SDL_Window *win, SDL_Rect dst){
    if(!enabled || !playing() || !camW || !mesh_ready)return 0;
    cancelGesture(e);
    if(e->type==SDL_WINDOWEVENT&&e->window.event==SDL_WINDOWEVENT_FOCUS_LOST){
        pan=0;camHeld=-1;digit=recall=-1;stopCoast();return 0;
    }
    if(flight)groupKey(e);
    if(camPress(e,win))return 1;
    int k=(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP)?e->key.keysym.scancode:0;
    if(k&&(e->key.keysym.mod&KMOD_CTRL)){
        int once=e->type==SDL_KEYDOWN&&!e->key.repeat;
        if(flight&&(k==SDL_SCANCODE_LEFTBRACKET||k==SDL_SCANCODE_RIGHTBRACKET)){
            if(once)panSetting(k==SDL_SCANCODE_RIGHTBRACKET?1:-1,e->key.keysym.mod&KMOD_SHIFT);
            return 1;
        }
        if(flight&&k==SDL_SCANCODE_R){
            if(once){showRange=!showRange;cameraNote(showRange?"Primary range guide on":"Primary range guide off");}
            return 1;
        }
        if(k==SDL_SCANCODE_F5){
            if(once){centerCamera();setFlight(!wants3D());modeUntil=SDL_GetTicks()+1700;}
            return 1;
        }
        if(flight&&(k==SDL_SCANCODE_LEFT||k==SDL_SCANCODE_RIGHT||k==SDL_SCANCODE_UP||
            k==SDL_SCANCODE_DOWN||k==SDL_SCANCODE_T||k==SDL_SCANCODE_H||k==SDL_SCANCODE_P)){
            if(once||(e->type==SDL_KEYDOWN&&k!=SDL_SCANCODE_T&&k!=SDL_SCANCODE_H&&k!=SDL_SCANCODE_P)){
                orbitKey(k);modeUntil=SDL_GetTicks()+1550;
            }
            return 1;
        }
    }
    if(rejectOrder(e,win,dst))return 1;
    if(flight&&cinematic&&e->type==SDL_MOUSEMOTION&&!pan)return 1;
    if(k&&(e->key.keysym.mod&KMOD_CTRL)&&(e->type==SDL_KEYUP||e->key.repeat)){
        return k==SDL_SCANCODE_L||k==SDL_SCANCODE_W||k==SDL_SCANCODE_M||k==SDL_SCANCODE_F6||
               k==SDL_SCANCODE_0||k==SDL_SCANCODE_EQUALS||k==SDL_SCANCODE_MINUS;
    }
    if(e->type==SDL_KEYUP)return 0;
    int ctrl=k&&(e->key.keysym.mod&KMOD_CTRL);
    if(ctrl&&k==SDL_SCANCODE_L)lighting=(lighting+1)%3;
    else if(ctrl&&k==SDL_SCANCODE_W)weather=(weather+1)%3;
    else if(ctrl&&k==SDL_SCANCODE_M)ambience=!ambience;
    else if(ctrl&&k==SDL_SCANCODE_F6){
        // Keep the usual Economy shortcut and remember which detailed
        // mode the player was using when they switched away.
        if(e->key.keysym.mod&KMOD_SHIFT){
            balanced=!(quality&&balanced);
            quality=1;
        }else quality=!quality;
    }
    else if(ctrl&&k==SDL_SCANCODE_0){
        if(flight&&(e->key.keysym.mod&KMOD_SHIFT))lensFile(1);else centerCamera();
    }
    else if(e->type==SDL_MOUSEWHEEL|| (ctrl&&(k==SDL_SCANCODE_EQUALS||k==SDL_SCANCODE_MINUS))){
        int x,y,w,h,rw,rh;
        SDL_GetMouseState(&x,&y);SDL_GetWindowSize(win,&w,&h);
        SDL_GetRendererOutputSize(renderer,&rw,&rh);
        if(!dst.w||!dst.h||!w||!h)return 0;
        x=(x*rw/w-dst.x)*(camW+168)/dst.w;
        y=(y*rh/h-dst.y)*(camH+32)/dst.h;
        if(ctrl||x<=0||y<=0){x=camW/2;y=camH/2;}
        if(flight&&cinematic){x=centerX;y=centerY;}else if(x>=camW||y>=camH)return 0;
        float steps=ctrl?(k==SDL_SCANCODE_EQUALS?1:-1):e->wheel.y;
#if SDL_VERSION_ATLEAST(2,0,18)
        if(!ctrl&&e->wheel.preciseY!=0)steps=e->wheel.preciseY;
#endif
        if(!steps)return 0;
        if(!ctrl && e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED)steps=-steps;
        if(flight){
            pivotZ=focus.z;
            if(!ctrl&&!cinematic){
                WorldPoint p=pickGround((x-centerX)/mag,(y-centerY)/mag,focus.x,focus.y,focus.z,ca,sa,si,co,invDistance);
                if(atXY(p.x,p.y).visibility)pivotZ=p.z;
                stopCoast();
            }
        }
        pivotX=x;pivotY=y;zoomX=left+x/mag;zoomY=topEdge+y/mag;
        goal=limit(goal*powf(1.195f,steps),flight?.75f:1,flight?6:3.6);
    }else if(e->type==SDL_MOUSEBUTTONDOWN && e->button.button==2 && (flight||mag>1)){
        int pw,ph,ww,wh;
        SDL_GetWindowSize(win,&ww,&wh);SDL_GetRendererOutputSize(renderer,&pw,&ph);
        if(!ww||!wh||!dst.w||!dst.h)return 0;
        float x=(e->button.x*pw/(float)ww-dst.x)*(camW+168)/dst.w;
        float y=(e->button.y*ph/(float)wh-dst.y)*(camH+32)/dst.h;
        if(x>=camW+168*cinematic||y>=camH+32*cinematic||x<0||y<0)return 0;
        goal=mag;zoomSpeed=0;follow=0;stopCoast();pan=flight&&(SDL_GetModState()&KMOD_CTRL)?2:1;return 1;
    }else if(e->type==SDL_MOUSEBUTTONUP && e->button.button==2 && pan){
        if(pan==1&&motion&&dragTime&&SDL_GetTicks()-dragTime<55){
            coastX=releaseX*acceleration;coastY=releaseY*acceleration;
        }
        pan=0;return 1;
    }
    else if(e->type==SDL_MOUSEMOTION&&pan&&dst.w>0){
        int pw,ph,ww,wh;
        SDL_GetWindowSize(win,&ww,&wh);SDL_GetRendererOutputSize(renderer,&pw,&ph);
        if(!ww||!wh||!dst.h)return 1;
        if(flight){
            float dx=(camW+168)*e->motion.xrel/(float)dst.w*(pw/(float)ww);
            float dy=(camH+32)*e->motion.yrel/(float)dst.h*(ph/(float)wh);
            if(pan==2){
                yawTarget+=.35f*dx;tiltTarget=limit(tiltTarget-.22f*dy,18,72);
                modeUntil=SDL_GetTicks()+1200;
            }else{
                float rate=panRate*((SDL_GetModState()&KMOD_SHIFT)?1.f+1.5f*acceleration:1.f);
                float x0=shiftX,y0=shiftY;
                shiftView(-rate*dx/mag,-rate*dy/mag);
                unsigned now=SDL_GetTicks(),gap=now-dragTime;
                if(dragTime&&gap<70){
                    float dt=fmaxf(1.f,gap),weight=1-expf(-dt/28.f);
                    releaseX+=weight*(limit(29.f*(shiftX-x0)/dt,-46,46)-releaseX);
                    releaseY+=weight*(limit(29.f*(shiftY-y0)/dt,-82,82)-releaseY);
                }else releaseX=releaseY=0;
                dragTime=now;
#ifdef AU_TEST
                fprintf(stderr,"[pan] %.3f %.3f\n",shiftX,shiftY);
#endif
            }
            battle_mouse(e,e->motion.x*pw/ww,e->motion.y*ph/wh,dst);
            return 1;
        }
        left-=(camW+168)*e->motion.xrel/(mag*dst.w)*(pw/(float)ww);
        topEdge-=(camH+32)*e->motion.yrel/(mag*dst.h)*(ph/(float)wh);
        boundCamera();return 1;
    }else return 0;
    modeUntil=SDL_GetTicks()+1550;return 1;
}
static float orbitDt;
static void advanceLens(int w,int h,unsigned now){
    unsigned gap=now-frameStamp;
    float dt=limit(gap*.001f,0,.15);
    if(gap>240){stopCoast();yawSpeed=tiltSpeed=zoomSpeed=0;glideReady=0;}
    orbitDt=dt;frameStamp=now;camW=w-168;camH=h-32;
    if(!mesh_ready){centerCamera();return;}
    if(fabsf(goal-mag)>.0001f){
        // Exact critically damped response. Cancel momentum on wheel reversal.
        float old=mag,diff=mag-goal;
        if(zoomSpeed*diff>0)zoomSpeed=0;
        float decay=motion?expf(-24*dt):0,b=zoomSpeed+24*diff;
        mag=goal+(diff+b*dt)*decay;
        zoomSpeed=(zoomSpeed-24*b*dt)*decay;
        if(fabsf(goal-mag)<.0025f||(mag-goal)*diff<=0){mag=goal;zoomSpeed=0;}
        if(flight){
            if(!follow){
                float y=pivotY-centerY,dx=old+y*co*invDistance/si,dy=mag+y*co*invDistance/si;
                // At very low angles the far edge approaches the horizon.
                // Avoid a singular cursor pivot on a zoom through that edge.
                if(dx>.16f&&dy>.16f){
                    // Difference between two rays on the same raised plane.
                    float scale=(1-(pivotZ-focus.z)*invDistance/si)*(1/dx-1/dy);
                    shiftView((pivotX-centerX)*scale,y*scale);
                }
            }
        }else{left=zoomX-pivotX/mag;topEdge=zoomY-pivotY/mag;boundCamera();}
    }
    float dusk=lighting==1?.52f:lighting==2?1:0;
    night+=(dusk-night)*(motion?1-expf(-3.1*dt):1);
    wetness+=((weather==1?1.f:0.f)-wetness)*(motion?1-expf(-2.2*dt):1);
}
typedef struct { float x,y,angle,width,radius,elevation; unsigned birth; int scorch; } Mark;
// Wrecks persist until construction reuses the site, the map changes
// or a full pool recycles its oldest entry. They never affect pathing.
enum { RUIN_LIMIT=192, SCAR_COUNT=512 };
static Mark marks[4096],scars[SCAR_COUNT];
typedef struct { Actor actor; unsigned born,reported; } Ruin;
static Ruin ruins[RUIN_LIMIT];
static unsigned ruinHead,scarHead,poseFrame;
// Only visible, confirmed impacts scar the environment. A visual change
// must never remove a tree that the simulation still treats as an obstacle.
static float scorchAt(float x,float y,unsigned now){
    float amount=0;
    for(unsigned j=0;j<SCAR_COUNT;j++){
        const Mark *m=scars+((scarHead-1-j)%SCAR_COUNT);
        unsigned age=now-m->birth;
        if(!m->birth)break;
        if(!m->scorch)continue;
        float dx=m->x-x,dy=(m->y-y)*2,r=m->radius*2.45f;
        float falloff=1-(dx*dx+dy*dy)/(r*r);
        if(falloff>0)amount=fmaxf(amount,falloff*(1.f-.41f*limit(age/180000.f,0,1)));
    }
    return amount;
}
static void leaveRuin(const Track *t,unsigned now){
    if(!motion||!flight||(t->role!=2&&t->role!=0&&t->role!=4))return;
    int building=t->role==2;
    float radius=building?limit(t->scale*28,20,56):12;
    if(t->role!=4)scars[scarHead++%SCAR_COUNT]=(Mark){t->x,t->y,(t->id&31)*.2f,0,radius,t->elevation,now,1};
    if(t->mesh>0){
        Actor shell={.role=t->role,.a=t->a,.id=t->id,.model=t->model,.mesh=t->mesh,.color=t->color,
           .sx=t->x,.sy=t->y,.scale=t->scale,.vertical=t->vertical,.health=.04f,
           .build=1,.elevation=t->elevation};
        ruins[ruinHead++%RUIN_LIMIT]=(Ruin){shell,now,0};
    }
}
// A rebuilt foundation may reuse the just-destroyed actor's ID. Erase
// its scars as well as its 3D shell. Preserve ring timestamps for traversal.
static void clearFoundation(const Actor *a,float x,float y){
    if((!ruinHead&&!scarHead)||a->role!=2||!motion||!flight)return;
    float r=limit(26.f*a->scale,19,51);
    for(int i=0;i<RUIN_LIMIT;i++){
        Ruin *shell=ruins+i;
        if(!shell->born)continue;
        float dx=shell->actor.sx-x,dy=2*(shell->actor.sy-y);
        if(dx*dx+dy*dy<r*r&&fabsf(a->elevation-shell->actor.elevation)<RISE)shell->born=0;
    }
    for(unsigned j=0;j<SCAR_COUNT;j++){
        Mark *m=scars+((scarHead-1-j)%SCAR_COUNT);
        if(!m->birth)break;
        float dx=m->x-x,dy=2*(m->y-y);
        if(dx*dx+dy*dy<r*r&&fabsf(a->elevation-m->elevation)<RISE)m->scorch=0;
    }
}
static unsigned markHead;
static void markAt(float x,float y,float angle,float width,float r,unsigned now,int scorch,float elevation){
    marks[markHead++&4095]=(Mark){x,y,angle,width,r,elevation,now,scorch};
}
int lostSelection(const Actor *last,int count){
    int before=0,current=0;
    for(int j=0;j<count;j++)before+=last[j].localSelection;
    for(int j=0;j<live_count;j++)current+=live[j].localSelection;
    return before>current;
}
// Short-lived sources come only from observed, visible effects. Keep a
// small fixed budget even when many native effects overlap in one tick.
typedef struct { WorldPoint p; float radius,power; unsigned born,span,id; } LocalLight;
static LocalLight localLights[12];
static void emitLight(WorldPoint p,float radius,float power,unsigned life,unsigned id){
    if(!flight||!motion||!quality||atXY(p.x,p.y).visibility!=255)return;
    int index=0;float weakest=1e9f;
    for(int i=0;i<12;i++){
        LocalLight *l=localLights+i;
        unsigned age=frameStamp-l->born;
        if(l->id==id&&age<l->span){index=i;break;}
        float score=age>=l->span?0:l->power*l->radius*(1.f-age/(float)l->span);
        if(score<weakest){weakest=score;index=i;}
    }
    localLights[index]=(LocalLight){p,radius,power,frameStamp,life,id};
}
static void resetTrails(void);
static unsigned sceneEpoch;
static void sceneReset(void){
    sceneEpoch++;readLens=1;memset(teams,0,sizeof teams);showRange=0;
    resetTrails();
    memset(localLights,0,sizeof localLights);
    centerCamera();camHeld=-1;modeUntil=0;resetCombat();resetSky();resetGroundColors();
    if(visibleLand.ready){
        SDL_AtomicLock(&patchLock);
        memset(&published,0,sizeof published);revision++;received=revision;
        SDL_AtomicUnlock(&patchLock);
        memset(&visibleLand,0,sizeof visibleLand);
    }
    memset(ruins,0,sizeof ruins);memset(scars,0,sizeof scars);ruinHead=scarHead=0;
    memset(history,0,sizeof history);memset(marks,0,sizeof marks);markHead=0;
}
// A stalled vehicle can occupy the sill well past the queue's completion
// tick. Project the displayed bodies onto the hall's two local axes.
// The timer merely anticipates the exit. Never shut through a visible hull.
static int occupiedSill(const Actor *hall){
    float sill=hall->scale*(hall->mesh==301?25.64f:hall->mesh==324?20.93f:19.77f);
    for(int j=0;j<live_count;j++){
        const Actor *v=live+j;
        if(v->role||v->air>0||v->chute||v->owner!=hall->owner||v->health<=0)continue;
        if(fabsf(v->elevation-hall->elevation)>9)continue;
        float dx=v->x-hall->x,dy=2.f*(v->y-hall->y)+1.73205f*(v->elevation-hall->elevation);
        float along=.707107f*(dx+dy),across=.707107f*(dy-dx);
        if(fabsf(across)>10.5f*hall->scale+11*v->scale)continue;
        if(along<-.15f*sill||along>sill+23*v->scale)continue;
        return 1;
    }
    return 0;
}
static void advanceScene(int w,int h){
    unsigned now=SDL_GetTicks();
    advanceLens(w,h,now);
    int line[4];
    SDL_AtomicLock(&queueLock);memcpy(line,queueState.running,sizeof line);SDL_AtomicUnlock(&queueLock);
    poseFrame++;
    for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        unsigned key=((unsigned)a->id*2654435761u)>>(32-11);
        Track *t=history+key;
        for(int j=0;j<16;j++){
            t=history+((key+j)&(HISTORY-1));
            if(t->id==(unsigned)a->id||!t->valid||now-t->seen>800)break;
        }
        float x=a->x+sceneX,y=a->y+sceneY;
        if(flight&&a->air>0){
            // Use the same unrounded map position for the caster and the
            // model, including hovering infantry. Keep native x/y for picking.
            x=.5f*camW+(a->anchorU-a->anchorV)*(30.f/256.f);
            y=.5f*camH+(a->anchorU+a->anchorV)*(15.f/256.f)-a->anchorZ*(15.f/104.f);
        }
        int fresh=!t->valid||t->id!=(unsigned)a->id||t->model!=a->model||now-t->seen>350||a->sample<t->sample;
        if(fresh){
            *t=(Track){.id=a->id,.model=a->model,.valid=1,.sample=a->sample,.at=now,.x=x,.prevX=x,.prevElevation=a->elevation,
             .y=y,.prevY=y,.a=a->a,.prevA=a->a,.b=a->b,.prevB=a->b,.health=a->health,.period=30};
        }else if(t->sample!=a->sample || t->x!=x||t->y!=y){
            float dt=limit(now-t->at,12,85),dx=x-t->x,dy=y-t->y,step=hypotf(dx,dy*2);
            if(step>34||a->role==2||a->role==4){step=0;t->x=x;t->y=y;}
            t->grade=step>.35f?auClampSigned((a->elevation-t->elevation)*3.f/step):0;
            t->prevElevation=step>0?t->elevation:a->elevation;
            t->period=.3f*t->period+dt*.7f;
            t->prevX=t->x;t->prevY=t->y;t->prevA=t->a;t->prevB=t->b;
            t->distance+=t->step;t->step=step;
            float response=1-expf(-dt*(step>.05f?.018f:.024f));
            t->velocity+=response*(limit(step*8/dt,0,1)-t->velocity);
            t->tilt=.55*t->tilt+.45*circleDelta(a->a-t->a);
            t->x=x;t->y=y;t->a=a->a;t->b=a->b;t->at=now;t->sample=a->sample;
            if(t->health>a->health+.001){
                t->hit=now;t->healthTrail=fmaxf(t->healthTrail,t->health);
                if(t->health-a->health>.08)markAt(x,y+3,0,0,6+11*(1-a->health),now,1,a->elevation);
            }
            t->health=a->health;
            if(a->role==0 && a->model<20 && a->air<=0 && !a->chute && step>.45&&now-t->marked>15&&motion){
                t->marked=now;
                float u=dx/step,v=dy*2/step,gap=a->model<4?10.f:11.f;
                for(int j=-1;j<=1;j+=2)markAt(x-u*13-v*gap*j,y-6.5f*v+.5f*u*gap*j,
                  atan2f(v,u),a->model<4?4.6f:3.f,step+1.8f,now,0,a->elevation);
            }
        }
        if(fresh||a->anim!=t->anim){t->animSince=now;t->anim=a->anim;}
        if(fresh||t->mission!=a->mission){
            t->mission=a->mission;t->missionStart=a->sample;
        }
        a->animTime=(now-t->animSince)*.001f;
        if(a->role==1&&(a->health<=0||(a->anim>=11&&a->anim<=15))){
            a->fallen=motion?limit(.16f+a->animTime*6.7f,0,1):1.f;
#ifdef AU_TEST
            if(getenv("AURORA_FX_TRACE"))fprintf(stderr,"[fall] %u %s %d %.2f\n",a->sample,a->name,a->anim,a->fallen);
#endif
        }
        if(a->capacity){
            // Ease only the rise. The bed must be empty on the first tick
            // back from unloading, even if the truck teleported to the dock.
            if(!fresh&&motion&&a->load+.005f<t->bedFill)t->unloadUntil=now+1220;
            if(fresh||!motion||a->load<=t->bedFill)t->bedFill=a->load;
            else t->bedFill+=(a->load-t->bedFill)*(1-expf(-18*orbitDt));
            a->bedFill=t->bedFill;
            a->unloading=t->unloadUntil?limit((int)(t->unloadUntil-now)/1220.f,0,1):0;
        }
        t->role=a->role;t->elevation=a->elevation;
        if(!motion||!t->hit||now-t->hit>680)t->healthTrail=a->health;
        else if(now-t->hit>115)t->healthTrail+=(a->health-t->healthTrail)*(1-expf(-7.5f*orbitDt));
        a->healthTrail=t->healthTrail;
        a->poseIndex=i+1;
        a->historySlot=(int)(t-history)+1;
        a->resetPose=fresh;
        a->gate=a->workRate=0;
        a->powerLoss=a->role==2&&a->ownStructure&&generated<drain;
        if(a->role==2&&(fresh||a->mission==18))clearFoundation(a,x,y);
        if(a->role==4&&scarHead&&motion)a->workRate=scorchAt(x,y,now);
        if(a->role==2||a->role==0||a->role==4){
            t->mesh=a->role==4?a->model:a->mesh;t->color=a->color;t->scale=a->scale;t->vertical=a->vertical;
        }
        if(a->role==2){
            // Integrate a rate. Changing power or taking damage never jumps a fan.
            if(motion)t->ride.rotor=fmodf(t->ride.rotor+2.95f*orbitDt*
                (1-.64f*a->powerLoss)*(.32f+.68f*limit((a->health-.1f)/.59f,0,1)),6.2831853f);
            a->rotorPhase=motion?t->ride.rotor:0;
            if(a->ownStructure&&motion){
                int factory=a->mesh==301||a->mesh==324||a->mesh==342;
                int yard=a->model>=50&&a->model<=52;
                int progress=factory?line[3]:a->model==58?line[2]:yard?(line[0]?line[0]:line[1]):0;
                if(factory){
                    if(progress>=44||(t->previousProgress>=40&&progress<t->previousProgress))
                        t->gateUntil=now+2450;
                    if((!t->gateUntil||(int)(t->gateUntil-now)<440)&&occupiedSill(a)){
                        // When first seen mid-exit the vehicle is already in the doorway.
                        if(t->gate<.8f)t->gate=.8f;
                        t->gateUntil=now+460;
                    }
                }
                t->previousProgress=progress;
                int opening=t->gateUntil&&(int)(t->gateUntil-now)>0;
                t->gate=limit(t->gate+(opening?2.85f:-1.52f)*orbitDt,0,1);
                t->workRate+=((progress||opening)-t->workRate)*(1-expf(-7*orbitDt));
                a->gate=t->gate;a->workRate=t->workRate;
            }
        }
        t->seen=now;
        float u=motion?limit((now-t->at)/t->period,0,1):1;
        a->sx=t->prevX+(x-t->prevX)*u-sceneX;a->sy=t->prevY+(y-t->prevY)*u-sceneY;
        a->a=t->prevA+circleDelta(t->a-t->prevA)*u;
        float angle=circleDelta(t->b-t->prevB);
        float turn=u;
        if(a->role==0&&a->model<=3&&motion){
            // Soften large discrete heading changes without adding a
            // second frame of latency to small continuous tracking moves.
            float ease=limit((fabsf(angle)-.12f)*2.4f,0,1);
            turn+=ease*(u*u*(3-2*u)-u);
        }
        a->b=t->prevB+angle*turn;
        a->travel=motion?t->distance+u*t->step:0;
        a->velocity=motion?t->velocity:0;
        a->phase=t->velocity*sinf(a->travel*.285f);
        // The native vertical coordinate already includes altitude. Use
        // the same interpolation fraction for both terms in actorPos().
        if(a->chute||(flight&&a->air>0))a->elevation=t->prevElevation+(a->elevation-t->prevElevation)*u;
        if(a->role==1&&(a->air>0||a->chute)){a->travel=a->velocity=a->phase=0;}
        a->lean=motion?t->tilt*limit(2.f-(now-t->at)/fmaxf(t->period,16.f),0,1):0;
        if((a->role==0||a->role==3)&&a->model<30){
            if(fresh||!motion)t->ride=(AURide){.height=a->air,.rpm=a->air>0};
            if(motion){
                auRide(&t->ride,a->model,orbitDt,a->velocity,a->lean,t->grade,a->air,
                    a->travel,frameStamp*.001f,((unsigned)a->id%149)*.04217f);
                a->pitch=t->ride.pitch;a->bank=t->ride.bank;a->bounce=t->ride.spring;
                if(t->fired&&now-t->fired<410&&a->model<=3){
                    float age=(now-t->fired)*.001f;
                    a->recoil=auKick(age);
                    float force=.056f*expf(-age*11)*sinf(age*30);
                    a->pitch+=force*cosf(a->b-a->a);
                    a->bank+=force*sinf(a->b-a->a);
                }
                a->rotorPhase=t->ride.rotor;a->rotorPower=t->ride.rpm;
            }else a->pitch=a->bank=a->bounce=a->rotorPhase=0;
        }
        a->pulse=t->hit?limit(1-(now-t->hit)/235.f,0,1):0;
        a->build=1;
        // For one or two ticks after placement a new building has no
        // mission yet. Do not show a fully assembled hall for those ticks.
        if(motion&&a->ownStructure&&a->mission<0&&a->sample-t->missionStart<4)
            a->build=.012f;
        if(a->role==2&&motion&&(a->mission==18||a->mission==19)){
            // Advance in simulation frames, with sub-frame interpolation.
            // The changing screen-space footprint cannot drive the rig.
            float elapsed=(float)(a->sample-t->missionStart)+u;
            int yard=a->model>=50&&a->model<=52;
            float amount=limit(elapsed/(yard?(a->mission==19?22.f:29.f):24.f),0,1);
            if(a->mission==19)amount=1-amount;
            a->build=limit(amount,.012f,1);
#ifdef AU_TEST
            if(getenv("AURORA_FX_TRACE"))
                fprintf(stderr,"[assembly] %u %s mission %d amount %.3f\n",a->sample,a->name,a->mission,a->build);
#endif
        }
    }
    // Read only visible local trucks. A deposit can arrive before or after
    // the refinery in the actor list. Resolve it after all bed levels update.
    if(motion)for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        if(!a->ownStructure||(a->mesh!=302&&a->mesh!=325))continue;
        float strength=0;
        for(int j=0;j<live_count;j++){
            const Actor *v=live+j;
            if(!v->capacity||v->owner!=a->owner||v->unloading<=0)continue;
            float dx=v->sx-a->sx,dy=2*(v->sy-a->sy);
            if(dx*dx+dy*dy<4900*a->scale*a->scale)strength=fmaxf(strength,v->unloading);
        }
        a->unloading=strength;
    }
    advanceOrbit(orbitDt);
}
