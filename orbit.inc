// The simulation publishes a bounded patch of known cells. The GL side only
// reads its own snapshot. No map or object pointers cross the thread boundary.
#define AU_ORBIT 1
#define SIDE 144
#define RISE 17.32050808f
typedef struct { unsigned char level,slope,material,visibility,span,ore,fill,exists; unsigned short tile; unsigned char sub,wall; } LandCell;
typedef struct {
    int x,y,ready;
    LandCell data[SIDE*SIDE];
    // The presentation snapshot owns these values, separate from mesh geometry.
    unsigned char radiation[SIDE*SIDE];
} LandPatch;
// CellClass exposes a double at +0xf0. Use the same upper bound as the
// host's cell getter (0x487cb0), including mods that change RadLevelMax.
static unsigned char radiationByte(double level,int maximum){
    if(!(level>.0001)||maximum<=0)return 0;
    if(level>=maximum)return 255;
    return 1+(unsigned char)(254.*level/maximum);
}
static LandPatch published,visibleLand;
static int radiating;
// The terrain mesh is built on a worker thread from its own copy of the patch.
static _Thread_local LandPatch *landSource=&visibleLand;
static LandPatch *const landLive=&visibleLand;
static SDL_SpinLock patchLock;
static unsigned revision,received;
#ifdef AU_TEST
static void testRadiationPatch(LandPatch *p);
#endif
static void surveyGround(void){
    if(!SDL_AtomicGet(&requested))return;
    unsigned cells=MEM32(MAP_INSTANCE+MAP_CELLS);
    if(!cells)return;
    // Overlay numbers vary with the active rules and theater. Match
    // the resource IDs in the host registry on this simulation snapshot.
    unsigned char minerals[1024]={0},barrier[1024]={0};
    unsigned types=MEM32(OVERLAY_TYPE_ARRAY+DVC_ITEMS);
    unsigned n=MEM32(OVERLAY_TYPE_ARRAY+DVC_COUNT);
    if(types&&n<65536)for(unsigned j=0;j<n&&j<sizeof minerals;j++){
        unsigned type=MEM32(types+4*j);
        if(!type)continue;
        const char *name=(const char*)hle_ptr(type+TYPE_ID);
        minerals[j]=!memcmp(name,"GEM",3)?2:!memcmp(name,"TIB",3);
        // Walls, fences and crates are overlays on the cell, not objects.
        barrier[j]=strstr(name,"CRATE")?(name[0]=='W'?7:6):
            !strcmp(name,"GAFWLL")?3:!strcmp(name,"NAWALL")||!strcmp(name,"CAKRMW")?2:
            strstr(name,"WALL")||strstr(name,"WLL")?1:strstr(name,"SAND")?4:
            strstr(name,"FNC")||strstr(name,"CYCL")||strstr(name,"FENCE")?5:0;
#ifdef AU_TEST
        static int listed;
        if(getenv("AURORA_OVERLAY_TRACE")&&listed<400){listed++;fprintf(stderr,"[overlay] %u %.24s barrier %d\n",j,name,barrier[j]);}
#endif
    }
#ifdef AU_TEST
    if(getenv("AURORA_TEST_WALL")){
        // Test only: lay wall sections and a crate near the view centre.
        static unsigned first;unsigned now=MEM32(RA2_GAME_FRAME_VA);
        static int stage;
        if(!first)first=now;
        int cu=0,cv=0;
        {
            unsigned list=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT),me=MEM32(CURRENT_PLAYER);
            for(unsigned j=0;list&&j<n&&j<4096;j++){
                unsigned o=MEM32(list+4*j);
                if(o&&MEM32(o+TECHNO_OWNER)==me&&MEM8(o+OBJ_IS_ON_MAP)){cu=(MEM32(o+OBJ_LOCATION)>>8)+2;cv=(MEM32(o+OBJ_LOCATION+4)>>8)+1;break;}
            }
        }
        if(!cu)return;
        static int bu,bv;
        if(!stage&&now-first>50){bu=cu;bv=cv;}
        if((stage==0&&now-first>50)||(stage==1&&now-first>75)){
            int kind=0,crate=0;
            for(unsigned j=0;j<sizeof barrier;j++){if(barrier[j]==(stage?2:1)&&!kind)kind=j+1;if(barrier[j]==6&&!crate)crate=j+1;}
            for(int i=0;i<4;i++){
                int u=bu+(stage?0:i),v=bv+(stage?i+1:0);
                unsigned p=MEM32(cells+4*(u+v*512));
                if(p&&kind){MEM32(p+CELL_OVERLAY)=kind-1;MEM8(p+CELL_OVERLAY_DATA)=0;}
            }
            unsigned p=MEM32(cells+4*(bu+3+(bv+3)*512));
            if(p&&crate&&stage){MEM32(p+CELL_OVERLAY)=crate-1;}
            fprintf(stderr,"[test] wall stage %d at %d %d frame %u\n",stage,bu,bv,now);
            stage++;
        }
    }
