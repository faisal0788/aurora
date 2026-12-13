// Offscreen rendering check. Render a synthetic coastal layout through
// Aurora's production geometry, surface, shadow, and lighting passes.
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include "world.h"
#include "terrain.h"
#include <string.h>
int sceneX,sceneY,live_count,quality=1,motion=1,mapX,mapY,weather;
unsigned frameStamp=5000;
float left,topEdge,mag=1,wetness,night;
Actor live[DRAW_LIST];
SDL_Renderer *renderer;
static void advanceScene(int w,int h){(void)w;(void)h;}
#include "draw.inc"
#include "island.inc"
int main(int argc,char **argv){
    const int movie=argc>1&&!strcmp(argv[1],"movie");
    const int w=1280,h=720,k=2,ww=movie?1920:3840,wh=movie?1080:2160;
    if(movie){left=603;topEdge=8;mag=2.25;}
    uint32_t *px=malloc(4*w*h*k*k),*out=malloc(4*ww*wh);
    if(!px||!out||SDL_Init(SDL_INIT_VIDEO))return 1;
    island(px,w,h,k);
    SDL_Window *win=SDL_CreateWindow("Aurora",0,0,ww,wh,SDL_WINDOW_OPENGL);
    renderer=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);
    if(!renderer){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    SDL_Texture *tx=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,w*k,h*k);
    if(!tx||SDL_UpdateTexture(tx,NULL,px,w*k*4))return 1;
    SDL_SetTextureBlendMode(tx,SDL_BLENDMODE_NONE);
    SDL_Rect dst={0,0,ww,wh};
    for(int frame=0;frame<(movie?300:1);frame++){
        frameStamp=5000+frame*1000/30;
        SDL_RenderClear(renderer);SDL_RenderCopy(renderer,tx,0,&dst);SDL_RenderFlush(renderer);
        prepare_world(ww,wh);
        if(!mesh_ready)return 2;
        light_scene(tx,k,dst,ww,wh,w,h);
        render_world(w,h,k,ww,wh,dst,tx);
        if(SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_ARGB8888,out,ww*4)||glGetError()!=GL_NO_ERROR)return 3;
        if(fwrite(out,4,ww*wh,stdout)!=(size_t)ww*wh)return 4;
    }
    SDL_DestroyTexture(tx);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);
    SDL_Quit();free(px);free(out);return 0;
}
