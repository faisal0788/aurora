#include "capture.inc"
/* Included at the end of the local voxel renderer, separate from all guest code.
 * Resolve 4 subpixels even on a 1:1 screen. The unused channel carries a
 * visibility stencil for the lighting shader. Never tint anything occluded. */
#include "aurora.h"
static inline uint32_t mean4(const uint16_t *v) {
    uint32_t r=0,g=0,b=0;
    for(int j=0;j<4;j++){r+=v[j]>>11; g+=(v[j]>>5)&63; b+=v[j]&31;}
    return ((r*255+62)/124)<<16|((g*255+126)/252)<<8|((b*255+62)/124);
}
#include "actors.inc"
void aurora_resolve(const uint8_t* pixels,int pitch,int w,int h,uint32_t* out,int k) {
    // The source is RGB565. The video thread visits the same limited
    // palette many times while rebuilding the underlying UI and stencil.
    static uint32_t rgb[65536];
    if(!rgb[65535])for(unsigned i=0;i<65536;i++)rgb[i]=bgrx((uint16_t)i);
    for(int y=0;y<h;y++){
        const uint16_t *src=(const uint16_t*)(pixels+y*pitch);
        uint32_t *dst=out+y*w*k*k;
        if(k==1) for(int x=0;x<w;x++) dst[x]=rgb[src[x]];
        else {
            for(int x=0;x<w;x++) dst[2*x]=dst[2*x+1]=rgb[src[x]];
            memcpy(dst+2*w,dst,8*w);
        }
    }
    live_count=vehicle_count=0;
    if(!HD_LIVE || !g_pub_lock_init) return;
    EnterCriticalSection(&g_pub_lock);
    for(size_t a=0;a<g_used[g_build^1];){
        const rec_t *rec=(const rec_t*)(g_arena[g_build^1]+a);
        int n=rec->w*rec->h,count=0;
        const uint16_t *match=(const uint16_t*)(rec+1),*colors=match+n;
        const uint8_t *visible=(const uint8_t*)(colors+4*n);
        uint32_t tag=rec->kind?0x55000000u:0xff000000u;
        for(int j=0;j<rec->h;j++){
            int y=rec->y+j;
            if((unsigned)y>=(unsigned)(h-32))continue;
            const uint16_t *line=(const uint16_t*)(pixels+y*pitch);
            for(int i=0;i<rec->w;i++){
                int x=rec->x+i,p=j*rec->w+i;
                if(!visible[p] || (unsigned)x>=(unsigned)(w-168) || line[x]!=match[p])continue;
                count++;
                const uint16_t *c=colors+4*p;
                if(k==1)out[y*w+x]=tag|mean4(c);
                else {
                    uint32_t *d=out+4*y*w+2*x;
                    d[0]=tag|bgrx(c[0]);d[1]=tag|bgrx(c[1]);
                    d[2*w]=tag|bgrx(c[2]);d[2*w+1]=tag|bgrx(c[3]);
                }
            }
        }
        if(!rec->kind && count>150 && vehicle_count<MAX_VIS && rec->w>=18 && rec->h>=10)
            vehicles[vehicle_count++]=(Visible){rec->x+rec->w/2,rec->y+rec->h-3,rec->w};
        a+=(sizeof *rec+n*11+7)&~7u;
    }
{
#ifdef AU_TEST
Uint64 t0=SDL_GetPerformanceCounter();
#endif
    gather(pixels,pitch,w,h,out,k);
#ifdef AU_TEST
double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();if(ms>2.)fprintf(stderr,"[slow] gather %.1f ms\n",ms);
#endif
}
    LeaveCriticalSection(&g_pub_lock);
    sampleGroundColors(out,k,w,h);
}
