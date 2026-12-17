#include "console.inc"
#include "commands.inc"
#include "guidance.inc"
static int dragAnchorX,dragAnchorY,dragAnchor;
/* Extra motion lives in projected map coordinates, not screen space. No game
 * randomness or enemy object lists drive these effects. The only emitters are
 * silhouettes matched by the final framebuffer against visible voxel records. */
typedef struct {float x,y,vx,vy,r; unsigned start,life;int sea;} Wake;
static Wake wakes[512];
static int wp,old_count,lastX,lastY;
static Visible old[MAX_VIS];
static uint32_t lastTick,changed;
static int pointerSeen,refreshAfterComparison;
static int group,downX,downY,drag,dragButton,clickX,clickY,clickButton;
static unsigned clicked;
static unsigned rnd=528149;
static float ran(void){rnd=rnd*1664525u+1013904223u;return (rnd>>8)/16777216.f;}
#include "atmosphere.inc"
#include "show-fx.inc"
#include "sound.inc"
#include "order-ink.inc"
void battle_clear(void){
    stopSound();
    sceneReset();
    memset(blasts,0,sizeof blasts);blastHead=0;
    referenceView=0;pointerSeen=refreshAfterComparison=0;
    vehicle_count=old_count=drag=group=tab=pressed=0;
    clicked=lastTick=0;
    memset(wakes,0,sizeof wakes);
}
void battle_mouse(const SDL_Event *e,int x,int y,SDL_Rect dst){
    if(referenceView)refreshAfterComparison=1;
    pointerSeen=1;pointerX=x;pointerY=y;if(e->type==SDL_MOUSEBUTTONDOWN)pressed=1;if(e->type==SDL_MOUSEBUTTONUP)pressed=0;
    if(e->type==SDL_MOUSEBUTTONDOWN){
        dragAnchor=0;
        if(flight&&dst.w&&dst.h&&e->button.button==SDL_BUTTON_LEFT){
            float px=(x-dst.x+.5f)*(camW+168)/dst.w,py=(y-dst.y+.5f)*(camH+32)/dst.h;
            if(px>=0&&px<camW&&py>=0&&py<camH&&toNative(px,py,&dragAnchorX,&dragAnchorY)){
                dragAnchorX+=sceneX;dragAnchorY+=sceneY;dragAnchor=1;
            }
        }
        downX=x;downY=y;drag=1;dragButton=e->button.button;
        if(zoom>0 && over(25,196,118.8,27) && e->button.button==SDL_BUTTON_LEFT)
            tab=(int)(((x-ox)/zoom-25)/29.7f);
        if(tab<0||tab>3)tab=0;
    }
    if(e->type!=SDL_MOUSEBUTTONUP||!drag)return;
    drag=0;
    if(abs(x-downX)+abs(y-downY)>7||!SDL_PointInRect(&(SDL_Point){x,y},&dst))return;
    clicked=SDL_GetTicks();clickX=x;clickY=y;clickButton=e->button.button;
}
// A stationary physical pointer can cross a unit when the lens moves.
// Refresh the normal hover event only. Never generate a press, drag,
// keyboard input or order. A real pending mouse event takes priority.
void refreshPointer(SDL_Window *win,SDL_Rect dst){
    static float turn,pitch=30,zoomLevel=1,dx,dy,dist;
    static unsigned last;
    static int dirty;
    if(!flight||!enabled||referenceView||!pickReady||cinematic||!pointerSeen)return;
    if(refreshAfterComparison){dirty=1;refreshAfterComparison=0;}
    if(fabsf(turn-yaw)>.01f||fabsf(pitch-tilt)>.01f||fabsf(zoomLevel-mag)>.0005f||
        fabsf(dx-shiftX)>.1f||fabsf(dy-shiftY)>.1f||dist!=invDistance){
        turn=yaw;pitch=tilt;zoomLevel=mag;dx=shiftX;dy=shiftY;dist=invDistance;
        dirty=1;
    }
    if(!dirty||drag||pressed||pan||SDL_GetTicks()-last<32||
       SDL_HasEvents(SDL_MOUSEMOTION,SDL_MOUSEBUTTONUP))return;
    dirty=0;
    int x=pointerX-dst.x,y=pointerY-dst.y;
    if(x<0||y<0||x>=dst.w*camW/(camW+168)||y>=dst.h*camH/(camH+32))return;
    int pw,ph,ww,wh;
    SDL_GetWindowSize(win,&ww,&wh);SDL_GetRendererOutputSize(renderer,&pw,&ph);
    if(!ww||!wh||!pw||!ph)return;
    SDL_Event e={0};e.type=SDL_MOUSEMOTION;e.motion.windowID=SDL_GetWindowID(win);
    e.motion.x=(pointerX*ww+pw-1)/pw;e.motion.y=(pointerY*wh+ph-1)/ph;
    SDL_PushEvent(&e);last=SDL_GetTicks();
#ifdef AU_TEST
    fprintf(stderr,"[repoint] %d,%d\n",pointerX,pointerY);
#endif
}
static void wake_update(const uint8_t *px,int pitch,int w,int h,unsigned now){
    if(tick==lastTick)return;
    unsigned step=tick-lastTick;
    if(step<=6 && abs(mapX-lastX)+abs(mapY-lastY)<120){
        unsigned char used[MAX_VIS]={0};
        for(int a=0;a<vehicle_count;a++){
            Visible v=vehicles[a];
            int near=-1,dist=26*26,dx=0,dy=0;
            for(int b=0;b<old_count;b++){
                int x=v.x-old[b].x+mapX-lastX,y=v.y-old[b].y+mapY-lastY;
                int d=x*x+y*y;
                if(!used[b]&&d<dist&&abs(old[b].w-v.w)<15)near=b,dist=d,dx=x,dy=y;
            }
            if(near<0)continue;
            used[near]=1;
            if(dist<3||dist>(int)(step*step)*165||ran()>.32f)continue;
            float speed=sqrtf(dist),x=v.x-dx/speed*v.w*.34,y=v.y-dy/speed*v.w*.18;
            if(x<2||x>w-172||y<2||y>h-35)continue;
            unsigned c=((const uint16_t*)(px+(int)y*pitch))[(int)x];
            int sea=(c&31)>(c>>11)+6;
            if(!c)continue;
            for(int s=-1;s<=1;s+=2){
                float z=ran();
                wakes[wp++%512]=(Wake){x+mapX+s*dy/speed*7,y+mapY-s*dx/speed*4,(ran()-.5)*14-dx,-5-z*9-dy,6+z*7,now,290+200*z,sea};
            }
        }
    }
    lastX=mapX;lastY=mapY;lastTick=tick;
    old_count=vehicle_count;memcpy(old,vehicles,sizeof(Visible)*old_count);
}
static void click_mark(float k,unsigned now){
    if(!clicked||now-clicked>335||!motion)return;
    float t=(now-clicked)/335.f,rad=k*(9+19*sqrtf(t));
    unsigned color=clickButton==1?0xc1ffec:0xe5ccff;
    for(int i=0;i<32;i++){
        if(i%8>=6)continue;
        float a=i*.19635,b=a+.19635;
        segment(clickX+rad*cosf(a),clickY+.58*rad*sinf(a),clickX+rad*cosf(b),clickY+.58*rad*sinf(b),1+k,color,225*(1.-t));
    }
}
static void instruments(SDL_Rect dst,int w,int h,float k,unsigned now){
    if(w<840||h<500||k<.69)return;
    int x=dst.x+roundf(368*k),y=dst.y+dst.h-roundf(31*k),len=roundf((w-572)*k),mid=y+15*k;
    int right=x+len;
    const CommandColors *style=&commandColors[displayed.side];
    box(x,y,len,30*k,style->dark,255);
    box(x,y,len,1,style->line,220);
    box(x,y+1,3*k,28*k,style->bright,240);
    char text[64];
    if(maxhp && selected){
        snprintf(text,sizeof text,"%d selected",selected);
        if(selected==1)for(int i=0;i<live_count;i++)if(live[i].localSelection&&live[i].role!=4){
            snprintf(text,sizeof text,"%s",unitTitle(live+i));break;
        }
        labelFit(100*k,text,BOLD,14*k,x+12*k,mid,0,0xeef7ff,255);
        float health=fminf(1,(float)hp/maxhp);
        unsigned col=health>.5?0x75ebc3:health>.25?0xffc275:0xff6e67;
        box(x+118*k,mid-2*k,82*k,5*k,0x33475b,255);
        box(x+118*k,mid-2*k,82*k*health,5*k,col,255);
        if(len>690*k|| (len>475*k && len<=560*k)){
            snprintf(text,sizeof text,"%d / %d",hp,maxhp);
            label(text,MONO,14*k,x+212*k,mid,0,0xd6e2f4,255);
        }
    }else label("Base overview",BOLD,14*k,x+14*k,mid,0,0xc6d5eb,255);
    if(len>345*k||!selected){
        unsigned col=generated<drain?0xff8c71:0xffcf7e;
        snprintf(text,sizeof text,"%d / %d",drain,generated);
        label(text,MONO,15*k,right-12*k,mid,2,col,255);
        if(len>470*k||!selected)label(generated<drain?"Low power":"Power",BOLD,12*k,right-109*k,mid,2,generated<drain?0xff9874:style->muted,255);
        if(generated>0)box(right-96*k,y+26*k,83*k*fminf(1,(float)drain/generated),2*k,col,220);
    }
    // Camera: turn, tilt, zoom, reset. Holding a button repeats it.
    memset(camButton,0,sizeof camButton);
    if(len>590*k){
        float side=24*k,gap=3*k,bx=right-176*k-CAM_COUNT*(side+gap),by=y+3*k;
        if(camHeld>=0&&now>=camNext&&camHeld!=CAM_RESET){camAct(camHeld);camNext=now+90;}
        for(int n=0;n<CAM_COUNT;n++){
            int usable=flight||n==CAM_OUT||n==CAM_IN||n==CAM_RESET;
            SDL_Rect r={bx+n*(side+gap),by,side,side};
            if(usable)camButton[n]=r;
            SDL_Point p={pointerX,pointerY};
            int hot=usable&&SDL_PointInRect(&p,&r),down=camHeld==n;
            consolePlate(r.x,r.y,r.w,r.h,0,down?style->bright:hot?style->lift:style->base,
                         hot?style->bright:style->line,style->bright);
            unsigned ink=!usable?style->line:down?style->dark:hot?0xffffff:style->bright;
            if(hot){
                static const char *const hints[]={"Rotate left","Rotate right","Lower angle","Raise angle",
                                                   "Zoom out","Zoom in","Reset camera"};
                int cy=r.y-17*k;
                box(r.x-40*k,cy-11*k,104*k,22*k,style->dark,238);
                box(r.x-40*k,cy+10*k,104*k,k,style->bright,255);
                label(hints[n],BOLD,12*k,r.x+12*k,cy,1,0xffffff,255);
            }
            float cx=r.x+r.w*.5f,cy=r.y+r.h*.5f,u=side*.26f,wt=fmaxf(1,1.6f*k);
            if(n==CAM_LEFT||n==CAM_RIGHT){
                float d=n==CAM_LEFT?-1:1;
                for(int i=0;i<7;i++){
                    float a=-2.5f+i*.42f,b=a+.42f;
                    segment(cx+d*u*cosf(a),cy+u*sinf(a),cx+d*u*cosf(b),cy+u*sinf(b),wt,ink,255);
                }
                float ex=cx+d*u*cosf(.44f),ey=cy+u*sinf(.44f);
                segment(ex,ey,ex-d*u*.75f,ey-u*.1f,wt,ink,255);segment(ex,ey,ex+d*u*.1f,ey-u*.8f,wt,ink,255);
            }else if(n==CAM_LOWER||n==CAM_RAISE){
                float d=n==CAM_RAISE?-1:1;
                for(int i=0;i<2;i++){
                    float oy=cy+d*(i*u*.8f-u*.5f);
                    segment(cx-u,oy,cx,oy+d*u*.7f,wt,ink,255);segment(cx+u,oy,cx,oy+d*u*.7f,wt,ink,255);
                }
            }else if(n==CAM_OUT||n==CAM_IN){
                segment(cx-u,cy,cx+u,cy,wt*1.3f,ink,255);
                if(n==CAM_IN)segment(cx,cy-u,cx,cy+u,wt*1.3f,ink,255);
            }else{
                segment(cx-u,cy,cx,cy-u,wt,ink,255);segment(cx,cy-u,cx+u,cy,wt,ink,255);
                segment(cx+u,cy,cx,cy+u,wt,ink,255);segment(cx,cy+u,cx-u,cy,wt,ink,255);
                box(cx-wt,cy-wt,2*wt,2*wt,ink,255);
            }
        }
    }
    if(group!=selected){group=selected;changed=now;}
    if(motion && now-changed<380)box(x,y,len,29*k,style->bright,40*(1-(now-changed)/380.f));
}
// The game paints the result into the playfield itself, after its sprites.
// Preserve the localized message above the replacement models and weather.
static void resultOverlay(SDL_Rect dst,const uint8_t *px,int w,int h,int pitch,float k){
    enum { bw=436, bh=112 };
    int x=(w-168-bw)/2, y=(h-32-bh)/2;
    if(x<0||y<0)return;
    const uint8_t *src=px+y*pitch+2*x;
    const uint16_t *rim=(const uint16_t*)(src+3*pitch);
    const uint16_t *upper=(const uint16_t*)(src+6*pitch);
    const uint16_t *lower=(const uint16_t*)(src+(bh-5)*pitch);
    // Require the highlight and both inset black rules across the frame.
    // Allow the cursor or a partial copy to obscure a few samples.
    int hits=0;
    for(int i=18;i<bw-16;i+=26)
        if(((rim[i]>>5)&63)>=38 && !upper[i] && !lower[i])hits++;
    if(hits<13)return;
    static SDL_Texture *banner;
    if(!banner){
        banner=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,bw,bh);
        if(!banner)return;
        SDL_SetTextureScaleMode(banner,SDL_ScaleModeLinear);
    }
    if(SDL_UpdateTexture(banner,NULL,src,pitch)<0)return;
    SDL_FRect to={dst.x+k*Xw(x),dst.y+k*Yw(y),k*mag*bw,k*mag*bh};
    SDL_RenderCopyF(renderer,banner,NULL,&to);
}
void battle_draw(SDL_Rect dst,const uint8_t* px,int w,int h,int pitch,int bpp){
    if(w<640||h<480||bpp!=16)return;
    float k=dst.w/(float)w;
    unsigned now=SDL_GetTicks();
#ifdef AU_TEST
    unsigned beforeBars=now,afterBars=now,afterOrders=now;
#endif
    SDL_Rect field={dst.x,dst.y,(w-168)*k,(h-32)*k};
    SDL_RenderSetClipRect(renderer,&field);
    SDL_AtomicLock(&queueLock);displayed=queueState;SDL_AtomicUnlock(&queueLock);
    if(flight){
        if(cinematic)SDL_RenderSetClipRect(renderer,&dst);
        combatDraw(dst,k,px,pitch,now);
        if(motion&&flare){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
            vapour(dst,k,now);precipitation(dst,k,now);
        }
        if(!cinematic){rangeGuide(dst,k);coveredTroops(dst,k);}
        if(!cinematic&&drag&&dragButton==SDL_BUTTON_LEFT&&abs(pointerX-downX)+abs(pointerY-downY)>7){
            int x0=(downX-dst.x)/k,y0=(downY-dst.y)/k;
            int x1=(pointerX-dst.x)/k,y1=(pointerY-dst.y)/k;
            if(x0>=0&&x0<camW&&y0>=0&&y0<camH){
                if(dragAnchor){x0=dragAnchorX-sceneX;y0=dragAnchorY-sceneY;}
                else mapPointer(&x0,&y0,0);
                mapPointer(&x1,&y1,0);
                SDL_Vertex corners[4];
                unsigned accent=commandColors[displayed.side].bright;
                if(!mouseUI.n)dragPreview(dst,k,x0,y0,x1,y1,accent);
                SDL_Color fill={accent>>16,(accent>>8)&255,accent&255,28};
                for(int i=0;i<4;i++){
                    WorldPoint q=project3(nativePoint((i==1||i==2)?x1:x0,(i==2||i==3)?y1:y0));
                    corners[i]=(SDL_Vertex){{dst.x+q.x*k,dst.y+q.y*k},fill,{0,0}};
                }
                SDL_RenderGeometry(renderer,NULL,corners,4,(int[]){0,1,2,2,3,0},6);
                for(int i=0;i<4;i++){
                    SDL_FPoint a=corners[i].position,b=corners[(i+1)%4].position;
                    segment(a.x,a.y,b.x,b.y,2.5f*k,0x05161d,132);
                    segment(a.x,a.y,b.x,b.y,k,accent,245);
                }
            }
        }
#ifdef AU_TEST
        beforeBars=SDL_GetTicks();
#endif
        groupMeters(!cinematic&&(live_count>=16||mouseUI.rally.building));
        if(!cinematic)rallyInk(dst,k);
        int meters=cinematic?0:startMeters(field);
        for(int j=0;j<meters;j++)selectionArcs(live+meterOrder[j].index,dst,k);
        for(int j=0;j<meters;j++){
            Actor *a=live+meterOrder[j].index;
            Stamp tag;
            int building=a->role==2;
            int local=building&&mouseUI.player&&(unsigned)a->owner==mouseUI.player;
            int inspecting=building&&(a->selected||member(a->id)||
                             (!mouseUI.n&&!pan&&!drag&&hoveredModel==a->id));
            // Only show other players' meters when the game supplied one.
            // The primary and power labels are independent native passes.
            if(building){
                if(local||readStamp(&tag,a->id,0)){
                    int named=readStamp(&tag,a->id,1);
                    actorMeter(a,dst,k,inspecting||!local,named?&tag:NULL);
                }else if(readStamp(&tag,a->id,1)){
                    WorldPoint pos=project3(actorPos(a));
                    paintStamp(&tag,dst.x+k*pos.x,dst.y+k*pos.y,k);
                }
            }else if(a->capacity&&(a->localSelection||member(a->id))){
                actorMeter(a,dst,k,0,NULL);
            }else if(readStamp(&tag,a->id,0)){
                // Only replace a plain health strip. Rank, passenger and
                // other status glyphs must travel with the native stamp.
                if((a->role==0||a->role==3)&&a->localSelection&&tag.n){
                    int top=tag.ink[0].dy,bottom=top;
                    for(int i=1;i<tag.n;i++){
                        if(tag.ink[i].dy<top)top=tag.ink[i].dy;
                        if(tag.ink[i].dy>bottom)bottom=tag.ink[i].dy;
                    }
                    if(bottom-top<7){
                        actorMeter(a,dst,k,selected==1&&meterUnits==1,NULL);
                        continue;
                    }
                }
                if(a->role==1&&auSquadRig(a->mesh)){
                    squadStamp(a,&tag,dst,k);
                    continue;
                }
                WorldPoint pos=project3(actorPos(a));
                float factor=mag/fmaxf(.24f,1-invDistance*pos.z);
                float dx=tag.x-a->x,dy=tag.y-a->y;
                float tx=dst.x+k*(pos.x+dx*factor),ty=dst.y+k*(pos.y+dy*factor);
                int offset=nativeStrip(a,&tag,dst,k,tx,ty,k*factor);
                paintStamp(&tag,tx,ty+offset,k*factor);
            }else if((a->role==0||a->role==3)&&a->localSelection){
                actorMeter(a,dst,k,selected==1&&meterUnits==1,NULL);
            }
        }
#ifdef AU_TEST
        if(traceBytes){fwrite(meterTrace,1,traceBytes,stderr);traceBytes=0;}
#endif
        groupMeters(0);
#ifdef AU_TEST
        afterBars=SDL_GetTicks();
#endif
        firingInk(dst,k,px,pitch);
        if(!cinematic)orderInk(dst,k,px,pitch);
#ifdef AU_TEST
        afterOrders=SDL_GetTicks();
#endif
        // The host covers objects under an active placement footprint.
        if(!cinematic)foundation(dst,k,px,pitch);
    }else if(motion && flare){
        wake_update(px,pitch,w,h,now);
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
        for(int i=0;i<512;i++){
            Wake a=wakes[i];if(!a.life||now-a.start>=a.life)continue;
            float t=(now-a.start)/(float)a.life;
            float x=a.x-mapX+a.vx*t,y=a.y-mapY+a.vy*t;
            if(x<0||x>=w-168||y<0||y>=h-32||!((const uint16_t*)(px+(int)y*pitch))[(int)x])continue;
            glow(dst.x+Xw(x)*k,dst.y+Yw(y)*k,k*mag*(a.r+t*17),a.sea?0xb5eaff:0xd9c896,115*(1-t)*(1-t));
        }
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
        vapour(dst,k,now);
        precipitation(dst,k,now);
        click_mark(k,now);
    }
    resultOverlay(dst,px,w,h,pitch,k);
    SDL_RenderSetClipRect(renderer,NULL);
    soundScene(now);
    if(flight&&cinematic)return;
    themeUI=0;
#ifdef AU_TEST
    unsigned beforePanel=SDL_GetTicks();
#endif
    settingsHint(dst,k,now);
    instruments(dst,w,h,k,now);
    consoleDraw(dst,px,w,h,pitch,k,now);
    if(flight)commandPointer(dst,k,px,pitch,drag);
#ifdef AU_TEST
    unsigned afterPanel=SDL_GetTicks();
    if(flight&&afterPanel-now>=40)
        fprintf(stderr,"[ui-lag] %u effects %u meters %u orders %u status %u panels %u\n",
            afterPanel,beforeBars-now,afterBars-beforeBars,afterOrders-afterBars,
            beforePanel-afterOrders,afterPanel-beforePanel);
    if(getenv("AURORA_CHECK")&&mesh_ready){
        // Write one record so terrain-worker diagnostics cannot split a frame.
        char record[64+DRAW_LIST*24];
        int used=snprintf(record,sizeof record,"[presented] %u %d %d",now,sceneX,sceneY);
        for(int i=0;i<live_count;i++)if(live[i].role<=2)
            used+=snprintf(record+used,sizeof record-used," %d.%x",live[i].role,(unsigned)live[i].id);
        fprintf(stderr,"%s\n",record);
    }
    static unsigned startTime,draws;
    if(!startTime)startTime=now;
    if(++draws>=120&&now>startTime){
        fprintf(stderr,"[cadence] %.1f presents/s, zoom %.2f, light %d, weather %d, audio %d, history %d\n",
            draws*1000.f/(now-startTime),mag,lighting,weather,soundId,markHead);
        startTime=now;draws=0;
    }
    static int n;
    if(++n%100==1)fprintf(stderr,"[test] frame %u map %d %d models %d selected %d hp %d wakes %d\n",tick,mapX,mapY,vehicle_count,selected,hp,wp);
#endif
}