#endif
    static LandPatch patch;
    unsigned rules=MEM32(0x8871E0);
    int radMax=rules?(int)MEM32(rules+0x180C):0;
    int tx=(mapY*2+mapX)/60,ty=(mapY*2-mapX)/60;
    patch.x=(tx&~7)-SIDE/2+7;patch.y=(ty&~7)-SIDE/2+7;
    patch.ready=1;memset(patch.data,0,sizeof patch.data);
    memset(patch.radiation,0,sizeof patch.radiation);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        int u=x+patch.x,v=y+patch.y;
        if((unsigned)u>=512||(unsigned)v>=512)continue;
        unsigned p=MEM32(cells+4*(u+v*512));if(!p)continue;
        // Shroud sprites are anchored a full tile lower than the cell
        // surface. The two half-rows correspond to one step along both axes.
        unsigned ref=(u&&v)?MEM32(cells+4*(u-1+(v-1)*512)):0;
        if(!ref)continue;
        unsigned shroud=MEM8(ref+0x120);
        // Hidden cells are still surveyed so their ground is already built,
        // unlit, before the shroud opens over them.
        LandCell *d=patch.data+y*SIDE+x;
        d->exists=1;
        d->visibility=shroud==254?0:shroud==255?255:70;
        if(shroud==255){
            double level;
            memcpy(&level,hle_ptr(p+0xF0),sizeof level);
            patch.radiation[y*SIDE+x]=radiationByte(level,radMax);
        }
        d->level=MEM8(p+0x11b);d->slope=MEM8(p+0x11c);
        // The subtile immediately precedes the height byte. A straight
        // avenue, for example, has edge / centre / edge subtiles 0, 1, 2.
        d->tile=MEM32(p+0x38)&0xffff;d->sub=MEM8(p+0x11a);
        d->material=MEM32(p+0xec);
#ifdef AU_TEST
        if(getenv("AURORA_TILE_TRACE")){
            static int lines,once;
            if(!once++){
                unsigned n=MEM32(0xA8ED28+DVC_COUNT),items=MEM32(0xA8ED28+DVC_ITEMS);
                fprintf(stderr,"[tiles] count %u items %x\n",n,items);
                for(unsigned t=0;items&&t<n&&t<700;t+=t<8?1:97){
                    unsigned o=MEM32(items+4*t);if(!o)continue;
                    fprintf(stderr,"[tiletype] %u",t);
                    for(unsigned k=0x290;k<0x310;k++){unsigned char ch=MEM8(o+k);fputc(ch>32&&ch<127?ch:'.',stderr);}
                    fputc('\n',stderr);
                }
            }
            if(shroud==255&&lines<400&&MEM32(p+0x38)!=0){
                lines++;
                fprintf(stderr,"[cell] %d %d tile %d :",u,v,(int)MEM32(p+0x38));
                for(unsigned k=0x104;k<0x124;k++)fprintf(stderr," %02x",MEM8(p+k));
                fputc('\n',stderr);
            }
        }
