// Observe only objects drawn to the game's composite surface. All reads occur
// on the game thread, never on the presentation thread.
#include "recomp_types.h"
#include "fields.h"
#include "world.h"
#include "model-fit.h"
#define PIXELS_MAX 2600000
typedef struct {uint16_t x,y,before,after;} Change;
typedef struct {int n,used; Actor actor[DRAW_LIST];Change data[PIXELS_MAX];} Frame;
// Frame copies can publish disjoint parts of the same game tick.
// The producer owns staged. Both published batches are protected by g_pub_lock.
static Frame staged;
typedef struct {Frame list; unsigned tick; int mapX,mapY;} Drawing;
static Drawing batches[2];
static int batch;

// The full presented surface includes the sidebar. Host draws may target
// a narrower surface. Pass the presented extent under g_pub_lock.
static int viewWidth,viewHeight;
typedef struct { unsigned id[2*DRAW_LIST]; } SceneIds;
static unsigned *sceneEntry(SceneIds *set,unsigned id){
    unsigned i=((id>>3)*2654435761u^(id>>14))&(2*DRAW_LIST-1);
    while(set->id[i]&&set->id[i]!=id)i=(i+1)&(2*DRAW_LIST-1);
    return &set->id[i];
}
static inline float facing(unsigned adr) {
    int goal=MEM16(adr),start=MEM16(adr+4);
    int delta=(int16_t)(goal-start);
    int begin=MEM32(adr+8),duration=MEM32(adr+16),elapsed=MEM32(RA2_GAME_FRAME_VA)-begin;
    float a=(begin>=0 && duration>0 && elapsed>=0 && elapsed<duration)?start+delta*(float)elapsed/duration:goal;
    return 6.28318531f*a/65536.f;
}
#include "roster.inc"
// Height above the ground under the object, in the renderer's vertical units.
static float airHeight(unsigned o,int dropping){
    int X=MEM32(o+OBJ_LOCATION),Y=MEM32(o+OBJ_LOCATION+4),Z=MEM32(o+OBJ_LOCATION+8);
    unsigned cells=MEM32(MAP_INSTANCE+MAP_CELLS);
    int cx=X>>8,cy=Y>>8,level=0;
    if(cells&&(unsigned)cx<512&&(unsigned)cy<512){
        unsigned p=MEM32(cells+4*(cx+cy*512));
        if(p)level=MEM8(p+0x11b);
    }
    int h=Z-level*104-(MEM8(o+0x8C)?4*104:0);
    // Keep the normal slope tolerance for ground units. During descent
    // the canopy must stay attached right down to the surface.
    return h>(dropping?0:48)?h*(17.32050808f/104.f):0;
}
// The invulnerability timer: a start frame, then its length in frames.
static int curtained(unsigned o){
    int start=MEM32(o+0x18C),length=MEM32(o+0x194);
    int now=MEM32(RA2_GAME_FRAME_VA);
    return start!=-1&&length>0&&now>=start&&now-start<length;
}
static void flightState(Actor *a,unsigned o){
    int dropping=a->role<2&&MEM8(o+0x84);
    a->air=a->role==2||a->role==4?0:airHeight(o,dropping);
    // The parachute flag alone can remain set after touchdown.
    a->chute=dropping&&a->air>0;
    a->curtain=a->role<4&&curtained(o);
}
// Techno storage in the 1.001 host consists of four floating-point bins.
// Use the live type's Storage limit so custom rules and both trucks work.
static void readTruck(Actor *a,unsigned o,unsigned type){
    if(a->role||!a->owner||(unsigned)a->owner!=MEM32(CURRENT_PLAYER)||
       (strcmp(a->name,"CMIN")&&strcmp(a->name,"HARV")))return;
    int cap=(int)MEM32(type+0x800);
    if(cap<=0)return;
    float bins[4],total=0;
    memcpy(bins,GUEST_PTR(o+0x33c),sizeof bins);
    for(int j=0;j<4;j++){
        if(!isfinite(bins[j])||bins[j]<0)return;
        total+=bins[j];
    }
    a->capacity=cap;
    a->load=fminf(1,total/cap);
    a->gemShare=total>0?bins[1]/total:0;
}
static int have_draws(int i){(void)i;return staged.n>0;}
static void visible_draw(void (*draw)(void), int role){
    uint32_t o=g_ecx,pt=MEM32(g_esp+4),ds=MEM32(0x887314);
    Frame* f=&staged;
    if(!ds||!o||!pt||!HD_LIVE||!enabled||(unsigned)f->n>=DRAW_LIST){draw();return;}
    Actor a={.elevation=(int)MEM32(o+OBJ_LOCATION+8)*(17.32050808f/104.f),.id=o,.role=role,.x=MEM32(pt),.y=MEM32(pt+4)};
    uint32_t type=MEM32((o+(unsigned[]){UNIT_TYPE,INFANTRY_TYPE,BUILDING_TYPE,AIRCRAFT_TYPE,0xC8}[role]));
    if(!type || type<0x10000 || type>0xefffffffu){draw();return;}
    memcpy(a.name,GUEST_PTR(type+TYPE_ID),24);
    if(role!=4) {
        a.mission=MEM32(o+MISSION_CURRENT);
        a.owner=MEM32(o+TECHNO_OWNER);
        a.color=a.owner?MEM32(a.owner+HOUSE_COLOR):0;
        a.selected=MEM8(o+OBJ_IS_SELECTED);
        a.localSelection=a.selected&&a.owner&&a.owner==(int)MEM32(CURRENT_PLAYER)&&
          MEM8(o+OBJ_IS_ALIVE)&&!MEM8(o+OBJ_IN_LIMBO)&&(role==0||role==1);
        a.health=(float)(int)MEM32(o+OBJ_HEALTH)/fmaxf(1,(int)MEM32(type+TYPE_STRENGTH));
        a.a=facing(o+0x388);a.b=facing(o+0x3a0);
        if(role==1)a.anim=MEM32(o+INFANTRY_SEQUENCE);
        flightState(&a,o);
        readTruck(&a,o,type);
#ifdef AU_TEST
        // Test only: put our own units under the invulnerability timer.
        if(role<2&&a.owner==(int)MEM32(CURRENT_PLAYER)&&getenv("AURORA_TEST_CURTAIN")&&!a.curtain){
            MEM32(o+0x18C)=MEM32(RA2_GAME_FRAME_VA);MEM32(o+0x194)=600;
        }
        if(getenv("AURORA_AIR_TRACE")&&(a.air>0||a.chute||a.curtain||role==3)){
            static unsigned last;unsigned now=MEM32(RA2_GAME_FRAME_VA);
            if(now-last>15){last=now;fprintf(stderr,"[air] %s role %d air %.0f chute %d curtain %d\n",(char*)GUEST_PTR(type+TYPE_ID),role,a.air,a.chute,a.curtain);}
        }
#endif
    }
    routeActor(&a);
    if(role==2||role==3||a.air>0){
        a.anchorU=(int)MEM32(o+OBJ_LOCATION);
        a.anchorV=(int)MEM32(o+OBJ_LOCATION+4);
        a.anchorZ=(int)MEM32(o+OBJ_LOCATION+8);
    }
#ifdef AU_TEST
    static int teams[256];
    if(a.role<4 && !teams[a.color&255]){
        teams[a.color&255]=1;
        fprintf(stderr,"[hue] %d %s at %d,%d\n",a.color,a.name,a.x,a.y);
    }
#endif
    uint8_t *px;int w,h,stride,bpp;
    if(a.model<0){draw();return;}
    static int trace=-1;
    if(trace<0)trace=getenv("AURORA_TRACE")?1:0;
    if(!hle_dd_surface_pixels(MEM32(ds+28),&px,&w,&h,&stride,&bpp)||bpp!=16){draw();return;}
    uint32_t clip=MEM32(g_esp+8);
    if(clip){
        a.x+=(int)MEM32(clip);
        a.y+=(int)MEM32(clip+4);
    }
#ifdef AU_TEST
    if(role<2&&getenv("AURORA_POS_TRACE")){
        unsigned tac=MEM32(TACTICAL_INSTANCE);
        int X=MEM32(o+OBJ_LOCATION),Y=MEM32(o+OBJ_LOCATION+4),Z=MEM32(o+OBJ_LOCATION+8);
        fprintf(stderr,"[pos] role %d draw %d %d formula %d %d\n",role,a.x,a.y,
            (X-Y)*30/256+(w-168)/2-(int)MEM32(tac+0xd64),(X+Y)*15/256-Z*15/104+(h-32)/2-(int)MEM32(tac+0xd68));
    }
#endif
    int r=(int[]){72,26,173,96,63}[role],top=(int[]){78,53,204,113,149}[role];
    int left=a.x-r,right=a.x+r,up=a.y-top,down=a.y+(role==2?132:r);
    if(left<0)left=0;
    if(up<0)up=0;
    if(right>w)right=w;
    if(down>h)down=h;
    int rw=right-left,rh=down-up;
    static uint16_t back[360*360];
    static int nested;
    if(nested||rw<=0||rh<=0||rw>360||rh>360||f->used+rw*rh>=PIXELS_MAX){draw();return;}
    for(int j=0;j<rh;j++) memcpy(back+j*rw,px+(up+j)*stride+left*2,rw*2);
    nested=1;draw();nested=0;
    // The original draw can itself publish a partial frame (e.g. the
    // sidebar refreshing while the player clicks). Publication resets
    // staged.used. Reserve against the current batch only AFTER draw().
#ifdef AU_TEST
    static int forcedSplit;
    if(!forcedSplit && g_pub_lock_init && a.localSelection && f->used>0 && f->n>0 && getenv("AURORA_TEST_SPLIT")){
        forcedSplit=1;
        EnterCriticalSection(&g_pub_lock);
        clear_draw_list(g_build);
        LeaveCriticalSection(&g_pub_lock);
        fprintf(stderr,"[test] split during actor capture\n");
    }
#endif
    if((unsigned)f->n>=DRAW_LIST || (unsigned)f->used>(unsigned)(PIXELS_MAX-rw*rh))return;
    a.first=f->used;
    a.x0=right;a.x1=left;a.y0=down;a.y1=up;
    for(int j=0;j<rh;j++){
        const uint16_t *row=(uint16_t*)(px+(up+j)*stride)+left;
        // The capture box must cover every facing and pose. Most of its
        // pixels are unchanged background. Compare complete spans before
        // performing the more expensive per-pixel bounds and change log.
        const uint16_t *before=back+j*rw;
        if(!memcmp(before,row,rw*sizeof *row))continue;
        int first=0,last=rw;
        while(last-first>=16&&!memcmp(before+first,row+first,32))first+=16;
        while(last-first>=16&&!memcmp(before+last-16,row+last-16,32))last-=16;
        for(int i=first;i<last;i++){
            uint16_t prev=before[i],now=row[i];
            if(prev==now)continue;
            int x=left+i,y=up+j;
            f->data[f->used++]=(Change){x,y,prev,now};
            if(x<a.x0)a.x0=x;
            if(y<a.y0)a.y0=y;
            if(x>a.x1)a.x1=x;
            if(y>a.y1)a.y1=y;
        }
    }
    a.amount=f->used-a.first;
#ifdef AU_TEST
    if(getenv("AURORA_FX_TRACE")&&((role==2&&a.model>=50&&a.model<=52)||a.localSelection||(role==1&&a.health<=0))){
        fprintf(stderr,"[stage] %u %x %s m%d anim%d %.2f at %d %d box %d %d %d %d n%d\n",
          MEM32(RA2_GAME_FRAME_VA),o,a.name,a.mission,a.anim,a.health,a.x,a.y,a.x0,a.y0,a.x1,a.y1,a.amount);
    }
#endif
    if(trace && a.amount>20 && trace++<16)fprintf(stderr,"[draw] %s %d %d pixels %d\n",a.name,a.x,a.y,a.amount);
    // Only fixed-scale members of our own selected group can use an
    // anchor without measured extents. Other meshes need a real footprint.
    int ownUnit=a.localSelection && (role==1 || (role==0 && a.model<8));
    if(ownUnit&&!a.amount){
        int span=role==1?5:19;
        a.x0=a.x-span;a.x1=a.x+span;a.y0=a.y-19;a.y1=a.y+(role==1?2:9);
    }
    // An aircraft the game drew is kept even where its pixels fell outside
    // the sampled box (high flight) or were covered again.
    int flying=role==3&&MEM8(o+OBJ_IS_ALIVE)&&!MEM8(o+OBJ_IN_LIMBO)&&(int)MEM32(o+OBJ_HEALTH)>0;
    if(flying&&a.amount<6){
        f->used=a.first;a.amount=0;a.synthetic=1;
        a.x0=a.x-19;a.x1=a.x+19;a.y0=a.y-19;a.y1=a.y+9;
    }
    if((a.amount>=6 || ownUnit || flying) && a.model>=0)f->actor[f->n++]=a;
    else f->used=a.first;
}
#define DRAW(T,R) void __real_##T(void);void __wrap_##T(void){visible_draw(__real_##T,R);}
DRAW(UnitClass__virtual_69,0)
DRAW(InfantryClass__virtual_69,1)
DRAW(BuildingClass__virtual_69,2)
DRAW(AircraftClass__virtual_69,3)
DRAW(TerrainClass__virtual_69,4)

