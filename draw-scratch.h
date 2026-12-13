#pragma once
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

enum {FX_SLOTS=144,FX_SIDE=248,FX_PIXELS=25344,FX_DEATHS=128};
typedef struct {uint8_t x,y;uint16_t rgb,prior;} FxPixel;
typedef struct {
    unsigned id,frame;
    int x,y,z,mapX,mapY,width,height,dx,dy,n;
    char name[25];
    int kind;
    FxPixel px[FX_PIXELS];
} FxStamp;

// Large static TLS reservations apply to every thread in the executable.
// On i386 they can exceed the stack requested by the audio backend before
// the first menu. Allocate only for participating draw threads. Keep a
// separate region for each recursively reachable observation layer.
typedef struct {
    uint16_t ink[3][256*300];
    uint16_t effect[FX_SIDE*FX_SIDE];
    FxStamp stamp;
} DrawScratch;
static pthread_key_t scratchKey;
static pthread_once_t scratchOnce=PTHREAD_ONCE_INIT;
static int scratchAvailable;
static void prepareScratch(void){
    scratchAvailable=pthread_key_create(&scratchKey,free)==0;
}
static DrawScratch *drawScratch(void){
    if(pthread_once(&scratchOnce,prepareScratch)||!scratchAvailable)return NULL;
    DrawScratch *data=pthread_getspecific(scratchKey);
    if(!data){
        data=calloc(1,sizeof(*data));
        if(!data)return NULL;
        if(pthread_setspecific(scratchKey,data)){free(data);return NULL;}
    }
    return data;
}
