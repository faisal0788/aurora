#include "../meter-layout.h"
#include <assert.h>
#include <stdio.h>

static MeterSpace field;

static void group(int w,int h){
    meterStart(&field,w,h);
    int step=field.cellY;
    // Force spans to straddle storage words and test both field edges.
    int x=63*field.cellX,y=h/2;
    assert(meterPlace(&field,x,y,4*field.cellX,3*step,22*step,0)==0);
    assert(!meterTest(&field,x+field.cellX,y,1,1,0));
    assert(!meterTest(&field,x,y+2*step,1,1,0));
    assert(meterTest(&field,x+4*field.cellX,y,1,1,0));
    assert(meterPlace(&field,x,y,4*field.cellX,3*step,22*step,0)<=-3*step);
    assert(meterPlace(&field,1,-step,19,3*step,22*step,0)==step);
    assert(meterPlace(&field,w-20,h-step,20,4*step,22*step,0)==-3*step);
    assert(!meterTest(&field,w-1,h-1,1,1,0));
    meterStart(&field,w,h);
    assert(meterTest(&field,0,0,w,h,0));
    // Four rows with repeated anchors, at UI scales from 1x to 4x.
    for(int j=0;j<60;j++){
        int actual[4];
        int col=(j%15)*w/15;
        int top=(j/15+1)*h/5;
        for(int a=0;a<4;a++){
            actual[a]=top+meterPlace(&field,col,top,w/18,4*step,20*step,0);
            for(int b=0;b<a;b++)assert(actual[a]+4*step<=actual[b]);
        }
    }
}
int main(void){
    group(960,540);group(1668,1032);group(3336,2064);
    group(3440,1440);group(6672,4128);
    puts("240 bars, shared anchors, word boundaries and field edges passed");
}
