#pragma once
#include <stdint.h>
#include <string.h>

// One presentation only. No actor references survive a visibility change.
// Coarse horizontal spans keep the cost of arranging a large group bounded.
typedef struct {
    uint64_t rows[768][16];
    int cellX,cellY,width,height;
} MeterSpace;
static inline void meterStart(MeterSpace *m,int width,int height){
    m->width=width;m->height=height;
    m->cellX=width>0?(width+1023)/1024:1;
    m->cellY=height>0?(height+767)/768:1;
    if(height>0)memset(m->rows,0,((height-1)/m->cellY+1)*sizeof m->rows[0]);
}
static inline int meterTest(MeterSpace *m,int x,int y,int w,int h,int write){
    if(w<=0||h<=0||x<0||y<0||x+w>m->width||y+h>m->height)return 0;
    int a=x/m->cellX,b=(x+w-1)/m->cellX;
    int bottom=(y+h-1)/m->cellY;
    for(int j=a/64;j<=b/64;j++){
        uint64_t bits=UINT64_MAX;
        if(j==a/64)bits<<=a%64;
        if(j==b/64)bits&=UINT64_MAX>>(63-b%64);
        for(int i=y/m->cellY;i<=bottom;i++){
            if(write)m->rows[i][j]|=bits;
            else if(m->rows[i][j]&bits)return 0;
        }
    }
    return 1;
}
// Lift first. A small downward correction is allowed if it still clears
// the subject. Never push a bar onto the neighbouring unit's column.
static inline int meterPlace(MeterSpace *m,int x,int y,int w,int h,int up,int down){
    if(x<0){w+=x;x=0;}
    if(x+w>m->width)w=m->width-x;
    if(w<=0||h<=0||h>m->height)return 0;
    int top=y<0?0:y+h>m->height?m->height-h:y;
    int step=m->cellY;
    for(int d=0;d<=up||d<=down;d+=step){
        for(int sign=-1;sign<=1;sign+=2){
            if(sign==1&&(!d||d>down))continue;
            if(sign<0&&d>up)continue;
            int t=top+sign*d;
            if(!meterTest(m,x,t,w,h,0))continue;
            meterTest(m,x,t,w,h,1);
            return t-y;
        }
    }
    // Keep the actual status even when there is no nearby free space.
    // A crowded group must never cause a health or cargo bar to disappear.
    meterTest(m,x,top,w,h,1);
    return top-y;
}
