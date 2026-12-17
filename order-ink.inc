// Rally lines are short dashes in the owner's paint, indistinguishable
// from unit trim in the native image. Project the actual command instead.
static void rallyInk(SDL_Rect dst,float k){
    const RallyPoint *r=&mouseUI.rally;
    if(!r->building)return;
    WorldPoint from={r->x,r->y,r->z*(RISE/104.f)};
    WorldPoint to={(r->u-r->v)*30.f,(r->u+r->v+1)*30.f,r->level*RISE};
    WorldPoint a=project3(from),b=project3(to);
    // Long orders can cross the camera plane in perspective mode.
    float da=1-a.z*invDistance,db=1-b.z*invDistance;
    if(da<.05f&&db<.05f)return;
    if(da<.05f||db<.05f){
        float t=(.05f-da)/(db-da);
        WorldPoint edge=project3((WorldPoint){from.x+t*(to.x-from.x),
            from.y+t*(to.y-from.y),from.z+t*(to.z-from.z)});
        if(da<.05f)a=edge;else b=edge;
    }
    // Clip before splitting into dashes so even a map-spanning order
    // costs at most one screen diagonal. Keep the tip on the real cell.
    float x=a.x,y=a.y,u=b.x,v=b.y;
    if(x<0||x>=camW||y<0||y>=camH||u<0||u>=camW||v<0||v>=camH){
        SDL_Rect view={0,0,camW,camH};
        int x0=lroundf(x),y0=lroundf(y),x1=lroundf(u),y1=lroundf(v);
        if(!SDL_IntersectRectAndLine(&view,&x0,&y0,&x1,&y1))return;
        x=x0;y=y0;u=x1;v=y1;
    }
    float len=hypotf(u-x,v-y);
    if(len<1)return;
    float dx=(u-x)/len,dy=(v-y)/len;
    unsigned team=tint_team(r->color);
    unsigned ink=team+(((0xffffff-team)&0xfcfcfc)>>2);
    int tip=db>=.05f&&b.x>=0&&b.y>=0&&b.x<camW&&b.y<camH;
    float end=tip?len-5:len;
    for(float i=0;i<end;i+=10){
        float j=fminf(end,i+6.5f);
        float ax=dst.x+k*(x+i*dx),ay=dst.y+k*(y+i*dy);
        float bx=dst.x+k*(x+j*dx),by=dst.y+k*(y+j*dy);
        segment(ax,ay,bx,by,3.4f*k,0x071321,226);
        segment(ax,ay,bx,by,1.7f*k,ink,255);
    }
    // Direction stays visible even when the destination is offscreen.
    for(float i=40;i<end-10;i+=94){
        float ax=dst.x+k*(x+i*dx),ay=dst.y+k*(y+i*dy);
        for(int side=-1;side<=1;side+=2){
            float bx=ax-k*(5*dx+side*3*dy),by=ay-k*(5*dy-side*3*dx);
            segment(ax,ay,bx,by,3.7f*k,0x071321,225);
            segment(ax,ay,bx,by,1.6f*k,ink,255);
        }
    }
    if(tip){
        float tx=dst.x+k*b.x,ty=dst.y+k*b.y;
        for(int i=0;i<3;i++){
            float size=(i==0?9:i==1?6:3)*k;
            segment(tx-size*.5f,ty,tx+size*.5f,ty,size,i==0?0x071321:i==1?ink:0xffffff,255);
        }
    }
}
// The host draws order lines separately from the sprites. Take connected
// strokes of the native red and green ink, excluding paint, pips and cursor edges.
static void orderInk(SDL_Rect dst,float k,const uint8_t *pixels,int pitch){
    enum { MAX_DOTS=65536 };
    static uint8_t *mask;
    static int extent;
    static int dots[MAX_DOTS];
    if(camW<=0||camH<=0||camW>8192||camH>8192)return;
    int stride=camW+2,n=stride*(camH+2);
    if(n>extent){
        void *tmp=realloc(mask,n);
        if(!tmp)return;
        mask=tmp;extent=n;
    }
    memset(mask,0,n);
    int found=0;
    for(int y=0;y<camH;y++){
        const uint16_t *p=(const uint16_t*)(pixels+y*pitch);
        for(int x=0;x<camW;x++)if(p[x]==0xa800||p[x]==0x0540){
            mask[(y+1)*stride+x+1]=p[x]==0xa800?1:2;found++;
        }
    }
    if(found<12)return;
    // At the native pitch and heading, elevation cancels from the
    // forward and inverse projections. A group order can paint thousands
    // of pixels. Apply the common screen transform without casting a
    // terrain ray per pixel. Keep the slope/bridge path for other lenses.
    int straight=nativeAxes();
    float xCenter=camW*.5f+shiftX+glideX;
    float yCenter=camH*.5f+.5f*(shiftY+glideY);
    groupMeters(1);
    int adjacent[]={-stride-1,-stride,-stride+1,-1,1,stride-1,stride,stride+1};
    for(int seed=stride;seed<n-stride;seed++){
        if(!mask[seed])continue;
        int ink=mask[seed];
        int count=1;dots[0]=seed;mask[seed]=0;
        int x0=camW,x1=0,y0=camH,y1=0;
        for(int i=0;i<count;i++){
            int x=dots[i]%stride,y=dots[i]/stride;
            if(x<x0)x0=x;
            if(x>x1)x1=x;
            if(y<y0)y0=y;
            if(y>y1)y1=y;
            for(int j=0;j<8&&count<MAX_DOTS;j++){
                int next=dots[i]+adjacent[j];
                if(mask[next]==ink){dots[count++]=next;mask[next]=0;}
            }
        }
        if(count<8||x1-x0+y1-y0<8)continue;
        // Follow the native queue's strokes, including the bends.
        // Give long segments endpoint caps without guessing queue order.
        if(count>=28)for(int j=0;j<count;j+=count-1){
            int x=dots[j]%stride-1,y=dots[j]/stride-1;
            WorldPoint p=project3(nativePoint(x,y));
            if(p.x<0||p.y<0||p.x>=camW||p.y>=camH)continue;
            float u=dst.x+k*p.x,v=dst.y+k*p.y;
            box(u-2*k,v-2*k,5*k,5*k,0x07111a,218);
            box(u-k,v-k,3*k,3*k,ink==1?0xff856c:0x91ffc1,255);
        }
        for(int j=0;j<count;j++){
            int x=dots[j]%stride-1,y=dots[j]/stride-1;
            WorldPoint p=straight?
                (WorldPoint){centerX+(x-xCenter)*mag,centerY+(y-yCenter)*mag,0}:
                project3(nativePoint(x,y));
            float s=k*mag/fmaxf(.24f,1-p.z*invDistance);
            int l=lroundf(dst.x+k*p.x),t=lroundf(dst.y+k*p.y);
            int w=lroundf(dst.x+k*p.x+s)-l,h=lroundf(dst.y+k*p.y+s)-t;
            box(l,t,w>0?w:1,h>0?h:1,ink==1?0xac0000:0x00ac00,255);
        }
    }
    groupMeters(0);
}
// The first infantry flash can be baked into the sequence itself. Subsequent
// standalone animations are handled by the ordinary effect observer.
static void firingInk(SDL_Rect dst,float k,const uint8_t *pixels,int pitch){
    for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        if(a->role!=1||a->fallen>0||!(a->anim==4||a->anim==8||a->anim==22||
            a->anim==26||a->anim==29||a->anim==40||a->anim==41))continue;
        WorldPoint p=project3(actorPos(a));
        float s=k*mag/fmaxf(.24f,1-p.z*invDistance);
        for(int y=a->y-26;y<a->y;y++){
            if((unsigned)y>=(unsigned)camH)continue;
            const uint16_t *row=(const uint16_t*)(pixels+y*pitch);
            for(int x=a->x-21;x<=a->x+21;x++){
                if((unsigned)x>=(unsigned)camW)continue;
                unsigned c=row[x];
                if(c!=0xffe0 && c!=0xfde0)continue;
                float u=dst.x+p.x*k+(x-a->x)*s,v=dst.y+p.y*k+(y-a->y)*s;
                box(roundf(u),roundf(v),fmaxf(1,roundf(u+s)-roundf(u)),
                    fmaxf(1,roundf(v+s)-roundf(v)),c==0xffe0?0xffff00:0xffbe00,255);
            }
        }
    }
}
