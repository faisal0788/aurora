// Camera-independent visual cues. Only the presentation thread owns this state.
typedef struct {int kind;WorldPoint p;unsigned when,seed;} SuperFx;
static SuperFx supers[48];
static unsigned superHead,firstStorm,lastStorm;
static int skyDrawn,stormLive;
static WorldPoint stormCenter;
static void resetSky(void){
    memset(supers,0,sizeof supers);
    superHead=firstStorm=lastStorm=0;
    skyDrawn=stormLive=0;
}
static WorldPoint skyPoint(int x,int y,int z,int mx,int my){
    float height=limit(z*RISE/104.f,-2*RISE,40*RISE);
    return (WorldPoint){x-camW*.5f+mx,(y-camH*.5f+my)*2+1.7320508f*height,height};
}
static int skyMatches(int kind,WorldPoint p,unsigned now){
    // The buildup and the cap share a centre. The impact and the flash
    // are two observations of the same lightning strike.
    unsigned span=kind==SW_NUKE?8500:260;
    float radius=kind==SW_NUKE?66:25;
    for(int j=0;j<48;j++){
        SuperFx *s=supers+j;
        if(s->kind==kind&&now-s->when<span&&hypotf(p.x-s->p.x,p.y-s->p.y)<radius)return 1;
    }
    return 0;
}
static int replacedSkyCue(const FxStamp *f,unsigned now){
    int kind=superKind(f->name);
    if(kind==SW_CLOUD)return stormLive;
    if(f->kind==PROJECTILE&&descentSprite(f->name)){
        WorldPoint pt=skyPoint(f->x,f->y,f->z,f->mapX,f->mapY);
        for(int i=0;i<48;i++){
            const SuperFx *s=supers+i;
            if((s->kind==SW_DESCENT||s->kind==SW_NUKE)&&hypotf(s->p.x-pt.x,s->p.y-pt.y)<66)return 1;
        }
        return 0;
    }
    if(kind!=SW_NUKE&&kind!=SW_BOLT)return 0;
    WorldPoint p=skyPoint(f->x,f->y,f->z,f->mapX,f->mapY);
    for(int j=0;j<48;j++){
        SuperFx *s=supers+j;
        if(s->kind==kind&&now-s->when<(kind==SW_NUKE?8500u:850u)&&
            hypotf(p.x-s->p.x,p.y-s->p.y)<(kind==SW_NUKE?66:25))return 1;
    }
    return 0;
}
static void collectSky(unsigned now){
    SuperCue fresh[32];
    SDL_AtomicLock(&effectLock);
    unsigned count=superCount;
    memcpy(fresh,superCues,count*sizeof(SuperCue));superCount=0;
    SDL_AtomicUnlock(&effectLock);
    if(stormLive&&now-lastStorm>=3600)stormLive=0;
    for(int j=0;j<48;j++){
        SuperFx *e=supers+j;
        if(e->kind==SW_DESCENT){
            if(now-e->when>=180u||atXY(e->p.x,e->p.y).visibility!=255)e->kind=0;
            continue;
        }
        if(now-e->when>=(e->kind==SW_NUKE?8500u:e->kind==SW_BOLT?850u:3000u))e->kind=0;
    }
    if(!motion){resetSky();return;}
    for(unsigned j=0;j<count;j++){
        SuperCue c=fresh[j];
        if(c.kind==SW_DESCENT){
            WorldPoint p={((float)c.x-c.y)*(30.f/256),((float)c.x+c.y)*(30.f/256),c.z*(RISE/104.f)};
            if(atXY(p.x,p.y).visibility!=255||skyMatches(SW_NUKE,p,now))continue;
            SuperFx *slot=NULL;
            for(int i=0;i<48;i++){
                SuperFx *s=supers+i;
                if(s->kind==SW_DESCENT&&hypotf(s->p.x-p.x,s->p.y-p.y)<8){slot=s;break;}
            }
            if(!slot)slot=supers+superHead++%48;
            *slot=(SuperFx){SW_DESCENT,p,now,0};
            continue;
        }
        WorldPoint p=skyPoint(c.x,c.y,c.z,c.mapX,c.mapY);
        // Never create an impact at an undiscovered map location.
        if((c.kind==SW_NUKE||c.kind==SW_BOLT)&&atXY(p.x,p.y).visibility!=255)continue;
        if(c.kind==SW_NUKE){
            for(int i=0;i<48;i++){
                SuperFx *s=supers+i;
                if(s->kind==SW_DESCENT&&hypotf(s->p.x-p.x,s->p.y-p.y)<66)s->kind=0;
            }
        }
        if(c.kind==SW_CLOUD||c.kind==SW_BOLT){
            // Cloud sprites may be drawn well above the ground.
            LandCell cell=atXY(p.x,p.y);
            if(cell.exists)p.z=cellZ(cell);
            if(!stormLive||hypotf(p.x-stormCenter.x,p.y-stormCenter.y)>760){
                stormLive=1;firstStorm=now;stormCenter=p;
            }
            lastStorm=now;
            if(c.kind==SW_CLOUD)continue;
        }
        if((c.kind==SW_NUKE||c.kind==SW_BOLT)&&skyMatches(c.kind,p,now))continue;
        unsigned seed=(unsigned)c.x*7919u+(unsigned)c.y*104729u+now;
        supers[superHead++%48]=(SuperFx){c.kind,p,now,seed};
    }
}