#endif
        d->span=!!(MEM32(p+0x140)&0x100);
        unsigned overlay=MEM32(p+CELL_OVERLAY);
        d->ore=overlay<sizeof minerals?minerals[overlay]:0;
        d->wall=overlay<sizeof barrier?barrier[overlay]:0;
        if(d->ore){
            d->fill=MEM8(p+CELL_OVERLAY_DATA)&15;
#ifdef AU_TEST
            static unsigned seen[1024];
            if(!seen[overlay]++){
                unsigned type=MEM32(types+4*overlay);
                fprintf(stderr,"[mineral] %.24s class %u level %u\n",
                    (const char*)hle_ptr(type+TYPE_ID),d->ore,d->fill);
            }
#endif
        }
    }
#ifdef AU_TEST
    testRadiationPatch(&patch);
#endif
    SDL_AtomicLock(&patchLock);
    if(memcmp(&patch,&published,sizeof patch)){published=patch;revision++;}
    SDL_AtomicUnlock(&patchLock);
}
static LandCell cellAt(int x,int y){
    x-=landSource->x;y-=landSource->y;
    if((unsigned)x>=SIDE||(unsigned)y>=SIDE)return (LandCell){0};
    return landSource->data[y*SIDE+x];
}
static LandCell atXY(float x,float y){
    return cellAt(floorf((y+x)/60),floorf((y-x)/60));
}
static float cellZ(LandCell d){return (d.level+4*d.span)*RISE;}
typedef struct {float x,y,z;} WorldPoint;
static int flight,cinematic,orbitStarted,perspective;
ViewExtent orbitExtent;
SDL_SpinLock extentLock;
static float invDistance;
static unsigned follow;
static float yawTarget,tiltTarget=30,yaw,tilt=30,ca=1,sa,si=.5f,co=.8660254f;
static float shiftX,shiftY,centerX,centerY;
static WorldPoint focus;
// Sub-frame camera offset only. Native scroll speed and limits stay intact.
static float glideX,glideY;
static int priorX,priorY,glideReady;
static float yawSpeed,tiltSpeed;
static unsigned requestedAt,compensateAt;
static int extended;
static float heldHeight;
static float coastX,coastY,releaseX,releaseY;
static unsigned dragTime;
#include "camera-prefs.inc"
static void stopCoast(void){
    coastX=coastY=releaseX=releaseY=0;dragTime=0;
}
// Exact critically damped step. Changing the target preserves velocity,
// including through repeated key presses and rapid changes of direction.
static float orbitStep(float angle,float target,float *rate,float dt){
    if(!motion||dt>.24f){*rate=0;return target;}
    float d=angle-target,decay=expf(-25.f*dt),j=(*rate+25.f*d)*dt;
    *rate=(*rate-25.f*j)*decay;
    if(fabsf(d)<.001f&&fabsf(*rate)<.01f){*rate=0;return target;}
    return target+(d+j)*decay;
}
static void resetOrbit(void){
    SDL_AtomicLock(&extentLock);orbitExtent=(ViewExtent){0};SDL_AtomicUnlock(&extentLock);
    digit=recall=-1;lensStatus=0;stopCoast();extended=0;requestedAt=compensateAt=0;
    SDL_AtomicLock(&viewLock);
    viewRequest.tac=0;viewObserved=viewMoved;
    SDL_AtomicUnlock(&viewLock);
    yawSpeed=tiltSpeed=0;
    yawTarget=yaw=shiftX=shiftY=0;tiltTarget=tilt=30;
    glideX=glideY=0;glideReady=0;
    follow=cinematic=perspective=0;invDistance=0;
}
static void setFlight(int on){
    flight=0;SDL_AtomicSet(&requested,on);
    SDL_AtomicLock(&patchLock);
    published.ready=visibleLand.ready=0;
    SDL_AtomicUnlock(&patchLock);
    resetOrbit();
}

