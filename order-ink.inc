// The host draws order lines separately from the sprites. Take connected
// strokes of the native red ink, excluding red paint, pips and cursor edges.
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