// Structures and terrain are often redrawn only in dirty rectangles. Retain
// a bounded snapshot in map coordinates and require matching pixels each use.
typedef struct { Actor item; int x,y; Change *changes; } StaticDraw;
#define SITE_LIMIT 384
static StaticDraw fixed[SITE_LIMIT][2];
static int oldest;
// Republish fixed sites from the game thread under g_pub_lock. Only
// owned sites get live updates. A foreign site requires both an earlier
// host draw and an open cell before we reuse its last drawn appearance.
static unsigned char ownSite[SITE_LIMIT],knownSite[SITE_LIMIT];
static int openMapCell(int x,int y);
static void refreshSites(void){
    memset(ownSite,0,sizeof ownSite);
    memset(knownSite,0,sizeof knownSite);
    unsigned player=MEM32(CURRENT_PLAYER),count=MEM32(TECHNO_ARRAY+DVC_COUNT);
    unsigned list=MEM32(TECHNO_ARRAY+DVC_ITEMS);
    if(!list||!player||count>65536)return;
    // Index the few sites in the draw cache once. Large urban maps can
    // have hundreds more buildings than the camera has actually seen.
    unsigned short heads[512]={0},next[SITE_LIMIT];
    for(int k=0;k<SITE_LIMIT;k++){
        const Actor *a=&fixed[k][0].item;
        if(!a->amount||a->role!=2)continue;
        unsigned bucket=((unsigned)a->id*2654435761u)>>23;
        next[k]=heads[bucket];heads[bucket]=k+1;
    }
    for(unsigned j=0;j<count;j++){
        unsigned obj=MEM32(list+j*4);
#ifdef AU_TEST
        if(obj&&MEM32(obj)==VT_UNIT&&MEM32(obj+TECHNO_OWNER)==player&&getenv("AURORA_SIZE_TRACE")){
            unsigned type=MEM32(obj+UNIT_TYPE);
            if(type&&!strncmp((char*)GUEST_PTR(type+TYPE_ID),"CMIN",5)){
                int x=MEM32(obj+OBJ_LOCATION),y=MEM32(obj+OBJ_LOCATION+4),z=MEM32(obj+OBJ_LOCATION+8);
                fprintf(stderr,"[native-miner] %u %x %d %d %d %d %d\n",
                    MEM32(RA2_GAME_FRAME_VA),obj,556+(x-y)*30/256,344+(x+y)*15/256-z*15/104,
                    MEM8(obj+OBJ_IS_ALIVE),MEM8(obj+OBJ_IS_ON_MAP),MEM8(obj+OBJ_IN_LIMBO));
            }
        }
#endif
        if(!obj||MEM32(obj)!=VT_BUILDING||
           !MEM8(obj+OBJ_IS_ALIVE)||!MEM8(obj+OBJ_IS_ON_MAP)||MEM8(obj+OBJ_IN_LIMBO)||
           (int)MEM32(obj+OBJ_HEALTH)<=0)continue;
        // A fixed model can remain inside the orbit even after its sprite
        // leaves the host window. Revalidate the actual foundation against
        // a previous host draw. Never create a new foreign site here.
        unsigned slot=heads[(obj*2654435761u)>>23];
        if(!slot)continue;
        unsigned owner=MEM32(obj+TECHNO_OWNER);
        int own=owner==player;
        if(!own&&!openMapCell(MEM32(obj+OBJ_LOCATION),MEM32(obj+OBJ_LOCATION+4)))continue;
        for(int k=(int)slot-1;k>=0;k=(int)next[k]-1){
            StaticDraw *pair=fixed[k];
            Actor *a=&pair[0].item;
            if((unsigned)a->id!=obj)continue;
            unsigned type=MEM32(obj+BUILDING_TYPE);
            if(!type||!sameFoundation(a,obj,owner,MEM32(obj+OBJ_LOCATION),MEM32(obj+OBJ_LOCATION+4),
                                       MEM32(obj+OBJ_LOCATION+8),(char*)GUEST_PTR(type+TYPE_ID)))continue;
            knownSite[k]=1;
            if(!own)break; // Leave the last observed appearance intact.
            for(int p=0;p<2;p++){
                Actor *current=&pair[p].item;
                if(!current->amount)continue;
                current->mission=MEM32(obj+MISSION_CURRENT);
                current->selected=MEM8(obj+OBJ_IS_SELECTED);
                current->curtain=curtained(obj);
                current->health=(float)(int)MEM32(obj+OBJ_HEALTH)/fmaxf(1,(int)MEM32(type+TYPE_STRENGTH));
            }
            ownSite[k]=1;
            break;
        }
    }
}
// Trees are game objects with a fixed map position. Once the object is known
// it is placed from that position, not from the part of it drawn so far.
static unsigned treeVt;
static int treeAlive(unsigned obj){
    return treeVt&&obj&&MEM32(obj)==treeVt&&MEM8(obj+OBJ_IS_ALIVE)&&MEM8(obj+OBJ_IS_ON_MAP)&&!MEM8(obj+OBJ_IN_LIMBO);
}
// An object the game drew this tick and still holds alive on the map is
// shown from its recorded state. Its pixels in the 2D frame are not consulted.
static int objectAlive(const Actor *a){
    unsigned o=(unsigned)a->id;
    if(a->role==4)return treeAlive(o);
    static const unsigned kinds[]={VT_UNIT,VT_INFANTRY,VT_BUILDING,VT_AIRCRAFT};
    if(!o||(unsigned)a->role>3||MEM32(o)!=kinds[a->role])return 0;
    return MEM8(o+OBJ_IS_ALIVE)&&MEM8(o+OBJ_IS_ON_MAP)&&!MEM8(o+OBJ_IN_LIMBO)&&(int)MEM32(o+OBJ_HEALTH)>0;
}
static void remember_site(Actor a,int mx,int my){
    if(a.role==2&&footprintFor(a.mesh).width){
        if(a.amount<24)return;
    }else if(a.role==4){
        if(!treeVt&&a.id)treeVt=MEM32((unsigned)a.id);
        if(a.amount<24)return;
    }else if(a.amount<180||a.y1-a.y0<24||a.x1-a.x0<17)return;
    StaticDraw *slot=NULL;
    for(int t=0;t<SITE_LIMIT;t++)if(fixed[t][0].item.id==a.id){slot=fixed[t];break;}
    if(!slot)slot=fixed[oldest++%SITE_LIMIT];
    int same=slot->item.amount&&slot->item.id==a.id&&slot->item.mesh==a.mesh&&
             slot->item.model==a.model&&slot->item.owner==a.owner&&
             slot->item.anchorU==a.anchorU&&slot->item.anchorV==a.anchorV&&
             abs(slot->item.x+slot->x-a.x-mx)<8&&abs(slot->item.y+slot->y-a.y-my)<8;
    // Keep an intact body plus the current redraw. A succession of
    // small dirty rectangles must not evict the only usable silhouette.
    int partial=same&&slot->item.amount>a.amount*1.20f&&a.mission!=18&&a.mission!=19;
    // Cache the background survey for a tree across partial redraws.
    if(same && a.role==4)a.anim=slot[0].item.anim;
    size_t bytes=a.amount*sizeof(Change);
    Change *copy=realloc(slot[1].changes,bytes);
    if(!copy)return;
    memcpy(copy,staged.data+a.first,bytes);
    if(partial){
        // A tree redrawn through a small dirty rectangle (the pointer passing
        // over it) keeps the outline of its whole body, so it cannot shift.
        if(a.role==4){
            int ox=slot->x-mx,oy=slot->y-my;
            a.x0=slot->item.x0+ox;a.x1=slot->item.x1+ox;
            a.y0=slot->item.y0+oy;a.y1=slot->item.y1+oy;
        }
        slot[1]=(StaticDraw){a,mx,my,copy};
        return;
    }
    slot[1]=slot[0];
    if(!same)slot[1].item.amount=0;
    slot[0]=(StaticDraw){a,mx,my,copy};
}
// The game draws only what lies inside its own viewport, at its own tick
// rate. Units just outside it (the strip that scrolls into view between two
// ticks, or the wider area a tilted camera shows) are taken from the object
// list: our own always, others only if the game itself drew them recently.
// A recently seen unit outside the host view must still be in open
// terrain. Never extend visibility into an unrevealed or re-shrouded cell.
static int openMapCell(int x,int y){
    int u=(x>>8)-1,v=(y>>8)-1;
    unsigned cells=MEM32(MAP_INSTANCE+MAP_CELLS);
    if(!cells||(unsigned)u>=512||(unsigned)v>=512)return 0;
    unsigned cell=MEM32(cells+4*(u+v*512));
    return cell&&MEM8(cell+0x120)==255;
}
// Aligned object addresses frequently share their low bits. Keep four
// candidates per bucket so adjacent aircraft cannot evict one another.
typedef struct { unsigned id,tick,owner; int role; } LastDraw;
static LastDraw drawnLately[2048][4];
static LastDraw *drawSlot(unsigned id,unsigned tick){
    LastDraw *bucket=drawnLately[(id*2654435761u)>>21],*oldest=bucket;
    for(int i=0;i<4;i++){
        if(bucket[i].id==id)return bucket+i;
        if(!bucket[i].id||tick-bucket[i].tick>tick-oldest->tick)oldest=bucket+i;
    }
    return oldest;
}
static void addUnseen(Frame *dst,unsigned tick,int mapX,int mapY){
    unsigned player=MEM32(CURRENT_PLAYER),count=MEM32(TECHNO_ARRAY+DVC_COUNT);
    unsigned list=MEM32(TECHNO_ARRAY+DVC_ITEMS);
    if(!list||!player||count>65536||viewWidth<400||viewHeight<300)return;
    int viewW=viewWidth,viewH=viewHeight;
    ViewExtent extent=cameraExtent();
    SceneIds present={0};
    for(int j=0;j<dst->n;j++){
        unsigned id=dst->actor[j].id;
        *sceneEntry(&present,id)=id;
    }
    for(int k=0;k<SITE_LIMIT;k++)if(ownSite[k]){
        unsigned id=fixed[k][0].item.id;
        *sceneEntry(&present,id)=id;
    }
    for(unsigned j=0;j<count&&dst->n<DRAW_LIST;j++){
        unsigned o=MEM32(list+j*4);
        if(!o)continue;
        unsigned vt=MEM32(o);
        int role=vt==VT_UNIT?0:vt==VT_INFANTRY?1:vt==VT_BUILDING?2:vt==VT_AIRCRAFT?3:-1;
        if(role<0||!MEM8(o+OBJ_IS_ALIVE)||!MEM8(o+OBJ_IS_ON_MAP)||MEM8(o+OBJ_IN_LIMBO)||(int)MEM32(o+OBJ_HEALTH)<=0)continue;
        unsigned owner=MEM32(o+TECHNO_OWNER);
        if(owner!=player){
            const LastDraw *last=drawSlot(o,tick);
            if(role==2||last->id!=o||last->owner!=owner||last->role!=role||tick-last->tick>45)continue;
        }
        unsigned *entry=sceneEntry(&present,o);
        if(*entry)continue;
        int X=MEM32(o+OBJ_LOCATION),Y=MEM32(o+OBJ_LOCATION+4),Z=MEM32(o+OBJ_LOCATION+8);
        int x=(X-Y)*30/256+viewW/2-mapX,y=(X+Y)*15/256-Z*15/104+viewH/2-mapY;
        // A partial publication may omit a friendly body just as it
        // crosses back into the native rectangle. Reconstruct only owned,
        // live bodies there. Foreign actors still require native evidence.
        if(x>=8&&y>=8&&x<viewW-8&&y<viewH-8&&(owner!=player||!extent.active))continue;
        if(outsideExtent(extent,x,y,viewW,viewH))continue;
        if(owner!=player&&!openMapCell(X,Y))continue;
        static const unsigned typeAt[]={UNIT_TYPE,INFANTRY_TYPE,BUILDING_TYPE,AIRCRAFT_TYPE};
        uint32_t type=MEM32(o+typeAt[role]);
        if(!type||type<0x10000||type>0xefffffffu)continue;
        Actor a={.elevation=Z*(17.32050808f/104.f),.id=o,.role=role,.x=x,.y=y,.synthetic=1};
        memcpy(a.name,GUEST_PTR(type+TYPE_ID),24);
        a.mission=MEM32(o+MISSION_CURRENT);a.owner=owner;
        a.color=owner?MEM32(owner+HOUSE_COLOR):0;
        a.selected=MEM8(o+OBJ_IS_SELECTED);
        a.localSelection=a.selected&&owner==player&&(role==0||role==1);
        a.health=(float)(int)MEM32(o+OBJ_HEALTH)/fmaxf(1,(int)MEM32(type+TYPE_STRENGTH));
        a.a=facing(o+0x388);a.b=facing(o+0x3a0);
        if(role==1)a.anim=MEM32(o+INFANTRY_SEQUENCE);
        flightState(&a,o);
        if(role==2||role==3||a.air>0){a.anchorU=X;a.anchorV=Y;a.anchorZ=Z;}
        readTruck(&a,o,type);
        routeActor(&a);
        if(a.model<0||(role==2&&!footprintFor(a.mesh).width))continue;
        if(role==2)a.ownStructure=1;
        *entry=o;
        int span=role==1?5:19;
        a.x0=a.x-span;a.x1=a.x+span;a.y0=a.y-19;a.y1=a.y+(role==1?2:9);
        a.first=dst->used;a.amount=0;a.synthetic=2;
        dst->actor[dst->n++]=a;
    }
}
static void clear_draw_list(int i){
    (void)i;
    unsigned tac=MEM32(TACTICAL_INSTANCE),tick=MEM32(RA2_GAME_FRAME_VA);
    if(tac){
        battlefieldX=MEM32(tac+0xd64);battlefieldY=MEM32(tac+0xd68);
        Drawing *b=&batches[batch];
        if(tick<b->tick){
            for(int t=0;t<SITE_LIMIT;t++)fixed[t][0].item.amount=fixed[t][1].item.amount=0;
            batches[0].list.n=batches[1].list.n=0;
            memset(drawnLately,0,sizeof drawnLately);
        }
        if(tick!=b->tick || battlefieldX!=b->mapX || battlefieldY!=b->mapY){
            batch^=1;b=&batches[batch];
            b->list.n=b->list.used=0;b->tick=tick;b->mapX=battlefieldX;b->mapY=battlefieldY;
        }
        Frame *dst=&b->list;
        // Supplemental observations occupy the tail only. Refresh them
        // after every partial native publication, giving real draws priority.
        while(dst->n&&dst->actor[dst->n-1].synthetic==2)dst->n--;
        for(int j=0;j<staged.n;j++){
            Actor a=staged.actor[j];
            // Zero changes are valid for a selected, completely hidden
            // infantry model. Every other span must also fit this batch.
            if((unsigned)staged.used>PIXELS_MAX || (unsigned)a.first>(unsigned)staged.used ||
               (unsigned)a.amount>(unsigned)(staged.used-a.first)){
#ifdef AU_TEST
                fprintf(stderr,"[test] invalid actor span\n");
#endif
                continue;
            }
            if(a.role==2||a.role==4){
                remember_site(a,battlefieldX,battlefieldY);
                continue;
            }
            if(a.amount>=6||a.role==3)
                *drawSlot((unsigned)a.id,tick)=(LastDraw){(unsigned)a.id,tick,(unsigned)a.owner,a.role};
            if((unsigned)dst->n>=DRAW_LIST || (unsigned)dst->used>PIXELS_MAX ||
               a.amount>PIXELS_MAX-dst->used)continue;
            memcpy(dst->data+dst->used,staged.data+a.first,a.amount*sizeof(Change));
            a.first=dst->used;dst->used+=a.amount;
            dst->actor[dst->n++]=a;
        }
        refreshSites();
        addUnseen(dst,tick,battlefieldX,battlefieldY);
    }
    staged.n=staged.used=0;
}
DRAW(BuildingClass__virtual_70,2)
DRAW(TerrainClass__virtual_70,4)
