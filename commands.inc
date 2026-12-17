// Position feedback and health overlays share the camera's actual projection.
static int validSite,sitePending;
static float siteLeft,siteTop,siteRight,siteBottom;
static int pickHover(SDL_Rect dst,float k){
    if(mouseUI.n||!flight||k<=0)return -1;
    return hoverModel((pointerX-dst.x+.5f)/k,(pointerY-dst.y+.5f)/k);
}
#ifdef AU_TEST
// Hover until every cell of the original foundation has legal ink.
// Only an ordinary pointer event can issue the actual construction order.
int testPlace(int w,int h,int startEast){
    static const int step[][2]={{141,21},{-205,21},{-180,6},{-190,-24},{0,108},
        {-35,116},{0,-138},{-48,-124},{165,-54},{-150,-69},{150,82},{-200,53},
        {-65,130},{64,-118},{-86,-130},{92,108},{116,-99},{76,132}};
    static int next,x,y;
    static unsigned sent;
    unsigned now=SDL_GetTicks();
    if(!mouseUI.n)return 0;
    if(next&&now-sent<125)return 0;
    SDL_Event ev={0};
    if(next&&validSite){
        ev.type=SDL_MOUSEBUTTONDOWN;ev.button.button=1;ev.button.x=x;ev.button.y=y;
        SDL_PushEvent(&ev);ev.type=SDL_MOUSEBUTTONUP;SDL_PushEvent(&ev);
        fprintf(stderr,"[placement] %d cells at %d %d\n",mouseUI.n,x,y);
        next=0;
        return 1;
    }
    int count=sizeof step/sizeof *step;
    // Tight beach starts and random initial troops can block every
    // coarse candidate. Sweep the adjacent foundation rows one cell at
    // a time, still waiting for the native green footprint on each.
    if(next>=count+48)return -1;
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role!=2||a->model<50||a->model>52)continue;
        WorldPoint point=actorPos(a);
        point.z+=7*a->vertical;
        WorldPoint center=project3(point);
        int offset=(next+!startEast)%count;
        int dx=step[offset][0],dy=step[offset][1];
        if(next>=count){
            int q=next-count,side=q/12;
            int u=(q%6)-3,v=(side&1)?4+q%12/6:-4-q%12/6;
            dx=30*(side<2?u-v:v-u);dy=15*(u+v);
        }
        x=lroundf((center.x+dx)*w/(camW+168));
        y=lroundf((center.y+dy)*h/(camH+32));
        ev.type=SDL_MOUSEMOTION;ev.motion.x=x;ev.motion.y=y;
        SDL_PushEvent(&ev);
        sent=now;next++;
        return 0;
    }
    return -1;
}
#endif
// Hidden ground has no elevation in our map snapshot. The host still
// paints a blocked footprint there. Recover its screen height from that
// overlay only. No hidden terrain or game objects are consulted.
static int blockedHeight(int x0,int y0,const uint8_t *px,int pitch){
    int left=camW,right=0,top=camH+512,bottom=-512,total=0;
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY;
        left=fminf(left,sx-30);right=fmaxf(right,sx+30);
        top=fminf(top,sy-15);bottom=fmaxf(bottom,sy+15);
        total+=sy;
    }
    int count=0,sum=0;
    for(int y=fmaxf(0,top-315);y<=bottom&&y<camH;y++){
        const uint16_t *row=(const uint16_t*)(px+y*pitch);
        for(int x=fmaxf(0,left);x<=right&&x<camW;x+=3){
            if(row[x]==(29u<<11)||row[x]==(49u<<5)){count++;sum+=y;}
        }
    }
    if(count<mouseUI.n*180)return 0;
    return (int)limit(lroundf((total/(float)mouseUI.n-sum/(float)count)/15.f),0,21);
}
static void gridTile(SDL_Rect dst,float k,int x,int y,unsigned c,int hiddenLevel){
    static const int u[]={0,1,1,0},v[]={0,0,1,1};
    SDL_Vertex vert[4];LandCell d=cellAt(x,y);
    if(!d.visibility)d.level=SDL_max(0,hiddenLevel);
    for(int j=0;j<4;j++){
        SoilVertex p=corner(x+u[j],y+v[j],d);
        WorldPoint q=project3((WorldPoint){p.x,p.y,p.z+d.span*4*RISE+.32f});
        vert[j]=(SDL_Vertex){{dst.x+k*q.x,dst.y+k*q.y},{c>>16,(c>>8)&255,c&255,sitePending?92:255}, {0,0}};
    }
    for(int j=0;j<4;j++){
        siteLeft=fminf(siteLeft,vert[j].position.x);siteRight=fmaxf(siteRight,vert[j].position.x);
        siteTop=fminf(siteTop,vert[j].position.y);siteBottom=fmaxf(siteBottom,vert[j].position.y);
    }
    SDL_RenderGeometry(renderer,NULL,vert,4,(int[]){0,1,2,2,3,0},6);
    // Darken the tile's own tint at field scale. A black stroke here can
    // erase the narrow ends of a red or green placement diamond.
    unsigned rim=sitePending?0xffd478:(c==0xee0000?0xd80000:0x00b000);
    for(int j=0;j<4;j++){
        SDL_FPoint a=vert[j].position,b=vert[(j+1)%4].position;
        segment(a.x,a.y,b.x,b.y,k,rim,sitePending?228:255);
    }
}
static void foundation(SDL_Rect dst,float k,const uint8_t *px,int pitch){
    if(!mouseUI.n)return;
    siteLeft=siteTop=1e8f;siteRight=siteBottom=-1e8f;
    int x0=mouseUI.cx+mouseUI.dx,y0=mouseUI.cy+mouseUI.dy;
    if((unsigned)x0>=512||(unsigned)y0>=512)return;
    validSite=!!mouseUI.nearby;
    sitePending=0;
    // The display snapshot may be a tick behind the pointer. Predict
    // only the outline on surveyed ground. Legality always needs host ink.
    float fx=(pointerX-dst.x+.5f)/k,fy=(pointerY-dst.y+.5f)/k;
    if(fx>=0&&fx<camW&&fy>=0&&fy<camH){
        int nx,ny;
        if(toNative(fx,fy,&nx,&ny)){
            WorldPoint p=nativePoint(nx,ny);
            int u=floorf((p.y+p.x)/60),v=floorf((p.y-p.x)/60);
            if((u!=mouseUI.cx||v!=mouseUI.cy)&&cellAt(u,v).visibility==255){
                sitePending=1;validSite=0;
#ifdef AU_TEST
                if(getenv("AURORA_UI_TRACE"))fprintf(stderr,"[preview] %d %d waiting for %d %d\n",u+mouseUI.dx,v+mouseUI.dy,x0,y0);
#endif
                for(int j=0;j<mouseUI.n;j++){
                    int x=u+mouseUI.dx+mouseUI.cells[j][0],y=v+mouseUI.dy+mouseUI.cells[j][1];
                    if(cellAt(x,y).visibility)gridTile(dst,k,x,y,0xffd478,0);
                }
                return;
            }
        }
    }
    unsigned red[120]={0};int hiddenLevel=-1;
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        LandCell d=cellAt(x,y);
        if(!d.visibility&&hiddenLevel<0)hiddenLevel=blockedHeight(x0,y0,px,pitch);
        int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY-(d.level+4*d.span)*15;
        // Count the actual RGB565 foundation ink in the interior of the
        // native diamond. Ignore red paint, health bars and the cursor.
        // A clipped or unrecognised tile cannot confirm a legal placement.
        int blocked=0,legal=0;
        for(int v=-11;v<=11;v+=2){
            int radius=24-2*abs(v);
            if((unsigned)(sy+v)>=(unsigned)camH)continue;
            const uint16_t *line=(const uint16_t*)(px+(sy+v)*pitch);
            for(int u=-radius;u<=radius;u+=2){
                if((unsigned)(sx+u)>=(unsigned)camW)continue;
                uint16_t pixel=line[sx+u];
                blocked+=pixel==(29u<<11);
                legal+=pixel==(49u<<5);
            }
        }
        red[j]=blocked>=legal||legal<6;
        if(red[j])validSite=0;
    }
