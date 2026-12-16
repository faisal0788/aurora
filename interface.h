#pragma once
// The accent identifies the command, never the player's team colour.
// The last entry is for screens with no faction yet.
typedef struct {unsigned dark,base,lift,line,bright,muted;} CommandColors;
static const CommandColors commandColors[]={
    {0x07111d,0x112538,0x1a3b55,0x3a7598,0x70dfff,0xb4cede},
    {0x190e11,0x32191e,0x58232a,0x995049,0xff8365,0xe5bcb1},
    {0x110e1e,0x241936,0x402657,0x79549d,0xd9a3ff,0xd4c4e8},
    {0x090f16,0x131f29,0x203343,0x496172,0xffc568,0xb6c7d1}
};
static inline unsigned blendInk(unsigned a,unsigned b,float f){
    int m=(int)(255*f+.5f);
    unsigned c=0;
    for(int bit=0;bit<24;bit+=8){
        unsigned x=(a>>bit)&255,y=(b>>bit)&255;
        c|=((x*(255-m)+y*m+127)/255)<<bit;
    }
    return c;
}
static inline float uiEase(unsigned elapsed,unsigned duration){
    if(!motion||elapsed>=duration)return 1.f;
    float t=elapsed/(float)duration;
    return t*t*(3-2*t);
}
// One physical-pixel highlight and an inset edge keep the silhouette crisp.
static inline void consolePlate(int x,int y,int w,int h,int trim,unsigned fill,unsigned rim,unsigned accent){
    if(w<4||h<4)return;
    box(x,y,w,h,fill,252);
    box(x,y,w,1,rim,234);box(x,y,1,h,rim,198);
    box(x+w-1,y,1,h,rim,134);box(x,y+h-1,w,1,rim,119);
    box(x+1,y+1,w-2,h/3,0xffffff,6);
    if(trim>0){
        int d=trim/7+1;
        box(x,y,trim,d,accent,240);box(x,y,d,trim,accent,240);
        box(x+w-trim,y+h-d,trim,d,accent,205);box(x+w-d,y+h-trim,d,trim,accent,205);
    }
}