static WorldPoint actorPos(const Actor *a){
    float x=a->sx-camW*.5f+sceneX,y=(a->sy-camH*.5f+sceneY)*2;
    return (WorldPoint){x,y+1.7320508f*a->elevation,a->elevation};
}
static WorldPoint project3(WorldPoint p){
    float x=p.x-focus.x,y=p.y-focus.y,z=p.z-focus.z;
    float along=sa*x+ca*y;
    float depth=co*along+si*z,f=mag/fmaxf(.01f,1-depth*invDistance);
    return (WorldPoint){centerX+f*(ca*x-sa*y),centerY+f*(si*along-co*z),depth};
}
// Intersect the orthographic pick ray with the highest occupied level.
// The bridge deck is a second plane above its water cell.
static WorldPoint pickGround(float sx,float sy,float ox,float oy,float oz,float c,float s,float i,float k,float inv){
    float den=fmaxf(.04f,i+sy*k*inv);
    float ground=sy/den,right=sx*(1-k*ground*inv);
    WorldPoint best={ox+c*right+s*ground,oy-s*right+c*ground,oz};
    float error=1.e8f;
    for(int h=20;h>=0;h--){
        float z=h*RISE,along=(sy+(k-sy*i*inv)*(z-oz))/den;
        float lateral=sx*(1-(k*along+i*(z-oz))*inv);
        WorldPoint p={ox+c*lateral+s*along,oy-s*lateral+c*along,z};
        LandCell d=atXY(p.x,p.y);
        if(!d.visibility)continue;
        float diff=fabsf(cellZ(d)-z);
        if(diff<error){error=diff;best=p;}
        if(diff<.01f)break;
    }
    return best;
}
static WorldPoint nativePoint(float x,float y){
    return pickGround(x-camW*.5f,y-camH*.5f,sceneX,sceneY*2,0,1,0,.5f,.8660254f,0);
}
// Read one sample of the last completed view. The native framebuffer
// remains the sole input to the host's ordinary selection/order logic.
typedef struct {int kind,x,y,index;} Hit;
enum { NO_HIT, GROUND_HIT, MODEL_HIT };
static unsigned pickSerial;
static int pickReady;
static Hit readPick(float x,float y);
static int nativeAxes(void){
    return ca>0&&fabsf(sa)<.00001f&&fabsf(si-.5f)<.00001f&&!invDistance;
}
static int nativeLens(void){
    return nativeAxes()&&mag==1&&!shiftX&&!shiftY&&!glideX&&!glideY&&!cinematic;
}
// At exactly the default lens the host knows the distinct hotspots on a
// building and the ground between them. A taller roof must not turn a move
// order into a selection. Keep enlarged mobile units easy to select.
static int useNativePixel(Hit h){
    if(!nativeLens())return 0;
    if(mouseUI.n||h.kind!=MODEL_HIT)return 1;
    int role=live[h.index].role;
    return role==2||role>3;
}
static int toNative(float x,float y,int *outX,int *outY){
    // At the native angle, the projected point has a unique inverse
    // independent of depth. Preserve every native hotspot, including the
    // space between clickable regions of the same building. A visible
    // roof can be outside the original selection contour.
    int aligned=nativeAxes();
    Hit hit=readPick(x,y);
    int nx,ny;
    // Use a known model pixel at other lenses, including enlarged units.
    int onModel=!useNativePixel(hit)&&hit.kind==MODEL_HIT&&!mouseUI.n&&live[hit.index].role<=3;
    if(aligned&&!onModel){
        nx=floorf((x-centerX)/mag+camW*.5f+shiftX+glideX);
        ny=floorf((y-centerY)/mag+camH*.5f+(shiftY+glideY)*.5f);
    }else if(hit.kind==MODEL_HIT&&!mouseUI.n){
        const Actor *a=live+hit.index;
        // A rotated view can expose a model beyond the host map rectangle.
        // Never turn a click there into an unrelated ground order.
        if(!a->hasPick){
            *outX=limit(a->x,14,camW-15);*outY=limit(a->y,14,camH-15);
            return 0;
        }
        nx=a->pickX;ny=a->pickY;
    }else if(hit.kind==GROUND_HIT){
        nx=hit.x;ny=hit.y;
    }else{
        // Unknown land has no mesh. Preserve the game's native handling
        // of movement into shroud without querying undiscovered terrain.
        WorldPoint p=pickGround((x-centerX)/mag,(y-centerY)/mag,focus.x,focus.y,focus.z,ca,sa,si,co,invDistance);
        nx=floorf(p.x+camW*.5f-sceneX);
        ny=floorf(p.y*.5f-.8660254f*p.z+camH*.5f-sceneY);
    }
    int valid=(unsigned)nx<(unsigned)camW&&(unsigned)ny<(unsigned)camH;
    int margin=valid?0:14;
    *outX=limit(nx,margin,camW-1-margin);*outY=limit(ny,margin,camH-1-margin);
    return valid;
}
static int mapPointer(int *x,int *y,int reverse){
    if(reverse){
        WorldPoint p=project3(nativePoint(*x,*y));
        *x=lroundf(p.x);*y=lroundf(p.y);return 1;
    }
    return toNative(*x+.5f,*y+.5f,x,y);
}
// Recenter on an explored point before a click. Input still goes through
// the native selection code and requires a valid anchor on the new frame.
static void requestOrigin(WorldPoint target){
    unsigned now=SDL_GetTicks();
    if((requestedAt&&now-requestedAt<360)||!flight||cinematic||pan||
       !livePlayer||!liveTactical||referenceView||!enabled)return;
    LandCell cell=atXY(target.x,target.y);
    if(!cell.exists||cell.visibility!=255)return;
    int u=lroundf((target.y+target.x)*(256.f/60.f));
    int v=lroundf((target.y-target.x)*(256.f/60.f));
    if((unsigned)u>=512*256||(unsigned)v>=512*256)return;
    SDL_AtomicLock(&viewLock);
    viewRequest=(ViewRequest){livePlayer,liveTactical,now,sceneX,sceneY,u,v,
        (cell.level+4*cell.span)*104};
    SDL_AtomicUnlock(&viewLock);
    requestedAt=now;
}
static void extendHover(Hit h){
    if(h.kind==MODEL_HIT){
        const Actor *a=live+h.index;
        if(!a->hasPick&&a->role<4)requestOrigin(actorPos(a));
    }else if(h.kind==GROUND_HIT&&((unsigned)h.x>=(unsigned)camW||(unsigned)h.y>=(unsigned)camH)){
        requestOrigin(nativePoint(h.x,h.y));
    }
}
static unsigned beyondUntil;
#include "camera-input.inc"
static int rejectOrder(const SDL_Event *e,SDL_Window *win,SDL_Rect dst){
    if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP)return 0;
    if(e->button.button==2||e->button.button>8||!e->button.button)return 0;
    unsigned mask=SDL_BUTTON(e->button.button);
    if(e->type==SDL_MOUSEBUTTONUP){
        int rejected=!!(rejectedButtons&mask);rejectedButtons&=~mask;return rejected;
    }
    rejectedButtons&=~mask;
    if(!flight)return 0;
    if(cinematic){rejectedButtons|=mask;return 1;}
    int pw,ph,ww,wh;
    SDL_GetWindowSize(win,&ww,&wh);SDL_GetRendererOutputSize(renderer,&pw,&ph);
    if(!ww||!wh||!dst.w||!dst.h)return 0;
    float x=(e->button.x*pw/ww-dst.x+.5f)*(camW+168)/dst.w;
    float y=(e->button.y*ph/wh-dst.y+.5f)*(camH+32)/dst.h;
    if(x>=camW||y>=camH||x<0||y<0)return 0;
    // Match the integer conversion in the host, even when the output
    // scale is fractional. Other lenses sample at the pixel center.
    int nx=(e->button.x*pw/ww-dst.x)*(camW+168)/dst.w;
    int ny=(e->button.y*ph/wh-dst.y)*(camH+32)/dst.h;
    Hit h=readPick(x,y);
    int direct=useNativePixel(h);
    int ok=direct||toNative(x,y,&nx,&ny);