#ifdef AU_TEST
    static int previousX,previousY,previousValid;
    if(previousX!=x0||previousY!=y0||previousValid!=validSite){
        previousX=x0;previousY=y0;previousValid=validSite;
        fprintf(stderr,"[foundation] %d %d cells %d valid %d\n",x0,y0,mouseUI.n,validSite);
    }
#endif
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        gridTile(dst,k,x,y,red[j]?0xee0000:0x00c600,hiddenLevel);
    }
    // A single-cell piece (a wall) can be laid as a line to a nearby section:
    // the game marks those cells too, so follow its marks outward.
    if(mouseUI.n==1){
        static const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
        for(int way=0;way<4;way++)for(int i=1;i<=10;i++){
            int x=x0+dx[way]*i,y=y0+dy[way]*i;
            LandCell d=cellAt(x,y);
            int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY-(d.level+4*d.span)*15;
            int blocked=0,legal=0;
            for(int v=-11;v<=11;v+=2){
                int radius=24-2*abs(v);
                if((unsigned)(sy+v)>=(unsigned)camH)continue;
                const uint16_t *line=(const uint16_t*)(px+(sy+v)*pitch);
                for(int u=-radius;u<=radius;u+=2){
                    if((unsigned)(sx+u)>=(unsigned)camW)continue;
                    uint16_t pixel=line[sx+u];
                    blocked+=pixel==(29u<<11);
                    legal+=pixel==(49u<<5);
                }
            }
            if(blocked<6&&legal<6)break;
            gridTile(dst,k,x,y,blocked>=legal?0xee0000:0x00c600,hiddenLevel);
        }
    }
}
// A native tooltip has a black backing and a one-pixel frame in the
// house UI color. Read only a bounded box adjacent to the native hotspot.
// Native text, localization, clipping and delay all come from this frame.
static void pointerTip(const Stamp *cursor,float x,float y,float k,const uint8_t *px,int pitch){
    int cx=cursor->x,cy=cursor->y;
    if(cx<0||cx>=camW||cy<0||cy>=camH)return;
    for(int b=cy+34;b<=cy+38;b++){
        if(b>=camH)break;
        const uint16_t *line=(const uint16_t*)(px+b*pitch);
        for(int left=cx;left>=0&&left>=cx-350;left--){
            unsigned frame=line[left];
            if(!frame||frame==0xffff||frame==(29<<11)||frame==(49<<5)||line[left+1]!=frame)continue;
            int right=left+1;
            while(right+1<camW&&line[right+1]==frame&&right-left<400)right++;
            if(right-left<10||right<cx)continue;
            int top=b-20,hits=0;
            for(int t=top;t<b;t++){
                const uint16_t *row=(const uint16_t*)(px+t*pitch);
                hits+=(row[left]==frame)+(row[right]==frame);
            }
            if(hits<26)continue;
            int dark=0;
            const uint16_t *inset=(const uint16_t*)(px+(b-2)*pitch);
            for(int u=left+1;u<right;u++)dark+=!inset[u];
            if(dark<(right-left)/2)continue;
            static SDL_Texture *tool;
            if(!tool){
                tool=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,401,21);
                if(!tool)return;
                SDL_SetTextureScaleMode(tool,SDL_ScaleModeNearest);
            }
            SDL_Rect from={0,0,right-left+1,21};
            if(SDL_UpdateTexture(tool,&from,px+top*pitch+2*left,pitch)<0)return;
            SDL_FRect to={x+k*(left-cx),y+k*(top-cy),k*from.w,k*from.h};
            SDL_RenderCopyF(renderer,tool,&from,&to);
#ifdef AU_TEST
            static unsigned last;
            if(tick-last>10){last=tick;fprintf(stderr,"[tip] %d,%d width %d\n",left,top,from.w);}
#endif
            return;
        }
    }
}
static void commandPointer(SDL_Rect dst,float k,const uint8_t *px,int pitch,int dragging){
    int mode=mouseUI.cursor;
    int field=pointerX<dst.x+camW*k&&pointerY<dst.y+camH*k;
    float x=pointerX,y=pointerY,s=limit(k,1,2.1f);
    if(!field)return;
    Stamp cursor={0};
    int stamp=pointerStamp(&cursor,px,pitch,camW,camH);
    if(stamp){
        // The native pointer uses integer logical pixels. Keep tooltips
        // pixel-registered when the window scale is fractional.
        float tx=dst.x+cursor.x*k,ty=dst.y+cursor.y*k;
        float allowance=nativeLens()?6*k:k;
        if(fabsf(tx-x)<allowance&&fabsf(ty-y)<allowance){x=tx;y=ty;}
        pointerTip(&cursor,x,y,k,px,pitch);
        // The host can already be reporting the default arrow while its
        // displayed surface still contains a command confirmation. Preserve
        // that frame, without overriding an active HD command or placement.
        if(stamp==POINTER_RING&&(mode==0||mode==17)&&
           !mouseUI.n&&!mouseUI.sell&&!mouseUI.repair&&!pan&&!dragging){
            paintStamp(&cursor,x,y,k);
            return;
        }
        // Retain animated special abilities and tooltips. Render standard
        // action shapes at display resolution, including on a 4K display.
        int standard=mode==0||mode==17||(mode>=18&&mode<=21)||mode==23||(mode>=25&&mode<=28)||
                     (mode>=30&&mode<=35);
        if(!standard&&!mouseUI.n&&!mouseUI.sell&&!mouseUI.repair&&!pan){
            // Some host builds provide only the native cursor bitmap.
            // Keep special commands intact and mark an actual model hit
            // with four high-resolution ticks around the hotspot.
            if(!dragging&&hoveredModel){
                int index=pickHover(dst,k);
                if(index>=0&&live[index].id==hoveredModel){
                    int building=live[index].role==2;
                    float d=building?14.f:11.f;
                    unsigned ink=building?0x83daff:0x89fbc9;
                    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
                        float cx=x+i*d*s,cy=y+j*d*s;
                        segment(cx,cy,cx-4*i*s,cy,3.0f*s,0x061622,222);
                        segment(cx,cy,cx,cy-4*j*s,3.0f*s,0x061622,222);
                        segment(cx,cy,cx-4*i*s,cy,1.4f*s,ink,255);
                        segment(cx,cy,cx,cy-4*j*s,1.4f*s,ink,255);
                    }
                }
            }
            paintStamp(&cursor,x,y,k);
            return;
        }
    }
    int hoverIndex=pickHover(dst,k);
    Actor *actor=hoverIndex>=0?live+hoverIndex:NULL;
    int attack=mode==20||mode==21;
    int deny=mode==19||mode==26||mode==28||mode==32||mode==35;
    int expand=mode==27||mode==23,enter=mode==25;
    int building=actor&&actor->role==2;
    unsigned faction=commandColors[displayed.side].bright;
    unsigned col=attack?0xff664c:deny?0xff8667:0x77f6d0;
    if(mouseUI.n)col=sitePending?0xffd478:validSite?0x74ffbe:0xff745f;
    const char *tip=NULL;
    #define stroke(a,b,c,d) do {segment(x+s*(a),y+s*(b),x+s*(c),y+s*(d),3.6f*s,0x05111c,250);segment(x+s*(a),y+s*(b),x+s*(c),y+s*(d),1.7f*s,col,255);}while(0)
    if(pan){
        col=faction;stroke(-8,0,8,0);stroke(0,-8,0,8);
        for(int d=-1;d<=1;d+=2){stroke(8*d,0,5*d,3);stroke(8*d,0,5*d,-3);}
    }else if(mouseUI.n){
        stroke(0,-7,0,7);stroke(-7,0,7,0);
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            stroke(11*i,11*j,6*i,11*j);stroke(11*i,11*j,11*i,6*j);
        }
        if(sitePending)tip="Checking";else if(!validSite)tip="Blocked";
    }else if(attack||deny){
        int n=28;
        for(int i=0;i<n;i++){
            float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;
            stroke(9*cosf(a),9*sinf(a),9*cosf(b),9*sinf(b));
        }
        if(deny)stroke(-6,-6,6,6);
        else for(int d=-1;d<=1;d+=2){stroke(13*d,0,5*d,0);stroke(0,13*d,0,5*d);}
        if(!deny){stroke(-1,0,1,0);stroke(0,-1,0,1);}
        tip=deny?"Unavailable":"Attack";
    }else if(mode==33||mode==34||mouseUI.repair){
        col=0x76dcff;
        stroke(-7,7,2,-2);stroke(2,-2,2,-7);stroke(2,-7,5,-10);
        stroke(2,-2,7,-2);stroke(7,-2,10,-5);stroke(-5,9,3,1);tip="Repair";
    }else if(mode==30||mode==31||mouseUI.sell){
        col=0xffd484;stroke(0,-9,0,9);stroke(-5,-6,5,-6);stroke(-5,-6,-5,0);stroke(-5,0,5,0);stroke(5,0,5,6);stroke(-5,6,5,6);tip="Sell";
    }else if(mode==18){
        for(int d=-1;d<=1;d+=2){stroke(-10*d,0,0,6*d);stroke(10*d,0,0,6*d);}
        stroke(0,-9,0,1);stroke(-4,-3,0,1);stroke(4,-3,0,1);tip="Move";
    }else if(expand||enter||building||actor||mode==17){
        col=building?faction:col;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            stroke(i*9,j*9,i*4,j*9);stroke(i*9,j*9,i*9,j*4);
        }
        if(expand){
            stroke(0,-6,0,3);stroke(0,3,-4,-1);stroke(0,3,4,-1);stroke(-5,5,5,5);
            tip=actor&&actor->model>=4&&actor->model<=6?"Deploy MCV":"Deploy";
        }else if(enter){
            stroke(-7,0,4,0);stroke(4,0,0,-4);stroke(4,0,0,4);stroke(6,-5,6,5);tip="Enter";
        }
        else if(building){stroke(-5,-1,0,-5);stroke(0,-5,5,-1);stroke(-4,0,-4,4);stroke(4,0,4,4);}
    }else{
        col=0xf1f7fc;stroke(0,0,2,13);stroke(0,0,10,8);stroke(10,8,5,8);stroke(5,8,2,13);stroke(5,8,9,15);
    }
    #undef stroke
    if(tip&&!dragging){
        int width=(strlen(tip)*6+12)*s;
        int u=limit(x+15*s,dst.x,dst.x+camW*k-width);
        int v=y+28*s>dst.y+camH*k?y-30*s:y+10*s;
        if(mouseUI.n&&siteRight>=siteLeft){
            // Keep the command label outside the whole projected footprint,
            // including mixed red/green tiles and wall extensions.
            int right=dst.x+camW*k,bottom=dst.y+camH*k;
            u=limit(x-width*.5f,dst.x,right-width);
            if(siteBottom+24*s<bottom)v=ceilf(siteBottom+6*s);
            else if(siteTop-24*s>dst.y)v=floorf(siteTop-23*s);
            else if(siteRight+width+7*s<right)u=ceilf(siteRight+6*s);
            else if(siteLeft-width-7*s>dst.x)u=floorf(siteLeft-width-6*s);
            else return; // At extreme zoom keep the coloured cursor and grid.
        }
        box(u,v,width,17*s,0x07101c,228);box(u,v,1.5*s,17*s,col,255);
        labelFit(width-8*s,tip,BOLD,10*s,u+width/2,v+8*s,1,col,255);
    }
}

