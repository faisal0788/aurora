#include "model-fit.h"
#include "studio/lookup.h"
typedef struct {
    unsigned building;
    float x,y;
    int z,u,v,level,color;
} RallyPoint;

// A building's focus can also refer to a non-cell object. Accept only a
// cell that resolves back to itself in this map. Copy both ends while on
// the game thread so scrolling either end out of view keeps the route.
static void sampleRally(RallyPoint *r,unsigned o,unsigned player){
    unsigned cell=MEM32(o+0x218),cells=MEM32(MAP_INSTANCE+MAP_CELLS);
    if(!cell||!cells||!MEM8(o+OBJ_IS_ON_MAP)||(int)MEM32(o+OBJ_HEALTH)<=0)return;
    unsigned u=MEM16(cell+0x24),v=MEM16(cell+0x26);
    if(u>=512||v>=512||MEM32(cells+4*(u+512*v))!=cell)return;
    unsigned type=MEM32(o+BUILDING_TYPE);
    if(!type)return;
    char name[25]={0};
    memcpy(name,hle_ptr(type+TYPE_ID),24);
    Footprint plan=footprintFor(artSlot(name));
    if(!plan.width||!plan.depth)return;
    foundationCenter(MEM32(o+OBJ_LOCATION),MEM32(o+OBJ_LOCATION+4),plan,&r->x,&r->y);
    r->building=o;r->z=MEM32(o+OBJ_LOCATION+8);
    r->u=u;r->v=v;r->color=MEM32(player+HOUSE_COLOR);
    r->level=MEM8(cell+0x11b)+4*!!(MEM32(cell+0x140)&0x100);
}
// Presentation-only snapshot from the local display class. Foundation data
// consists of signed cell pairs ending with the engine's sentinel.
typedef struct {
    unsigned player;
    int cursor,repair,sell,n,nearby,cx,cy,dx,dy;
    short cells[120][2];
    int group[128],members;
    RallyPoint rally;
    int reach,minimum;
    unsigned friendly[32],friends;
} Interaction;
static Interaction inputs,mouseUI;
static SDL_SpinLock inputLock;
static void sampleInteraction(unsigned player){
    unsigned m=MAP_INSTANCE;
    // In 1.001 the byte at 0x555c selects the small radar variant.
    // The following word holds the active action, independent of sprite frame.
    Interaction state={.player=player,.cursor=MEM32(m+0x5560),.repair=MEM8(m+0x11b0),.sell=MEM8(m+0x11b1)};
    // Same read-only offsets as the host API for allies and weapons.
    unsigned houses=MEM32(HOUSE_ARRAY+DVC_ITEMS),count=MEM32(HOUSE_ARRAY+DVC_COUNT);
    unsigned allies=MEM32(player+0x5788);
    if(houses&&count<=32)for(unsigned j=0;j<count;j++){
        unsigned h=MEM32(houses+4*j);
        if(!h)continue;
        unsigned index=MEM32(h+HOUSE_INDEX);
        if(index<32&&(allies&(1u<<index)))state.friendly[state.friends++]=h;
    }
    unsigned data=MEM32(m+0x117c);
    if(data&&MEM32(m+0x11a4)&&MEM32(m+0x11a8)){
        state.cx=(int16_t)MEM16(m+0x1174);state.cy=(int16_t)MEM16(m+0x1176);
        state.dx=(int16_t)MEM16(m+0x1178);state.dy=(int16_t)MEM16(m+0x117a);
        state.nearby=MEM8(m+0x1180);
        // The installed display class keeps its active buffer at this address.
        // A wall being laid as a line uses another buffer of the same form.
        if(data>=0x10000&&data<0xf0000000u){
            for(int j=0;j<120;j++){
                int x=(int16_t)MEM16(data+4*j),y=(int16_t)MEM16(data+4*j+2);
                if(abs(x)>60||abs(y)>60)break;
                state.cells[j][0]=x;state.cells[j][1]=y;state.n++;
            }
        }
    }
    unsigned a=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
    if(a&&n<65536)for(unsigned i=0;i<n&&state.members<128;i++){
        unsigned o=MEM32(a+4*i);
        if(o&&MEM8(o+OBJ_IS_SELECTED)&&MEM32(o+TECHNO_OWNER)==player&&MEM8(o+OBJ_IS_ALIVE)&&!MEM8(o+OBJ_IN_LIMBO)){
            state.group[state.members++]=o;
            if(state.members==1){
                unsigned vt=MEM32(o);
                unsigned off=vt==VT_UNIT?UNIT_TYPE:vt==VT_INFANTRY?INFANTRY_TYPE:
                    vt==VT_BUILDING?BUILDING_TYPE:vt==VT_AIRCRAFT?AIRCRAFT_TYPE:0;
                unsigned type=off?MEM32(o+off):0;
                unsigned weapon=type?MEM32(type+0x898):0;
                if(weapon){
                    state.reach=MEM32(weapon+0xb4);
                    state.minimum=MEM32(weapon+0xb8);
                }
            }
            if(MEM32(o)==VT_BUILDING)sampleRally(&state.rally,o,player);
        }
    }
    SDL_AtomicLock(&inputLock);inputs=state;SDL_AtomicUnlock(&inputLock);
#ifdef AU_TEST
    static int prior=-1,oldN=-1;
    if(prior!=state.cursor||oldN!=state.n){
        fprintf(stderr,"[pointer] %d mode %d footprint %d center %d,%d delta %d,%d nearby %d\n",
         tick,state.cursor,state.n,state.cx,state.cy,state.dx,state.dy,state.nearby);
        prior=state.cursor;oldN=state.n;
    }
#endif
}
static int member(int id){
    for(int i=0;i<mouseUI.members;i++)if(mouseUI.group[i]==id)return 1;
    return 0;
}
