// QA only. Exercise the renderer through the same animation name queue as
// a captured sprite without triggering a gameplay action in the simulation.
// Paint a fixture into the private renderer snapshot only. No writes to
// game cells. Freeze its map position across rotation and the next reset.
static SDL_atomic_t testGlow,testU,testV;
static void testRadiationPatch(LandPatch *p){
    int level=SDL_AtomicGet(&testGlow);
    if(!level)return;
    int u=SDL_AtomicGet(&testU),v=SDL_AtomicGet(&testV);
    for(int i=0;i<SIDE*SIDE;i++){
        if(p->data[i].visibility!=255)continue;
        int dx=p->x+i%SIDE-u,dy=p->y+i/SIDE-v;
        double a=level*(1.-sqrt(dx*dx+dy*dy)/5.);
        p->radiation[i]=radiationByte(a,500);
    }
}
void testSky(const char *cmd){
    if(!strncmp(cmd,"skyRad",6)){
        if(!strcmp(cmd,"skyRadStart")){
            if(radiationByte(-1,500)||radiationByte(0,500)||radiationByte(1,0)||
               radiationByte(700,500)!=255||radiationByte(250,500)!=128)exit(17);
            WorldPoint p=nativePoint(camW/2,camH/2+65);
            SDL_AtomicSet(&testU,(int)floorf((p.x+p.y)/60));
            SDL_AtomicSet(&testV,(int)floorf((p.y-p.x)/60));
            SDL_AtomicSet(&testGlow,500);
        }else if(!strcmp(cmd,"skyRadLow"))SDL_AtomicSet(&testGlow,55);
        else if(!strcmp(cmd,"skyRadEnd"))SDL_AtomicSet(&testGlow,0);
        else if(!strcmp(cmd,"skyRadCheck")){
            fprintf(stderr,"[sky] glowing cells %d\n",radiating);
            if((radiating>0)!=(SDL_AtomicGet(&testGlow)>0))exit(17);
        }else exit(17);
        return;
    }
    if(!strcmp(cmd,"skyReset")){
        resetCombat();resetSky();return;
    }
    if(!strncmp(cmd,"skyCheck",8)){
        int n=0,b=0,d=0;
        for(int i=0;i<48;i++){
            n+=supers[i].kind==SW_NUKE;
            b+=supers[i].kind==SW_BOLT;
            d+=supers[i].kind==SW_DESCENT;
        }
        int clear=!strcmp(cmd,"skyCheckClear");
        int ok=clear?!skyDrawn&&!stormLive&&!n&&!b:
            skyDrawn&&(!strcmp(cmd,"skyCheckBurst")?(n==1&&!b):(stormLive&&b==1&&!n));
        fprintf(stderr,"[sky] %s burst=%d bolt=%d storm=%d drawn=%d\n",cmd,n,b,stormLive,skyDrawn);
        if(!ok||d)exit(17);
        return;
    }
    static FxStamp s;
    static unsigned next=0xf0000000u;
    s.frame=tick;s.mapX=sceneX;s.mapY=sceneY;
    s.x=camW/2;s.y=camH/2+65;
    WorldPoint point=nativePoint(s.x,s.y);
    s.z=lroundf(point.z*104.f/RISE);
    if(!strncmp(cmd,"skyFall",7)){
        if(!descentSprite("GIANTNUKEDOWN")||!descentSprite("NukeDown")||
           descentSprite("GiantNukeUp")||descentSprite("projectile"))exit(17);
        int u=lroundf((point.x+point.y)*(256.f/60));
        int v=lroundf((point.y-point.x)*(256.f/60));
        int height=!strcmp(cmd,"skyFallHigh")?236:104;
        // Two draws of the same object must yield only the latest pose.
        noteDescent(u,v,s.z+1800);
        noteDescent(u,v,s.z+lroundf(height*104.f/RISE));
        return;
    }
    const char *burst[]={"NUKEBALL","NUKEANIM",NULL};
    const char *sky[]={"WCCLOUD1","WCCLOUD2","WCCLOUD3",NULL};
    const char *bolt[]={"WCLBOLT2","EXPLOLB",NULL};
    const char **names=!strcmp(cmd,"skyBurst")?burst:!strcmp(cmd,"skyCloud")?sky:bolt;
    for(int i=0;names[i];i++){
        s.id=next+=1024;strcpy(s.name,names[i]);
        noteSuper(&s);noteSuper(&s);
    }
}