#include "meter-layout.h"
static MeterSpace meterSpace;
#ifdef AU_TEST
// One write per presentation. Tens of thousands of unbuffered stderr
// calls in a formation benchmark can dominate the frames being measured.
static char meterTrace[DRAW_LIST*144];
static size_t traceBytes;
static int traceMeters=-1;
#define METER_TRACE(...) do { \
    if(traceMeters==1){ \
        size_t left=sizeof meterTrace-traceBytes; \
        int n=snprintf(meterTrace+traceBytes,left,__VA_ARGS__); \
        if(n>0&&(size_t)n<left)traceBytes+=(size_t)n; \
        else {fprintf(stderr,"[meter-trace] overflow\n");exit(9);} \
    } \
}while(0)
#endif
typedef struct {unsigned priority,id;int index;} MeterOrder;
static MeterOrder meterOrder[DRAW_LIST];
static int meterUnits;
static int meterRank(const void *l,const void *r){
    const MeterOrder *a=l,*b=r;
    if(a->priority!=b->priority)return a->priority<b->priority?-1:1;
    return (a->id>b->id)-(a->id<b->id);
}
static int startMeters(SDL_Rect field){
    int n=0;meterUnits=0;
#ifdef AU_TEST
    if(traceMeters<0)traceMeters=getenv("AURORA_METER_TRACE")!=NULL;
#endif
    // The host selection total can arrive one presentation after its
    // per-actor flags. Size and order this frame using its visible members.
    for(int i=0;i<live_count;i++){
        const Actor *a=live+i;
        if(a->submitted&&a->role!=4&&a->role!=2&&a->localSelection)meterUnits++;
    }
    for(int j=0;j<live_count;j++){
        const Actor *a=live+j;
        if(!a->submitted||a->role==4)continue;
        int focus=a->id==hoveredModel||(a->localSelection&&meterUnits==1);
        unsigned rank=focus?0:a->role==2?1:a->health<=.5f?2:a->capacity?3:4;
        meterOrder[n++]=(MeterOrder){rank,(unsigned)a->id,j};
    }
    if(n>1)qsort(meterOrder,n,sizeof *meterOrder,meterRank);
    meterStart(&meterSpace,field.w,field.h);
    return n;
}
static int placeStrip(const Actor *a,SDL_Rect dst,float k,int x,int y,int w,int h,float down){
    int dy=meterPlace(&meterSpace,x-dst.x,y-dst.y,w,h,lroundf(32*k),lroundf(down*k));
#ifdef AU_TEST
    METER_TRACE("[strip] %u %x %d %d %d %d %d\n",poseFrame,a->id,x,y+dy,w,h,dy);
#else
    (void)a;
#endif
    return dy;
}
static int nativeStrip(const Actor *a,const Stamp *tag,SDL_Rect dst,float k,float x,float y,float scale){
    if(!tag->n)return 0;
    int l=tag->ink[0].dx,r=l,t=tag->ink[0].dy,b=t;
    for(int i=1;i<tag->n;i++){
        Ink p=tag->ink[i];
        if(p.dx<l)l=p.dx;
        if(p.dx>r)r=p.dx;
        if(p.dy<t)t=p.dy;
        if(p.dy>b)b=p.dy;
    }
    int x0=lroundf(x+l*scale),y0=lroundf(y+t*scale);
    return placeStrip(a,dst,k,x0,y0,lroundf(x+(r+1)*scale)-x0,lroundf(y+(b+1)*scale)-y0,0);
}

