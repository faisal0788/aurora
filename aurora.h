#pragma once
#include "room.h"
#include "world.h"
#include "hdvox.h"
#include <SDL2/SDL.h>
int aurora_moving(void);
int lensEvent(const SDL_Event*,SDL_Window*,SDL_Rect);
int fieldClick(int allow,int *x,int *y);
void batchMotion(SDL_Event*);
void refreshPointer(SDL_Window*,SDL_Rect);
void cameraPoint(int*,int*,int,int,int,float,float,int);
int aurora_event(const SDL_Event *e, SDL_Window *win, SDL_Renderer *r, SDL_Rect dst);
void aurora_draw(SDL_Renderer *r, SDL_Rect dst, int ww, int wh, const uint8_t *px, int w, int h, int pitch, int bpp);
void battle_draw(SDL_Rect dst, const uint8_t *px, int w, int h, int pitch, int bpp);
void battle_mouse(const SDL_Event *e, int x, int y, SDL_Rect dst);
void battle_clear(void);
extern SDL_Renderer *renderer;
extern int motion;
enum {REGULAR, BOLD, MONO};
void labelFit(int maxWidth, const char *s, int face,int size,int x,int cy,int align,unsigned color,int alpha);
void label(const char *s, int face, int size, int x, int cy, int align, unsigned color, int alpha);
void groupMeters(int active);
void box(int x, int y, int w, int h, unsigned color, int alpha);
void glow(float x, float y, float radius, unsigned color, int alpha);
void segment(float x1,float y1,float x2,float y2,float weight,unsigned color,int alpha);
#ifdef AU_TEST
void test_frame(SDL_Renderer *, int, int,const uint8_t *,int,int,int,int);
void test_input(void);
int isReady(void);
int testPlace(int,int,int);
int cueReady(const char*);
void orbitClick(int,int,int);
extern int testAnchorX,testAnchorY;
void checkPicks(const char *);
void checkReference(const char *);
void pickGeometry(void);
void checkLibrary(void);
void checkAirShadows(void);
extern int page;
#endif
#define MAX_VIS 320
typedef struct { int x,y,w; } Visible;
extern Visible vehicles[MAX_VIS];
extern int vehicle_count,enabled;
void aurora_resolve(const uint8_t* pixels,int pitch,int w,int h,uint32_t* out,int k);
void light_scene(SDL_Texture *texture,int k,SDL_Rect dst,int ww,int wh,int w,int h);
int playing(void);
int battleReady(void);
extern int referenceView;
extern SDL_Texture *flare;
extern int themeUI;

void groundMarks(SDL_Rect,const uint8_t*,int,int,int);

int lostSelection(const Actor *, int);
