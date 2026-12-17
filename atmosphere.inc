// Reproject short-lived marks at the current camera before the mesh pass.
void groundMarks(SDL_Rect dst,const uint8_t *px,int w,int h,int pitch){
    if(flight||!mesh_ready||!motion||!flare)return;
    unsigned now=SDL_GetTicks();
    float k=dst.w/(float)w,s=k*mag;
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(renderer,&old);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    SDL_RenderSetClipRect(renderer,&(SDL_Rect){dst.x,dst.y,(w-168)*k,(h-32)*k});
    for(int j=0;j<4096;j++){
        Mark *m=marks+((markHead-1-j)&4095);
        if(!m->birth)break;
        unsigned age=now-m->birth;if(age>19000)break;
        float x=m->x-sceneX,y=m->y-sceneY;
        if(x<1||y<1||x>=w-169||y>=h-33)continue;
        int c=((const uint16_t*)(px+(int)y*pitch))[(int)x];
        if(!c||((c&31)>(c>>11)+4&&(c&31)>(c>>6&31)))continue;
        x=Xw(x);y=Yw(y);if(x<0||y<0||x>=camW||y>=camH)continue;
        x=dst.x+x*k;y=dst.y+y*k;
        if(m->scorch){
            glow(x,y,m->radius*s*1.45f,0x25190f,196*(1-age/19000.f));
            glow(x,y,m->radius*s*.82f,0x0b0b09,159*(1-age/19000.f));
        }else{
            float f=1-age/(wetness>.6?6700.f:12300.f);if(f<=0)continue;
            float dx=cosf(m->angle)*s*m->radius*.5f,dy=sinf(m->angle)*s*m->radius*.25f;
            float thick=s*m->width*(.56f+.43f*fabsf(sinf(m->angle)));
            segment(x-dx,y-dy,x+dx,y+dy,thick,0x271e12,56*f);
            if(quality){
                segment(x-dx,y-dy-thick*.52f,x+dx,y+dy-thick*.52f,.48f*s,0xc7bda0,34*f);
                segment(x-dx,y-dy,x+dx,y+dy,.52f*s,0x302b1e,29*f);
            }
        }
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
    if(night>.1f)for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        if(a->role==2 && a->model<65){
            glow(dst.x+k*Xw(a->sx),dst.y+k*Yw(a->sy+13),94*s,0xffab59,59*night);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,old);
    SDL_RenderSetClipRect(renderer,NULL);SDL_RenderFlush(renderer);
}
static float fractf1(float x){return x-floorf(x);}
// Mesh-space vent centres. Project each rising wisp, including its drift,
// so the plume stays attached during a camera turn or a change of pitch.
// Wind is sampled at the source in world units. Keep the gust in
// phase with the tree canopy as the camera moves.
static float breeze(WorldPoint p,float t){
    return (1.f+.26f*sinf(t*1.37f+p.x*.018f-p.y*.008f))*(1+.47f*wetness);
}
static void rotorWash(SDL_Rect dst,float k,const Actor *a,float t){
    if(!quality||!motion||a->rotorPower<.28f||a->air<=0)return;
    WorldPoint foot=actorPos(a);
    LandCell base=atXY(foot.x,foot.y);
    float gap=foot.z-cellZ(base);
    float power=a->rotorPower*limit(1-gap/80.f,0,1)*limit(gap*.2f,0,1);
    if(power<.03f||base.visibility!=255||base.span||!base.exists)return;
    int sea=base.material==2;
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    for(int j=0;j<23;j++){
        float f=fractf1(t*1.36f+.618034f*j),theta=j*2.399963f+f*.75f;
        float r=(12+f*26)*a->scale+.23f*gap;
        WorldPoint q={foot.x+r*cosf(theta)-f*5,foot.y+r*sinf(theta),0};
        LandCell land=atXY(q.x,q.y);
        if(!land.exists||land.visibility!=255||land.span||(land.material==2)!=sea)continue;
        q.z=cellZ(land)+f*(sea?1.2f:4.f);
        WorldPoint v=project3(q);
        float scale=k*mag*a->scale/fmaxf(.2f,1-v.z*invDistance);
        glow(dst.x+k*v.x,dst.y+k*v.y,scale*(sea?7+6*f:10+13*f),
             sea?0xd3f4fd:weather==2?0xf4fbfe:0xd1b989,(sea?82:56)*power*(4*f*(1-f)));
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
static void stackVapour(SDL_Rect dst,float k,const Actor *a,float t){
    static const WorldPoint vent[]={
        {-22.4f,21.1f,41.2f},{-1.83f,21.1f,45.2f},
        {-15.6f,-12.3f,43.85f},{18.1f,-7.1f,43.85f},{-3.3f,19.5f,43.85f},
        {-30.65f,10.59f,32},{-30.65f,-10.59f,32},
        {-9.14f,16.54f,40.82f},{-9.14f,-16.54f,44.39f},
        {0,-19,41.5f},{-18,12,41},{18,12,41},
        {-22,-11,47},{-22,1,50},{-22,13,53}
    };
    int plant=a->mesh==304||a->mesh==337;
    int soot=a->mesh>=323&&!plant;
    int first=a->mesh==302?0:a->mesh==304?2:a->mesh==324?5:a->mesh==325?7:a->mesh==337?9:12;
    int end=first+(plant||a->mesh==339?3:2);
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    for(int i=first;i<end;i++){
        WorldPoint q=buildingSocket(a,vent[i].x,vent[i].y,vent[i].z);
        if(atXY(q.x,q.y).visibility!=255)continue;
        for(int j=0;j<12;j++){
            float u=fractf1(.32f*t+j/12.f+.33f*i+(a->id&63)*.03f);
            float wind=sinf(7*u+i+t);
            WorldPoint p=q;
            p.x-=(u*u*28*breeze(q,t)+u*4*wind)*a->scale;
            p.y+=(u*u*9+u*wind)*a->scale;
            p.z+=a->vertical*(u*29+2*u*wind);
            if(atXY(p.x,p.y).visibility!=255)continue;
            WorldPoint v=project3(p);
            float s=k*mag*a->scale/fmaxf(.2f,1-v.z*invDistance);
            float fade=limit(u*12,0,1)*(1-u)*(1-u)*(1-.69f*night);
            fade*=1.f-.67f*a->powerLoss;
            if(quality&&soot&&u>.13f)
                glow(dst.x+v.x*k,dst.y+v.y*k,s*(3+17*u),0x736c67,fade*48);
            glow(dst.x+v.x*k,dst.y+v.y*k,s*(3.5f+13*u),plant?0xe3e8ec:soot?0x403932:0xe6dcc8,(plant?36:soot?76+28*a->workRate:49)*fade);
        }
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
// Both fire and soot start at a model-space seam. Advect them in map space
// before projecting, so wind, parallax and the base of each plume agree.
static void damagePlumes(SDL_Rect dst,float k,const Actor *a,float t,float damage){
    int hall=a->role==2;
    int slot=meshSlot(a);
    if((unsigned)slot>=AU_SLOT_COUNT)return;
    float height=bounds[slot][2]*a->vertical,radius=bounds[slot][0]*a->scale;
    float size=hall?limit(radius/44,.64f,1.54f):.59f;
    WorldPoint base=actorPos(a);
    float seed=((unsigned)a->id>>4&255)*.02454f;
    int n=hall?3:1;
    for(int f=0;f<n;f++){
        float heat=limit((damage-.23f*f)*1.6f,0,1);
        if(heat<=0)break;
        float phase=seed+2.39996f*f;
        WorldPoint seat=base;
        float offset=radius*(hall?.41f:.29f);
        seat.x+=offset*cosf(phase);seat.y+=offset*sinf(phase);
        seat.z+=height*(hall?.42f+.085f*f:.62f);
        if(atXY(seat.x,seat.y).visibility!=255)continue;
        // Distinct particles lift in the thermal column before drifting
        // downwind. Draw a hot core and halo, clipped to visible cells.
        if(quality&&heat>.16f&&motion){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
            for(int j=0;j<(hall?7:3);j++){
                float age=fractf1(t*(.78f+.068f*j)+.618f*j+phase);
                float yaw=j*2.4f+phase+age*3;
                WorldPoint p=seat;
                p.z+=size*age*(48+13*cosf(yaw)-17*age);
                p.x+=size*age*(8*cosf(yaw)-23*age*breeze(seat,t));
                p.y+=size*age*(8*sinf(yaw)+9*age);
                if(atXY(p.x,p.y).visibility!=255)continue;
                WorldPoint v=project3(p);
                float sc=k*mag*size/fmaxf(.2f,1-v.z*invDistance);
                float alpha=heat*(1-age)*(1-.86f*wetness);
                glow(dst.x+v.x*k,dst.y+v.y*k,fmaxf(1.4f,sc*1.6f),0xffad51,222*alpha);
                glow(dst.x+v.x*k,dst.y+v.y*k,sc*3.4f,0xff571c,74*alpha);
            }
        }
        for(int pass=0;pass<2;pass++){
            int nPuffs=pass?9:6;
            SDL_SetTextureBlendMode(flare,pass?SDL_BLENDMODE_BLEND:SDL_BLENDMODE_ADD);
            for(int j=0;j<nPuffs;j++){
                float u=fractf1(t*(pass?.41f:1.54f)+phase+j/(float)nPuffs);
                float rise=pass?u:heat*u*(.40f+.08f*sinf(t*12+phase)-.12f*wetness);
                WorldPoint p=seat;
                p.z+=size*rise*59;
                p.x+=size*(3*sinf(8*u+phase)*u-28*rise*rise*breeze(seat,t));
                p.y+=size*(4*cosf(6*u+phase)*u+10*rise*rise);
                if(atXY(p.x,p.y).visibility!=255)continue;
                WorldPoint v=project3(p);
                float sc=k*mag*size/fmaxf(.2f,1-v.z*invDistance);
                unsigned color=pass?0x29231e:j&1?0xff6319:0xffbf4b;
                float alpha=(1-u)*(1-u)*heat*(pass?141:214)*(1-.28f*wetness);
                if(pass&&wetness>.03f)
                    glow(dst.x+v.x*k,dst.y+v.y*k,sc*(10+24*u),0xc2ccd3,wetness*alpha*.35f);
                glow(dst.x+v.x*k,dst.y+v.y*k,sc*(pass?8+19*u:4+10*heat),color,alpha);
            }
        }
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
    }
}
static void vapour(SDL_Rect dst,float k,unsigned now){
    if(!mesh_ready||!flare)return;
    float t=(now%3600000)*.001f,s=k*mag;
    for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        int structure=a->role==2;
        if(flight&&a->submitted&&(a->model==21||a->model==22))rotorWash(dst,k,a,t);
        if(a->role!=0&&!structure)continue;
        if(flight&&(!a->submitted||(structure&&a->build<.95f)))continue;
        float x=Xw(a->sx),y=Yw(a->sy);
        if(flight){
            WorldPoint q=project3(actorPos(a));
            x=q.x;y=q.y;s=k*mag/fmaxf(.2f,1-invDistance*q.z);
        }
        if(x<-120||x>camW+168*cinematic+120||y<-15||y>camH+32*cinematic+120)continue;
        x=dst.x+x*k;y=dst.y+y*k;
        float damage=limit(1.02f-1.68f*a->health,0,1);
        int plant=structure&&a->model>=53&&a->model<=55;
        float sourceY=y-s*(structure?46.f:10.f);
        if(flight){
            WorldPoint q=actorPos(a);q.z+=a->vertical*(structure?46.f:10.f);
            sourceY=dst.y+project3(q).y*k;
        }
        if(flight&&structure&&(a->mesh==302||a->mesh==304||a->mesh==324||a->mesh==325||
                               a->mesh==337||a->mesh==339)&&damage<.04f){
            if(motion)stackVapour(dst,k,a,t);
            plant=0;
        }else if(!flight && structure && a->model==57 && motion && damage<.04){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
            for(int stack=0;stack<2;stack++){
                float px=x+(-38+stack*18)*.707107f*s*a->scale;
                float py=y+(2+stack*18)*.353553f*s*a->scale-43.9f*s*a->vertical;
                if(flight){
                    WorldPoint q=actorPos(a);
                    q.x+=(-38+stack*18)*.707107f*a->scale;
                    q.y+=(2+stack*18)*.707107f*a->scale;
                    q.z+=43.9f*a->vertical;q=project3(q);
                    px=dst.x+q.x*k;py=dst.y+q.y*k;
                }
                for(int n=0;n<14;n++){
                    float r=fractf1(.249f*t+n/14.f+.33f*stack);
                    float z=s*a->scale,wind=sinf(7*r+stack+t);
                    glow(px-z*(r*30+wind*1.36f),py-z*r*(13+4*wind),
                        z*(3.9f+14*r),0xefe4cf,(1-r)*(1-r)*28*(1-.69f*night));
                }
            }
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
        }
        if(flight&&motion&&damage>.04f){
            damagePlumes(dst,k,a,t,damage);
        }else if(damage>.04||plant){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
            for(int p=0;p<10;p++){
                float r=fractf1(t*.41f+p*.1f+(a->id&127)*.154f);
                float size=(structure?1.62f:1.f)*s;
                float intensity=(1-r)*(1-r);
                glow(x+size*(r*17+2.3f*sinf(9*r+t*2)),sourceY-size*32*r,
                    size*(7+16*r),damage>.04?0x1c1a19:0xdee4e5,
                    (damage>.04?162*damage:52)*intensity);
            }
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
            if(!flight&&damage>.35)glow(x,sourceY,16*s,0xff7527,(150+54*sinf(t*16))*damage);
        }
        if(a->pulse>.0)glow(x,sourceY,s*30,0xff9641,172*a->pulse);
    }
}
static void precipitation(SDL_Rect dst,float k,unsigned now){
    if(!weather||!mesh_ready)return;
    int snow=weather==2,n=snow?510:820;
    if(!quality)n=n/2;
    float t=(now%180000)*.001f;
    for(int i=1;i<=n;i++){
        float d=.41f+.62f*fractf1(i*.75487767f);
        float y=fractf1(i*.41421356f+d*t*(snow?.093f:.82f));
        float gust=.011f*sinf(1.37f*t+3.6f*y);
        float x=fractf1(i*.618034f+d*gust-d*t*(snow?.021f:.089f)+(snow?.021f*sinf(i+t*d*1.7f):0));
        x=dst.x+k*(camW+168*cinematic)*x;y=dst.y+k*(camH+32*cinematic)*y;
        if(snow){
            float size=k*d*d*1.7f+.7f;
            glow(x,y,size*1.76f,0xe9f5ff,132*d);
            box(x,y,ceilf(size*.66f),ceilf(size*.66f),0xe5f2ff,142*d);
        }else{
            float r=(4+11*d)*k;
            segment(x,y,x-r*(.177f-1.68f*gust),y+r,fmaxf(.75f,k*.54f*d),0xc3d7eb,(23+65*d)*wetness);
        }
    }
}
static void settingsHint(SDL_Rect dst,float k,unsigned now){
    int ms=(int)(modeUntil-now);if(ms<=0||!mesh_ready||!modeUntil)return;
    const char *detail=!quality?"Economy":balanced?"Balanced":"High";
    char text[96];
    snprintf(text,sizeof text,"%.2fx    %s    %s    %s    %s",goal,
        lighting==1?"Dusk":lighting==2?"Night":"Day",weather==1?"Rain":weather==2?"Snow":"Clear",
        detail,ambience?"Ambience on":"Ambience off");
    if(flight)snprintf(text,sizeof text,"%s %.2fx  Turn %+.0f Tilt %.0f  %s  %s",
        perspective?"Lens":"3D",goal,remainderf(yawTarget,360),tiltTarget,
        follow?"Tracking":"Free",detail);
    if(flight&&lensStatus&&(int)(lensStatus-now)>0)SDL_strlcpy(text,lensMessage,sizeof text);
    else if(flight&&waiting.button)snprintf(text,sizeof text,"Acquiring target...");
    else if(flight&&beyondUntil&&(int)(beyondUntil-now)>0)
        snprintf(text,sizeof text,"%s",requestedAt&&now-requestedAt<1800?
            "Target out of reach   Hover, then retry":
            "Outside command area   Move map or Ctrl+0");
    int x=dst.x+13*k,y=dst.y+16*k,a=limit(ms*1.6f,0,255);
    box(x,y,(balanced&&quality?385:349)*k,28*k,0x07131e,a*.9f);box(x,y,2*k,28*k,0x79c9ed,a);
    label(text,MONO,12*k,x+10*k,y+14*k,0,0xe6f4ff,a);
}
