// Observe the game's own overlay passes. Preserve each changed RGB565 pixel
// and its offset from the simulation's anchor. Nothing writes to the host.
enum {MAX_INK=3072, TAGS=256};
typedef struct {short dx,dy;unsigned short rgb;} Ink;
typedef struct {unsigned id,frame;int x,y,n;Ink ink[MAX_INK];} Stamp;
static Stamp cursors,former[4],adornments[TAGS],captions[TAGS];
static SDL_SpinLock inkLock;
static unsigned bucket(unsigned id){return (id*2654435761u)>>24;}
static void observeInk(void (*draw)(void),unsigned ds,int x,int y,unsigned id,int layer){
    int cursor=layer==1;
    unsigned char *src;int w,h,stride,bits;
    if(!enabled||!tick||!ds||!hle_dd_surface_pixels(MEM32(ds+28),&src,&w,&h,&stride,&bits)
        ||bits!=16||x<-188||y<-188||x>w+188||y>h+188){
        draw();return;
    }
    int site=!cursor&&MEM32(id)==VT_BUILDING;
    int r=cursor?56:site?128:56,up=cursor?56:site?192:86,down=cursor?56:site?105:42;
    int x0=x>r?x-r:0,y0=y>up?y-up:0;
    int x1=x+r<w?x+r:w,y1=y+down<h?y+down:h;
    int nx=x1-x0,ny=y1-y0;
    if(nx<=0||ny<=0){draw();return;}
    DrawScratch *scratch=drawScratch();
    if(!scratch){draw();return;}
    uint16_t (*before)[256*300]=scratch->ink;
    static _Thread_local int nested[3];
    if(nested[layer]){draw();return;}
    nested[layer]=1;
    for(int j=0;j<ny;j++)memcpy(before[layer]+nx*j,src+(y0+j)*stride+2*x0,nx*2);
    draw();
    nested[layer]=0;
    // Some surfaces are swapped during a draw. Never continue using an
    // address that is no longer owned by the same surface.
    int nw,nh,b,pitch;uint8_t *after;
    if(!hle_dd_surface_pixels(MEM32(ds+28),&after,&nw,&nh,&pitch,&b)||after!=src||nw!=w||nh!=h||pitch!=stride||b!=16)return;
    Stamp s;s.x=x;s.y=y;s.id=id;s.frame=tick;s.n=0;
    for(int j=0;j<ny;j++){
        const uint16_t *row=(const uint16_t*)(src+(y0+j)*stride)+x0;
        uint16_t *old=before[layer]+nx*j;
        if(!memcmp(old,row,nx*2))continue;
        for(int i=0;i<nx;i++)if(old[i]!=row[i]){
            if(s.n==MAX_INK)return;
            s.ink[s.n++]=(Ink){x0+i-x,y0+j-y,row[i]};
        }
    }
    if(!s.n)return;
    SDL_AtomicLock(&inkLock);
    Stamp *out=&cursors;
    if(cursor){
        static unsigned next;
        former[next++%4]=cursors;
    }else{
        int offset=bucket(id);
        for(int j=0;j<8;j++){
            out=(layer==2?captions:adornments)+((offset+j)&255);
            if(out->id==id||!out->id||tick-out->frame>3)break;
        }
    }
    memcpy(out,&s,offsetof(Stamp,ink)+sizeof(Ink)*s.n);
    SDL_AtomicUnlock(&inkLock);
#ifdef AU_TEST
    static unsigned last[3],prior;
    if(tick-last[layer]>20||(cursor&&prior!=id)){
        last[layer]=tick;if(cursor)prior=id;
        fprintf(stderr,"[ink] %u %s %x at %d %d pixels %d\n",tick,cursor?"cursor":layer==2?"caption":"adornment",id,x,y,s.n);
    }
#endif
}
void __real_WWMouseClass__virtual_15(void);
void __real_TechnoClass__virtual_68(void);
void __wrap_WWMouseClass__virtual_15(void){
    uint32_t obj=g_ecx,surface=MEM32(g_esp+4);
    observeInk(__real_WWMouseClass__virtual_15,surface,MEM32(obj+0x14),MEM32(obj+0x18),MEM32(obj+8),1);
}
void __wrap_TechnoClass__virtual_68(void){
    unsigned id=g_ecx,p=MEM32(g_esp+4),clip=MEM32(g_esp+8);
    // Local building meters now come straight from the actor snapshot.
    // Skip the large before/after pixel copies, but still run the host draw.
    if(!id||!p||!clip||(MEM32(id)==VT_BUILDING&&MEM32(id+TECHNO_OWNER)==MEM32(CURRENT_PLAYER))){
        __real_TechnoClass__virtual_68();return;
    }
    observeInk(__real_TechnoClass__virtual_68,MEM32(0x887314),
        MEM32(p)+MEM32(clip),MEM32(p+4)+MEM32(clip+4),id,0);
}
// The native primary and power labels are a separate virtual draw call.
void __real_TechnoClass__virtual_278(void);
void __wrap_TechnoClass__virtual_278(void){
    unsigned id=g_ecx,p=MEM32(g_esp+8),clip=MEM32(g_esp+12);
    if(!id||!p||!clip||MEM32(id)!=VT_BUILDING){
        __real_TechnoClass__virtual_278();return;
    }
    observeInk(__real_TechnoClass__virtual_278,MEM32(0x887314),
        MEM32(p)+MEM32(clip),MEM32(p+4)+MEM32(clip+4),id,2);
}
static int readStamp(Stamp *s,unsigned id,int caption){
    SDL_AtomicLock(&inkLock);
    Stamp *src=&cursors;
    if(id){
        unsigned first=bucket(id);
        for(int j=0;j<8;j++){
            src=(caption?captions:adornments)+((first+j)&255);
            if(src->id==id)break;
        }
    }
    int got=(!id||src->id==id)&&src->n&&tick-src->frame<=(id?2:3);
    if(got)memcpy(s,src,offsetof(Stamp,ink)+src->n*sizeof(Ink));
    SDL_AtomicUnlock(&inkLock);return got;
}
// A cursor draw can arrive one surface ahead. Match the actual pixels
// before choosing between the latest cursor and its four predecessors.
enum { POINTER_STAMP=1, POINTER_RING=2 };
static int pointerStamp(Stamp *s,const uint8_t *px,int pitch,int w,int h){
    SDL_AtomicLock(&inkLock);
    int best=-1;
    for(int j=-1;j<4;j++){
        const Stamp *p=j<0?&cursors:former+j;
        if(!p->n||tick-p->frame>3)continue;
        int same=0;
        for(int i=0;i<p->n;i++){
            Ink q=p->ink[i];
            int x=p->x+q.dx,y=p->y+q.dy;
            if((unsigned)x<(unsigned)w&&(unsigned)y<(unsigned)h&&
               ((const uint16_t*)(px+y*pitch))[x]==q.rgb)same++;
        }
        int score=1024*same/p->n;
        if(score>best){
            best=score;
            memcpy(s,p,offsetof(Stamp,ink)+p->n*sizeof(Ink));
        }
        if(best>=1010)break;
    }
    SDL_AtomicUnlock(&inkLock);
    if(best<0)return 0;
    // The attack ring changes direction every few ticks. In a partial
    // present an intermediate frame can fall between two cached stamps.
    // At a transition the best cached shape can be the arrow or any
    // one of the ring frames. Identify the actual displayed ring by its
    // gradient and all four quadrants, independent of cached frame ID.
    {
        int count=0,green=0;
        unsigned bands=0,quadrants=0;
        for(int y=-18;y<=18;y++)for(int x=-18;x<=18;x++){
            int i=s->x+x,j=s->y+y;
            if((unsigned)i>=(unsigned)w||(unsigned)j>=(unsigned)h)continue;
            unsigned c=((const uint16_t*)(px+j*pitch))[i];
            if(!(c&0xf81f)&&c>=0x400){
                green++;
                bands|=1u<<((c>>7)&15);
                quadrants|=1u<<((x>=0)+2*(y>=0));
            }
        }
        int shades=0;
        for(unsigned mask=bands;mask;mask&=mask-1)shades++;
        if(green>=60&&green<=215&&shades>=5&&quadrants==15){
            for(int n=0;n<s->n;n++){
                Ink p=s->ink[n];
                int x=s->x+p.dx,y=s->y+p.dy;
                if((unsigned)x<(unsigned)w&&(unsigned)y<(unsigned)h&&
                   (p.rgb&0xf81f||p.rgb<0x400)&&
                   ((const uint16_t*)(px+y*pitch))[x]==p.rgb)s->ink[count++]=p;
            }
            for(int y=-18;y<=18;y++)for(int x=-18;x<=18;x++){
                int i=s->x+x,j=s->y+y;
                if((unsigned)i>=(unsigned)w||(unsigned)j>=(unsigned)h)continue;
                unsigned c=((const uint16_t*)(px+j*pitch))[i];
                if(!(c&0xf81f)&&c>=0x400&&count<MAX_INK)s->ink[count++]=(Ink){x,y,c};
            }
            s->n=count;
            return POINTER_RING;
        }
    }
    return POINTER_STAMP;
}
static void paintStamp(Stamp *s,float x,float y,float scale){
    // Batch runs of the same RGB value without resampling small icons.
    for(int i=0;i<s->n;){
        Ink p=s->ink[i++];
        int len=1;
        while(i<s->n&&s->ink[i].dy==p.dy&&s->ink[i].dx==p.dx+len&&s->ink[i].rgb==p.rgb){len++;i++;}
        int l=lroundf(x+p.dx*scale),t=lroundf(y+p.dy*scale);
        int r=lroundf(x+(p.dx+len)*scale),b=lroundf(y+(p.dy+1)*scale);
        unsigned rgb=((p.rgb>>11)*255/31)<<16|(((p.rgb>>5)&63)*255/63)<<8|(p.rgb&31)*255/31;
        if(r>l&&b>t)box(l,t,r-l,b-t,rgb,255);
    }
}