#ifdef AU_TEST
    fprintf(stderr,"[hit] type %d actor %x native %d,%d source %.2f,%.2f permitted %d\n",
            h.kind,h.kind==MODEL_HIT?live[h.index].id:0,nx,ny,x,y,ok);
#endif
    if(ok){beyondUntil=0;return 0;}
    extendHover(h);
    beginClick(e,h,x,y);
    rejectedButtons|=mask;beyondUntil=SDL_GetTicks()+1800;modeUntil=beyondUntil;
    return 1;
}
static void shiftView(float dx,float dy){
    shiftX+=ca*dx+sa*dy/si;shiftY+=-sa*dx+ca*dy/si;
}
static int orbitKey(int k){
    if(!flight)return 0;
    switch(k){
      case SDL_SCANCODE_LEFT:yawTarget-=15;break;
      case SDL_SCANCODE_RIGHT:yawTarget+=15;break;
      case SDL_SCANCODE_UP:tiltTarget=limit(tiltTarget+5,18,72);break;
      case SDL_SCANCODE_DOWN:tiltTarget=limit(tiltTarget-5,18,72);break;
      case SDL_SCANCODE_P:perspective=!perspective;break;
      case SDL_SCANCODE_H:cinematic=!cinematic;break;
      case SDL_SCANCODE_T:
        if(follow){follow=0;break;}
        for(int j=0;j<live_count;j++)if(live[j].localSelection&&live[j].role!=2){
            follow=live[j].id;break;
        }
        break;
      default:return 0;
    }
    return 1;
}
static int wants3D(void){
    if(!orbitStarted){
        orbitStarted=1;
        const char *option=getenv("AURORA_3D");
        setFlight(option&&atoi(option));
    }
    return SDL_AtomicGet(&requested);
}
// Project the outer corners back onto the map, including a raised
// caster plane. Keep a safety margin for camera motion between ticks.
// This controls source collection only. The GPU still clips each mesh.
static void publishExtent(void){
    ViewExtent e={.active=1};
    // Include the arc swept before the next host snapshot. Grow the
    // collection margin only in motion, including during a fast zoom-out.
    float angle=fminf(1.f,fabsf(yawTarget-yaw)*.0174533f);
    float margin=fminf(780.f,camW*(angle+fmaxf(0,1/goal-1/mag)));
    for(int j=0;j<8;j++){
        float sx=(j&1?centerX:-centerX)/mag,sy=(j&2?centerY:-centerY)/mag;
        float z=(j&4?280.f:-80.f);
        float along=(sy+(co-sy*si*invDistance)*z)/fmaxf(.04f,si+sy*co*invDistance);
        float across=sx*(1-(co*along+si*z)*invDistance);
        float x=focus.x+ca*across+sa*along-sceneX;
        float y=.5f*(focus.y-sa*across+ca*along)-.8660254f*(focus.z+z)-sceneY;
        int dx=ceilf(fabsf(x)+230+margin-camW*.5f-1500),dy=ceilf(fabsf(y)+180+.6f*margin-camH*.5f-950);
        if(x<0)e.left=SDL_max(e.left,dx);else e.right=SDL_max(e.right,dx);
        if(y<0)e.top=SDL_max(e.top,dy);else e.bottom=SDL_max(e.bottom,dy);
    }
    SDL_AtomicLock(&extentLock);orbitExtent=e;SDL_AtomicUnlock(&extentLock);
}
static void advanceOrbit(float dt){
    // The previous renderer stays available until the first terrain snapshot.
    if(!wants3D()||!mesh_ready){flight=0;return;}
    SDL_AtomicLock(&patchLock);
    if(revision!=received){visibleLand=published;received=revision;}
    SDL_AtomicUnlock(&patchLock);
    flight=visibleLand.ready;
    if(!flight)return;
    if(readLens){readLens=0;lensFile(0);}
    float a=motion?1-expf(-12*dt):1;
    yaw=orbitStep(yaw,yawTarget,&yawSpeed,dt);
    tilt=limit(orbitStep(tilt,tiltTarget,&tiltSpeed,dt),18,72);
    ca=cosf(yaw*.01745329252f);sa=sinf(yaw*.01745329252f);
    si=sinf(tilt*.01745329252f);co=cosf(tilt*.01745329252f);
    centerX=(camW+(cinematic?168:0))*.5f;centerY=(camH+(cinematic?32:0))*.5f;
    invDistance=perspective?1.f/fmaxf(camW*1.34f,camH*2.3f):0;
    // Prevent the far ray from crossing the horizon at wide zoom and
    // minimum pitch. The patch is finite even on a fully revealed map.
    if(perspective)invDistance=fminf(invDistance,
        fmaxf(0,(mag*si-centerY/2350.f)/(centerY*co)));
    WorldPoint base=nativePoint(camW*.5f,camH*.5f);
    SDL_AtomicLock(&viewLock);
    if(viewObserved!=viewMoved){viewObserved=viewMoved;compensateAt=SDL_GetTicks();}
    SDL_AtomicUnlock(&viewLock);
    // Keep the 3D focus on the same ground point when the host redraw
    // arrives. Correct for a height step as well as the native scroll.
    int rebased=0;
    if(compensateAt){
        if(SDL_GetTicks()-compensateAt>420)compensateAt=0;
        else if(sceneX!=priorX||sceneY!=priorY){
            shiftX=focus.x-base.x;
            shiftY=focus.y-(sceneY*2.f+1.7320508f*focus.z);
            heldHeight=focus.z;extended=rebased=1;compensateAt=0;
            glideReady=0;
        }
    }
    if(!rebased&&extended&&(abs(priorX-sceneX)>100||abs(priorY-sceneY)>72)){
        extended=0;shiftX=shiftY=0;
    }
    // The host center can cross a cliff while the visible focus remains
    // on a different level. Maintain both axes on the held plane.
    if(extended){base.z=heldHeight;base.y=sceneY*2.f+1.7320508f*heldHeight;}
    if(recall>=0){
        unsigned elapsed=SDL_GetTicks()-recallTime;
        if(elapsed>480||pan||cinematic||mouseUI.n)recall=-1;
        else if(elapsed>=35){
            WorldPoint c={0};int n=0;
            for(int j=0;j<live_count;j++){
                Actor *unit=live+j;
                if(!unit->localSelection||!member(unit->id)||unit->health<=0)continue;
                for(int k=0;k<teams[recall].n;k++)if(teams[recall].ids[k]==unit->id){
                    WorldPoint p=actorPos(unit);
                    c.x+=p.x;c.y+=p.y;c.z+=p.z;n++;break;
                }
            }
            if(n){
                follow=0;stopCoast();
                c.x/=n;c.y/=n;c.z/=n;
                // Offset along the viewing axis for terrain elevation.
                float rise=(c.z-base.z)*co/si,blend=motion?1-expf(-18*dt):1;
                shiftX+=(c.x-base.x-sa*rise-shiftX)*blend;
                shiftY+=(c.y-base.y-ca*rise-shiftY)*blend;
#ifdef AU_TEST
                fprintf(stderr,"[recall] %d %d %.1f %.1f\n",recall,n,shiftX,shiftY);
#endif
            }
        }
    }
    if(follow){
        Actor *found=NULL;
        for(int j=0;j<live_count;j++)if((unsigned)live[j].id==follow&&live[j].localSelection)found=live+j;
        if(found){
            WorldPoint p=actorPos(found);
#ifdef AU_TEST
            static int last;
            if((int)frameStamp-last>180){
                last=frameStamp;fprintf(stderr,"[tracking] %x %.1f %.1f %.1f\n",follow,p.x,p.y,p.z);
            }
#endif
            if(fabsf(p.x-base.x)>.4f*camW||fabsf(p.y-base.y)>.78f*camH)requestOrigin(p);
            shiftX+=(p.x-base.x-shiftX)*a;shiftY+=(p.y-base.y-shiftY)*a;
        }else follow=0;
    }
    if(!pan&&!follow&&motion&&dt<.10f){
        float decay=expf(-17*dt);
        shiftX+=coastX*(1-decay);shiftY+=coastY*(1-decay);
        coastX*=decay;coastY*=decay;
        if(fabsf(coastX)+fabsf(coastY)<.06f)stopCoast();
    }else if(!pan)stopCoast();
    float rx=(extended?1.75f:.48f)*camW,ry=(extended?2.95f:.96f)*camH;
    shiftX=limit(shiftX,-rx,rx);
    shiftY=limit(shiftY,-ry,ry);
    int dx=priorX-sceneX,dy=priorY-sceneY;
    // Smooth short host steps. Snap on jumps, tracking changes and long
    // stalls so that minimap travel never sweeps across intervening land.
    if(glideReady&&motion&&!follow&&!pan&&abs(dx)<=72&&abs(dy)<=48&&dt<.10f){
        float drag=expf(-34*dt);
        glideX=limit((glideX+dx)*drag,-40,40);
        glideY=limit((glideY+2*dy)*drag,-56,56);
        if(fabsf(glideX)<.06f)glideX=0;
        if(fabsf(glideY)<.06f)glideY=0;
    }else glideX=glideY=0;
    priorX=sceneX;priorY=sceneY;glideReady=!follow;
    focus=(WorldPoint){base.x+shiftX+glideX,base.y+shiftY+glideY,base.z};
    publishExtent();
}
#ifdef AU_TEST
// Send a normal SDL click at the rendered center of the closest visible
// starting vehicle. The host processes selection and movement as usual.
int testAnchorX,testAnchorY;
void orbitClick(int w,int h,int move){
    float best=1e8f;
    int a=0,b=0,id=0;
    for(int j=0;j<live_count;j++){
        Actor *unit=&live[j];
        if(move==11){if(!unit->capacity||!unit->hasPick)continue;}
        else if(move==13||move==14){
            if(!unit->ownStructure||unit->model!=(move==13?58:56))continue;
        }
        else if(move==6||move==9){if(unit->role!=1)continue;}
        else if(move>=3){if(unit->role!=2||unit->model<50||unit->model>52)continue;}
        else if(move==2){if(unit->role||unit->model<4||unit->model>6)continue;}
        else if(unit->role||unit->model>=4||(move&&!unit->localSelection))continue;
        WorldPoint point=actorPos(unit);point.z+=(move==9?10:(move==10||move>=12)?16:7)*unit->vertical;
        WorldPoint q=project3(point);
        float r=hypotf(q.x-centerX,q.y-centerY);
        if(q.x<10||q.y<10||q.x>camW-10||q.y>camH-10||r>=best)continue;
        best=r;id=unit->id;
        a=lroundf((q.x+(move==1?105:move==4?141:move==5?-145:move==7?82:move==8?-82:0))*w/(camW+168));
        b=lroundf((q.y+(move==1?58:move==4||move==5?21:move==7||move==8?14:0))*h/(camH+32));
    }
    fprintf(stderr,"[orbit-click] %x at %d,%d move %d yaw %.2f tilt %.2f zoom %.2f\n",id,a,b,move,yaw,tilt,mag);
    if(!id||!flight)exit(3);
    if(move==2){testAnchorX=a;testAnchorY=b;}
    SDL_Event e={0};e.type=SDL_MOUSEMOTION;e.motion.x=a;e.motion.y=b;SDL_PushEvent(&e);
    if((move>=3&&move<=8)||move==12)return;
    e.type=SDL_MOUSEBUTTONDOWN;e.button.button=1;e.button.x=a;e.button.y=b;SDL_PushEvent(&e);
    e.type=SDL_MOUSEBUTTONUP;SDL_PushEvent(&e);
    if(move==15){e.type=SDL_MOUSEMOTION;e.motion.x=a+56;e.motion.y=b;SDL_PushEvent(&e);}
}
#endif
