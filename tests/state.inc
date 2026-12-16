// Test-only observation, on the simulation thread. Stable identifiers only.
// Never include allocation addresses, timing, camera coordinates or pixels.
static void auditClick(int x,int y){
    int w=0,h=0;SDL_Window *window=SDL_GetWindowFromID(1);
    if(!window)exit(6);
    SDL_GetWindowSize(window,&w,&h);
    if(!w||!h||w*9!=h*16||x<1||x>=1111||y<1||y>=687)exit(6);
    SDL_Event e={0};e.type=SDL_MOUSEMOTION;
    e.motion.x=(2*x+1)*w/2560;e.motion.y=(2*y+1)*h/1440;
    SDL_PushEvent(&e);
    e.button.x=e.motion.x;e.button.y=e.motion.y;e.button.button=1;
    e.type=SDL_MOUSEBUTTONDOWN;SDL_PushEvent(&e);
    e.type=SDL_MOUSEBUTTONUP;SDL_PushEvent(&e);
}
static void auditFrame(void){
    static FILE *out;
    const char *name=getenv("AURORA_AUDIT");
    if(!name)return;
    static unsigned first;
    if(!first)first=tick;
    unsigned step=tick-first+1;
    int skirmish=!!getenv("AURORA_SKIRMISH_AUDIT");
    static unsigned last;
    if(!last){
        const char *ticks=getenv("AURORA_AUDIT_TICKS");
        last=ticks?(unsigned)strtoul(ticks,NULL,10):240;
        if(last<240||last>18000||last%30){fprintf(stderr,"[audit] invalid duration\n");exit(4);}
    }
    if(step>last)return;
    if(!out){
        out=fopen(name,"w");
        if(!out){perror(name);exit(4);}
    }
    // Inputs are relative to the loaded frame. A mid-game save does not
    // start at tick one. No state or clock writes are used to line up runs.
    if(skirmish&&step==46){
        unsigned units=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
        unsigned tac=MEM32(TACTICAL_INSTANCE);
        int found=0;
        for(unsigned i=0;units&&i<n&&n<65536;i++){
            unsigned o=MEM32(units+i*4);
            if(!o||MEM32(o)!=VT_UNIT||MEM32(o+TECHNO_OWNER)!=MEM32(CURRENT_PLAYER))continue;
            unsigned type=MEM32(o+UNIT_TYPE);
            if(!type||!strstr((char *)hle_ptr(type+TYPE_ID),"MCV"))continue;
            int x=MEM32(o+OBJ_LOCATION),y=MEM32(o+OBJ_LOCATION+4),z=MEM32(o+OBJ_LOCATION+8);
            int u=556+(x-y)*30/256-(int)MEM32(tac+0xd64);
            int v=344+(x+y)*15/256-z*15/104-(int)MEM32(tac+0xd68)-9;
            fprintf(stderr,"[audit-input] %u click %d %d\n",step,u,v);
            auditClick(u,v);found=1;break;
        }
        if(!found)exit(6);
    }
    if(skirmish&&step==188){
        fprintf(stderr,"[audit-input] %u click 555 340\n",step);
        auditClick(555,340);
    }
    if(skirmish?(step==15||step==76||step==153):(step==36||step==86||step==90)){
        SDL_Event ev={0};ev.type=SDL_KEYDOWN;
        int key=skirmish?(step==15?SDL_SCANCODE_H:step==76?SDL_SCANCODE_D:SDL_SCANCODE_P):
                           (step==36?SDL_SCANCODE_H:SDL_SCANCODE_P);
        ev.key.keysym.scancode=key;
        SDL_PushEvent(&ev);ev.type=SDL_KEYUP;SDL_PushEvent(&ev);
        fprintf(stderr,"[audit-input] %u %s\n",step,SDL_GetScancodeName(key));
    }
    if(step!=1&&step%30)return;
    unsigned houses=MEM32(HOUSE_ARRAY+DVC_ITEMS),hn=MEM32(HOUSE_ARRAY+DVC_COUNT);
    unsigned units=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
    if(!houses||hn>512||!units||n>65536)exit(4);
    fprintf(out,"Frame %u %u %u\n",step,hn,n);
    for(unsigned i=0;i<hn;i++){
        unsigned h=MEM32(houses+i*4);
        if(!h)continue;
        fprintf(out,"House %u %u %u %u %u\n",MEM32(h+HOUSE_INDEX),MEM32(h+HOUSE_BALANCE),
            MEM32(h+HOUSE_POWER_OUT),MEM32(h+HOUSE_POWER_DRAIN),MEM8(h+HOUSE_DEFEATED));
    }
    for(unsigned i=0;i<n;i++){
        unsigned o=MEM32(units+i*4),type;
        if(!o)continue;
        switch(MEM32(o)){
            case VT_UNIT:type=MEM32(o+UNIT_TYPE);break;
            case VT_INFANTRY:type=MEM32(o+INFANTRY_TYPE);break;
            case VT_BUILDING:type=MEM32(o+BUILDING_TYPE);break;
            case VT_AIRCRAFT:type=MEM32(o+AIRCRAFT_TYPE);break;
            default:continue;
        }
        if(!type)continue;
        unsigned h=MEM32(o+TECHNO_OWNER);
        fprintf(out,"%u %.24s %u %d %d %d %d %d %d %d %d %d\n",i,(char*)hle_ptr(type+TYPE_ID),
            h?MEM32(h+HOUSE_INDEX):~0u,MEM32(o+OBJ_LOCATION),MEM32(o+OBJ_LOCATION+4),MEM32(o+OBJ_LOCATION+8),
            MEM32(o+OBJ_HEALTH),MEM8(o+OBJ_IS_ALIVE),MEM8(o+OBJ_IS_ON_MAP),MEM8(o+OBJ_IN_LIMBO),
            MEM32(o+MISSION_CURRENT),MEM8(o+OBJ_IS_SELECTED));
    }
    if(fflush(out)||ferror(out))exit(4);
    fprintf(stderr,"[audit] frame %u renderer %d, objects %u, tick %u\n",step,enabled,n,tick);
    if(step==last){fclose(out);exit(0);}
}