// Four short arcs establish the selected unit's ground position without
// hiding the feet or drawing a large solid ellipse over a group.
static void selectionArcs(const Actor *a,SDL_Rect dst,float k){
    if(!a->localSelection||a->health<=0||a->fallen>0||a->air>0||a->chute||a->role>1)return;
    WorldPoint p=actorPos(a),v=project3(p);
    if(v.x < -80||v.y < -80||v.x>camW+80||v.y>camH+80)return;
    float s=mag/fmaxf(.25f,1-invDistance*v.z);
    float rx=k*limit((a->role?7.2f:18.7f)*a->scale*s,6,65);
    float ry=rx*si;
    float x=dst.x+k*v.x,y=dst.y+k*v.y;
    int steps=rx<11*k||live_count>180?1:3;
    unsigned accent=commandColors[displayed.side].bright;
    int crowded=meterUnits>=8&&a->id!=hoveredModel;
    float length=hoveredModel==a->id?.98f:crowded?.50f:.76f;
    for(int i=0;i<4;i++){
        float angle=1.5707963f*i+.785398f-length*.5f;
        float ax=x+rx*cosf(angle),ay=y+ry*sinf(angle);
        for(int j=1;j<=steps;j++){
            float t=angle+j*length/steps;
            float bx=x+rx*cosf(t),by=y+ry*sinf(t);
            segment(ax,ay,bx,by,(crowded?2.05f:2.7f)*k,0x061720,crowded?145:210);
            segment(ax,ay,bx,by,(crowded?1.f:1.36f)*k,accent,crowded?194:248);
            ax=bx;ay=by;
        }
    }
}
static unsigned healthColor(float fraction){
    return fraction>.5f?0x4de290:fraction>.25f?0xffbf46:0xff5653;
}
// Only replace the standard 18 x 4 selection strip. Leave rank, passenger
// and status art intact, including any native text outside that rectangle.
static int plainSquadStrip(const Stamp *tag){
    if(tag->n<32||tag->n>72)return 0;
    int x0=tag->ink[0].dx,x1=x0,y0=tag->ink[0].dy,y1=y0;
    for(int i=1;i<tag->n;i++){
        const Ink *p=tag->ink+i;
        if(p->dx<x0)x0=p->dx;
        if(p->dx>x1)x1=p->dx;
        if(p->dy<y0)y0=p->dy;
        if(p->dy>y1)y1=p->dy;
    }
    return x1-x0==17&&y1-y0==3;
}
static void liftLine(int x,int y,int dy,int unit){
    if(dy>=-5*unit)return;
    box(x-unit,y+dy,2*unit,-dy,0x081824,141);
    box(x,y+dy,unit,-dy,0xb0d5db,158);
}
// Preserve the native selection colours, rank and status marks. Their
// original offsets assume a flat sprite, so anchor the strip above the
// animated helmet and cap its UI size independently of the camera zoom.
static void squadStamp(const Actor *a,Stamp *tag,SDL_Rect dst,float k){
    if(!tag->n||a->health<=0||a->fallen>0)return;
    AUPalette pose;
    const AUPalette *joints=auActorPose(&pose,a);
    const float *head=joints->joint[AU_HEAD].m;
    float x=head[12]+22.3f*head[8],y=head[13]+22.3f*head[9];
    float yaw=a->a-.78539816f,c=cosf(yaw),s=sinf(yaw);
    WorldPoint p=actorPos(a);
    p.x+=a->scale*(c*x-s*y);
    p.y+=a->scale*(s*x+c*y);
    p.z+=a->vertical*(head[14]+22.3f*head[10]);
    WorldPoint centre=project3(p);
    float radius=3.43f*fmaxf(a->scale,a->vertical);
    float zoom=mag/fmaxf(.24f,1-invDistance*(centre.z+radius));
    float text=limit(zoom,1.f,2.f);
    int bottom=tag->ink[0].dy+1;
    for(int i=1;i<tag->n;i++)if(tag->ink[i].dy>=bottom)bottom=tag->ink[i].dy+1;
    float edge=centre.y-radius*zoom-2.f;
    float tx=dst.x+k*centre.x,ty=dst.y+k*(edge-bottom*text);
    int dy;
    if(a->localSelection&&meterUnits>1&&plainSquadStrip(tag)){
        int unit=SDL_max(1,lroundf(.66f*k));
        int width=lroundf(k*limit(16.f*text,16,25)),thick=SDL_max(2,lroundf(k*2));
        int left=lroundf(tx)-width/2,y=lroundf(dst.y+k*edge)-thick-unit;
        float fraction=limit(a->health,0,1);
        int filled=SDL_max(1,lroundf(width*fraction));
        dy=placeStrip(a,dst,k,left-unit,y-unit,width+2*unit,thick+2*unit,0);
        liftLine(left+width/2,y+thick+unit,dy,unit);
        box(left-unit,y+dy-unit,width+2*unit,thick+2*unit,0x06111a,236);
        box(left,y+dy,width,thick,0x384049,250);
        int trail=lroundf(width*limit(a->healthTrail,0,1));
        if(trail>filled)box(left+filled,y+dy,trail-filled,thick,0xffdf9e,223);
        box(left,y+dy,filled,thick,healthColor(fraction),fraction<1?255:197);
#ifdef AU_TEST
        METER_TRACE("[compact] %u %x\n",poseFrame,a->id);
#endif
    }else{
        dy=nativeStrip(a,tag,dst,k,tx,ty,k*text);
        paintStamp(tag,tx,ty+dy,k*text);
    }
    edge+=dy/k;
#ifdef AU_TEST
    if(getenv("AURORA_UI_TRACE"))
        fprintf(stderr,"[squad] %s %d %.1f %.1f %.1f %.1f %x %d\n",a->name,a->anim,
                dst.x+k*centre.x,dst.y+k*centre.y,dst.y+k*edge,k*text,a->id,member(a->id));
#endif
}

