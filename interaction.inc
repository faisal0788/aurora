// Presentation-only snapshot from the local display class. Foundation data
// consists of signed cell pairs ending with the engine's sentinel.
typedef struct {
    unsigned player;
    int cursor,repair,sell,n,nearby,cx,cy,dx,dy;
    short cells[120][2];
    int group[128],members;
} Interaction;
static Interaction inputs,mouseUI;
static SDL_SpinLock inputLock;
static void sampleInteraction(unsigned player){
    unsigned m=MAP_INSTANCE;
    // In 1.001 the byte at 0x555c selects the small radar variant.
    // The following word holds the active action, independent of sprite frame.
    Interaction state={.player=player,.cursor=MEM32(m+0x5560),.repair=MEM8(m+0x11b0),.sell=MEM8(m+0x11b1)};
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
        if(o&&MEM8(o+OBJ_IS_SELECTED)&&MEM32(o+TECHNO_OWNER)==player&&MEM8(o+OBJ_IS_ALIVE)&&!MEM8(o+OBJ_IN_LIMBO))
            state.group[state.members++]=o;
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
