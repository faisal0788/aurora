// Observation only. The host remains responsible for combat, visibility,
// random state and object lifetime. The draw hook records real pixel deltas.
enum {SPRITE,SHOT,FLAME,BLAST,PROJECTILE,SMOKE,FRAGMENT};
typedef struct {unsigned id,frame;int role;} LastHit;
static SDL_SpinLock effectLock;
static FxStamp fxQueue[FX_SLOTS];
static LastHit deaths[FX_DEATHS];
static unsigned deathCount;
// Superweapon moments, recognised by the name of the game's own animation.
enum {SW_NUKE=1,SW_BOLT,SW_CLOUD,SW_IRON,SW_CHRONO,SW_PSI,SW_DESCENT};
typedef struct {int kind,x,y,z,mapX,mapY;} SuperCue;
static SuperCue superCues[32];
static unsigned superCount;
static struct { unsigned id,frame; int kind; } seenSuper[96];
static void resetCombat(void){
    SDL_AtomicLock(&effectLock);
    deathCount=superCount=0;
    memset(seenSuper,0,sizeof seenSuper);
    for(int i=0;i<FX_SLOTS;i++)fxQueue[i].id=0;
    SDL_AtomicUnlock(&effectLock);
}
// The descending sprite belongs to the projectile draw path, not AnimClass.
// Observe the host pose only. A blast alone never predicts or delays a drop.
static int descentSprite(const char *s){
    return !SDL_strcasecmp(s,"GiantNukeDown")||!SDL_strcasecmp(s,"NukeDown");
}
static int superKind(const char *s){
    if(!strncmp(s,"NUKEBALL",8)||!strncmp(s,"NUKEANIM",8))return SW_NUKE;
    if(!strncmp(s,"WCLBOLT",7)||!strcmp(s,"EXPLOLB"))return SW_BOLT;
    if(!strncmp(s,"WCCLOUD",7))return SW_CLOUD;
    if(!strncmp(s,"IRONBLST",8)||!strncmp(s,"FORCSHLD",8)||!strncmp(s,"FSIDLE",6))return SW_IRON;
    if(!strncmp(s,"CHRONO",6)||!strncmp(s,"WARPOUT",7)||!strncmp(s,"WARPIN",6))return SW_CHRONO;
    if(!strncmp(s,"PDFX",4)||!strncmp(s,"DOMWARN",7)||!strncmp(s,"YURICNTL",8)||!strncmp(s,"GENDEATH",8))return SW_PSI;
    return 0;
}
// Coalesce repeated observations of the same vertical animation in map
// coordinates. Each new draw refreshes its height, unlike one-shot flashes.
static void noteDescent(int u,int v,int z){
    SDL_AtomicLock(&effectLock);
    unsigned i=0;
    while(i<superCount&&(superCues[i].kind!=SW_DESCENT||superCues[i].x!=u||superCues[i].y!=v))i++;
    if(i<32){
        superCues[i]=(SuperCue){SW_DESCENT,u,v,z,0,0};
        if(i==superCount)superCount++;
    }
    SDL_AtomicUnlock(&effectLock);
}
static void noteSuper(const FxStamp *f){
    int kind=superKind(f->name);
#ifdef AU_TEST
    if(getenv("AURORA_TEST_SUPER")&&f->kind==BLAST){
        static unsigned n;kind=1+(n++/3)%6;
    }
#endif
    if(!kind)return;
    // IDs share low bits, especially when several cloud animations run
    // together. Keep the whole visible set so they cannot evict one another.
    SDL_AtomicLock(&effectLock);
    int h=0,repeat=0;
    for(int i=0;i<96;i++){
        if(seenSuper[i].id==f->id&&seenSuper[i].kind==kind){
            h=i;
            repeat=f->frame-seenSuper[i].frame<=3;
            break;
        }
        if(!seenSuper[i].id||f->frame-seenSuper[i].frame>f->frame-seenSuper[h].frame)h=i;
    }
    seenSuper[h].id=f->id;seenSuper[h].frame=f->frame;seenSuper[h].kind=kind;
    if(repeat){SDL_AtomicUnlock(&effectLock);return;}
    if(superCount<32)superCues[superCount++]=(SuperCue){kind,f->x,f->y,f->z,f->mapX,f->mapY};
    SDL_AtomicUnlock(&effectLock);
#ifdef AU_TEST
    fprintf(stderr,"[super] %s kind %d at %d %d\n",f->name,kind,f->x,f->y);
#endif
}
static int fxKind(const char *s){
    if(!strncmp(s,"GUNFIRE",7)||!strncmp(s,"MGUN",4)||!strncmp(s,"MUZZ",4))return SHOT;
    if(!strncmp(s,"FIRE",4)||!strncmp(s,"FLAME",5))return FLAME;
    if(!strncmp(s,"TWLT",4)||!strncmp(s,"S_BANG",6)||!strncmp(s,"S_CLSN",6)||
       !strncmp(s,"S_TUM",5)||!strncmp(s,"EXPLO",5)||!strncmp(s,"PIFF",4))return BLAST;
    if(!strncmp(s,"SMOKE",5))return SMOKE;
    if(!strncmp(s,"DBRIS",5))return FRAGMENT;
    // These attachments are emitted by the submitted 3D mesh. Replaying
    // the host's 2D animation would leave a second copy at native height.
    if(!strcmp(s,"PARACH"))return -1;
    // The 3D water pass owns these. Replaying the flat sprite afterwards
    // would put a second wake over the nearest ship.
    if(!strcmp(s,"WAKE1")||!strcmp(s,"WAKE2"))return -1;
    if((!strncmp(s,"GAREFN",6)||!strncmp(s,"NAREFN",6))&&
       (!strcmp(s+6,"OR")||(s[6]=='L'&&s[7]>='1'&&s[7]<='4'&&
         (!s[8]||!strcmp(s+8,"D")))))return -1;
    // These are the original buildings' decorative subassemblies.
    if(strchr(s,'_')&&strchr("GCNY",s[0])&&s[1]=='A')return -1;
    return SPRITE;
}
static void observeFx(void (*draw)(void),int mode){
    static _Thread_local int busy;
    unsigned id=g_ecx,p=MEM32(g_esp+4),clip=MEM32(g_esp+8),ds=MEM32(0x887314);
    if(!SDL_AtomicGet(&requested)||!enabled||!active||busy||!id||!p||!clip||!ds){draw();return;}
    unsigned type=mode?0:MEM32(id+0xc8);
    DrawScratch *scratch=drawScratch();
    if(!scratch){draw();return;}
    FxStamp *f=&scratch->stamp;
    f->name[0]=0;
    if(type)memcpy(f->name,hle_ptr(type+TYPE_ID),24);
    else {
        static const char *const names[]={"sprite","projectile","fragment","particle","emitter","wave"};
        strcpy(f->name,names[mode]);
    }
    int drop=0;
    if(mode==1){
        // BulletClass::Type, also read by the native sprite draw.
        unsigned art=MEM32(id+0xac);
        if(art){
            const char *name=hle_ptr(art+TYPE_ID);
            drop=descentSprite(name);
            if(drop)strcpy(f->name,"GiantNukeDown");
        }
    }
    f->kind=mode==1?PROJECTILE:mode==2?FRAGMENT:fxKind(f->name);
    if(f->kind<0){draw();return;}
    f->id=id;f->frame=MEM32(RA2_GAME_FRAME_VA);f->mapX=mapX;f->mapY=mapY;
    f->x=MEM32(p)+MEM32(clip);f->y=MEM32(p+4)+MEM32(clip+4);
    f->z=MEM32(id+OBJ_LOCATION+8);
    // The source sprite can be clipped at the top. Use its map position,
    // keeping the original raster coordinates intact for fallback draws.
    if(drop)noteDescent(MEM32(id+OBJ_LOCATION),MEM32(id+OBJ_LOCATION+4),f->z);
    else if(!mode)noteSuper(f);
    uint8_t *raw;int w,h,stride,bits;
    if(!hle_dd_surface_pixels(MEM32(ds+28),&raw,&w,&h,&stride,&bits)||bits!=16||
       f->x< -FX_SIDE/2||f->y< -FX_SIDE/2||f->x>w||f->y>h){draw();return;}
    int r=f->kind==PROJECTILE?24:f->kind==SHOT?38:FX_SIDE/2;
    int x0=f->x>r?f->x-r:0,y0=f->y>r?f->y-r:0;
    int x1=f->x+r<w-168?f->x+r:w-168,y1=f->y+r<h-32?f->y+r:h-32;
    f->width=x1-x0;f->height=y1-y0;f->dx=x0-f->x;f->dy=y0-f->y;
    if(f->width<=0||f->height<=0){draw();return;}
    uint16_t *before=scratch->effect;
    for(int j=0;j<f->height;j++)memcpy(before+j*f->width,raw+(j+y0)*stride+2*x0,2*f->width);
    busy=1;draw();busy=0;
    int nw,nh,pitch,b;uint8_t *after;
    if(!hle_dd_surface_pixels(MEM32(ds+28),&after,&nw,&nh,&pitch,&b)||
       raw!=after||w!=nw||h!=nh||bits!=b||pitch!=stride)return;
    f->n=0;
    for(int j=0;j<f->height&&f->n<FX_PIXELS;j++){
        const uint16_t *row=(const uint16_t*)(raw+(j+y0)*stride)+x0;
        uint16_t *prior=before+j*f->width;
        if(!memcmp(prior,row,2*f->width))continue;
        for(int i=0;i<f->width&&f->n<FX_PIXELS;i++)if(prior[i]!=row[i])
            f->px[f->n++]=(FxPixel){i,j,row[i],prior[i]};
    }
    if(!f->n)return;
    SDL_AtomicLock(&effectLock);
    FxStamp *slot=fxQueue;
    for(int i=0;i<FX_SLOTS;i++){
        FxStamp *s=fxQueue+i;
        if(s->id==id&&s->frame==f->frame){slot=s;break;}
        if(!s->id||s->frame<slot->frame)slot=s;
    }
    memcpy(slot,f,offsetof(FxStamp,px)+f->n*sizeof(FxPixel));
    SDL_AtomicUnlock(&effectLock);
}
static void observeHit(void (*damage)(void),int role){
    unsigned id=g_ecx;
    damage();
    // Only a game-confirmed death. A sell, deploy, disappearance from
    // the screen or brief gap between two draws cannot cause an explosion.
    if(!SDL_AtomicGet(&requested)||!enabled||!active||g_eax!=4)return;
    SDL_AtomicLock(&effectLock);
    deaths[deathCount++%FX_DEATHS]=(LastHit){id,tick,role};
    SDL_AtomicUnlock(&effectLock);
}
#define FX_WRAP(NAME,HOOK,K) void __real_##NAME(void);void __wrap_##NAME(void){HOOK(__real_##NAME,K);}
FX_WRAP(AnimClass__virtual_69,observeFx,0)
FX_WRAP(BulletClass__virtual_69,observeFx,1)
FX_WRAP(VoxelAnimClass__virtual_69,observeFx,2)
FX_WRAP(ParticleClass__virtual_69,observeFx,3)
FX_WRAP(ParticleSystemClass__virtual_69,observeFx,4)
FX_WRAP(WaveClass__virtual_69,observeFx,5)
FX_WRAP(UnitClass__virtual_91,observeHit,0)
FX_WRAP(InfantryClass__virtual_91,observeHit,1)
FX_WRAP(BuildingClass__virtual_91,observeHit,2)
FX_WRAP(AircraftClass__virtual_91,observeHit,3)
FX_WRAP(TerrainClass__virtual_91,observeHit,4)
#undef FX_WRAP