// The host draws a diagonal strip on the old sprite. Position a screen-space
// meter from the 3D roof instead. Keep text at UI scale across zoom levels.
static void actorMeter(const Actor *a,SDL_Rect dst,float k,int inspect,Stamp *caption){
    int truck=a->capacity>0;
    int slot=meshSlot(a);
    if(!a->submitted||a->health<=0||(a->build<.15f&&!a->ownStructure)||(unsigned)slot>=AU_SLOT_COUNT)return;
    WorldPoint p=actorPos(a),foot=project3(p);
    float radius=bounds[slot][0]*a->scale;
    float height=bounds[slot][2]*a->vertical;
    // Use the rear roof edge at shallow angles and the foundation's far
    // edge when looking down. Neither depends on a partial native redraw.
    p.x-=sa*radius*.47f;p.y-=ca*radius*.47f;
    p.z+=height;
    WorldPoint roof=project3(p);
    float diameter=2*radius*mag/fmaxf(.24f,1-invDistance*foot.z);
    float top=fminf(roof.y,foot.y-.46f*diameter*si);
    if(foot.x<0||foot.x>=camW||foot.y+diameter*.32f<0||top>=camH)return;
    float scale=fmaxf(1,k);
    int width=lroundf(scale*limit(diameter*.47f,inspect?62:39,inspect?96:70));
    int compact=!inspect&&!truck&&a->role!=2&&meterUnits>=6&&a->id!=hoveredModel;
    if(compact)width=lroundf(scale*limit(diameter*.42f,21,36));
    if(truck)width=lroundf(scale*limit(diameter*.5f,48,77));
    int unit=fmaxf(1,lroundf(scale)),thick=lroundf((inspect?4:2.5f)*scale);
    int pad=inspect?2*unit:unit,extra=inspect?lroundf(39*scale):0;
    int left=dst.x+lroundf(limit(k*foot.x-width*.5f,3*unit,camW*k-width-extra-3*unit));
    int mid=dst.y+lroundf(limit(k*top-10*scale,11*scale,camH*k-10*scale));
    if(compact){
        thick=SDL_max(2,lroundf(2*scale));
        pad=SDL_max(1,lroundf(.66f*scale));
    }
    int dy=placeStrip(a,dst,k,left-pad,mid-(inspect?lroundf(8*scale):thick/2+pad),
                      width+2*pad+extra,inspect?lroundf(16*scale):thick+2*pad+(truck?3*unit:0),
                      inspect||truck?0:4);
    liftLine(left+width/2,mid+thick/2+pad,dy,unit);
    mid+=dy;
    int y=mid-thick/2;
    float fraction=limit(a->health,0,1);
    int filled=fmaxf(1,lroundf(fraction*width));
    unsigned color=healthColor(fraction);
    if(caption&&caption->n){
        int x0=200,x1=-200,y0=200,y1=-200;
        for(int j=0;j<caption->n;j++){
            Ink ink=caption->ink[j];
            if(ink.dx<x0)x0=ink.dx;
            if(ink.dx>x1)x1=ink.dx;
            if(ink.dy<y0)y0=ink.dy;
            if(ink.dy>y1)y1=ink.dy;
        }
        int cy=y-pad-3*unit;
        if(cy-dst.y<(y1-y0+1)*k)cy=mid+11*unit+(y1-y0+1)*k;
        paintStamp(caption,left+width*.5f-(x0+x1+1)*.5f*k,cy-(y1+1)*k,k);
    }
    box(left-pad,y-pad,width+2*pad,thick+2*pad+(truck?3*unit:0),0x06111a,239);
    if(inspect||!compact){
        unsigned paint=tint_team(a->color);
        box(left-pad,y-pad,pad,thick+2*pad,paint,255);
        if(inspect&&!a->localSelection&&a->owner){
            int ally=mouseUI.player==(unsigned)a->owner;
            for(unsigned i=0;i<mouseUI.friends;i++)ally|=mouseUI.friendly[i]==(unsigned)a->owner;
            box(left,mid-7*unit,width,unit,ally?0x77deff:paint,244);
        }
    }
    box(left,y,width,thick,0x384049,248);
    int trail=lroundf(width*limit(a->healthTrail,0,1));
    if(trail>filled)box(left+filled,y,trail-filled,thick,0xffdf9e,223);
    box(left,y,filled,thick,color,inspect||fraction<1?255:compact?177:208);
    if(thick>=4)box(left,y,filled,1,0xf3fff8,47);
    if(filled>=3&&fraction<1)box(left+filled-1,y,1,thick,0xf3fff8,125);
    if(a->role==2&&a->ownStructure&&a->build<.999f){
        box(left,y+thick+unit,width,2*unit,0x142235,240);
        box(left,y+thick+unit,width*limit(a->build,0,1),2*unit,0x72d7ff,255);
    }
    if(truck){
        box(left,y+thick+unit,width,2*unit,0x453729,255);
        if(a->load>0)box(left,y+thick+unit,lroundf(width*a->load),2*unit,0xffc44d,255);
    }
    if(inspect){
        for(int j=1;j<10;j++)box(left+j*width/10,y,unit,thick,0x08131a,145);
        char text[8];
        snprintf(text,sizeof text,"%d%%",(int)limit(lroundf(100*fraction),1,100));
        box(left+width,mid-lroundf(8*scale),extra,lroundf(16*scale),0x06111a,236);
        label(text,MONO,lroundf(11*scale),left+width+extra/2,mid,1,color,255);
    }
#ifdef AU_TEST
    if(getenv("AURORA_UI_TRACE"))
        fprintf(stderr,"[health] %s %d %d %d %d %d %d %.4f\n",a->name,inspect,left,y,width,thick,filled,fraction);
#endif
}
