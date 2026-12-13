// Reproduce the built executable's static TLS footprint without opening
// another window or starting a campaign. All samples are silent.
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "../draw-scratch.h"
static _Thread_local volatile uint8_t tls[TEST_TLS];
static SDL_atomic_t callbacks;
static void silence(void *user,Uint8 *buffer,int bytes){
    (void)user;
    memset(buffer,0,bytes);
    SDL_AtomicIncRef(&callbacks);
}
static void *otherThread(void *original){
    DrawScratch *second=drawScratch();
    if(!second||second==original||second->ink[1][0]!=0)return NULL;
    second->ink[1][0]=73;
    return second==drawScratch()?original:NULL;
}
int main(void){
    tls[0]=1;
    tls[sizeof tls-1]=1;
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS,"1");
    DrawScratch *first=drawScratch();
    if(!first||drawScratch()!=first)return 1;
    first->ink[1][0]=42;
    pthread_t worker;
    void *result=NULL;
    if(pthread_create(&worker,NULL,otherThread,first)||pthread_join(worker,&result)||
       result!=first||first->ink[1][0]!=42)return 2;
    fprintf(stderr,"Independent draw buffers. Static TLS %zu bytes.\n",sizeof tls);
    SDL_AudioSpec request={.freq=44100,.format=AUDIO_S16SYS,.channels=2,.samples=1024,.callback=silence},actual;
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0){fprintf(stderr,"%s\n",SDL_GetError());return 3;}
    SDL_AudioDeviceID dev=SDL_OpenAudioDevice(NULL,0,&request,&actual,0);
    if(!dev){fprintf(stderr,"%s\n",SDL_GetError());return 4;}
    SDL_PauseAudioDevice(dev,0);
    for(int i=0;i<100&&SDL_AtomicGet(&callbacks)<6;i++)SDL_Delay(10);
    SDL_CloseAudioDevice(dev);
    fprintf(stderr,"%s, %d Hz, %d callbacks\n",SDL_GetCurrentAudioDriver(),actual.freq,SDL_AtomicGet(&callbacks));
    SDL_Quit();
    return SDL_AtomicGet(&callbacks)<6;
}
