#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <ctype.h>
#include <png.h>
#include "win32hle.h"
#include "aurora.h"
SDL_Renderer *renderer;
int motion=1,enabled=1,page,referenceView;
#define RGB(c) ((c)>>16)&255,((c)>>8)&255,(c)&255
#ifdef _WIN32
static const char *fonts[]={"C:/Windows/Fonts/arial.ttf","C:/Windows/Fonts/arialbd.ttf","C:/Windows/Fonts/consola.ttf"};
#elif defined(AU_BUNDLED_FONTS)
static const char *fonts[]={AU_BUNDLED_FONTS "/LiberationSansNarrow-Regular.ttf",AU_BUNDLED_FONTS "/LiberationSansNarrow-Bold.ttf",AU_BUNDLED_FONTS "/UbuntuMono-R.ttf"};
#else
static const char *fonts[]={"/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Regular.ttf","/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf","/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf"};
#endif
SDL_Texture *radar_image,*portraits;
static SDL_Texture *summit,*mark; SDL_Texture *flare,*plateButton,*platePanel;
// Interface colours are written for the old cool palette. While this is
// set, cool tones are drawn as warm gunmetal and the accents as brass.
int themeUI;
static int warRoom;
static unsigned themed(unsigned c){
    if(!themeUI)return c;
    int r=c>>16&255,g=c>>8&255,b=c&255;
    if(b<r||b+10<g)return c;
    int hi=r>g?(r>b?r:b):(g>b?g:b),lo=r<g?(r<b?r:b):(g<b?g:b);
    int l=(3*r+6*g+b)/10,sat=hi-lo;
    if(sat>48&&l>118){
        // Accent: brass.
        float f=fminf(1.12f,l/178.f);
        return (unsigned)fminf(255,232*f)<<16|(unsigned)fminf(255,176*f)<<8|(unsigned)(64*f);
    }
    if(sat<=16&&l>150)return (unsigned)fminf(255,l+6)<<16|(unsigned)l<<8|(unsigned)(l*.84f);
    float w=l<60?1.f:.9f;
    return (unsigned)fminf(255,l*1.06f+5)<<16|(unsigned)fminf(255,l*1.0f+4)<<8|(unsigned)(l*.86f*w+2);
}
// A steel plate stretched over a rectangle, keeping its bevelled border.
void plate(SDL_Texture *t,int x,int y,int w,int h,int edge,unsigned tint,int alpha){
    if(!t||w<=0||h<=0)return;
    int tw,th;SDL_QueryTexture(t,NULL,NULL,&tw,&th);
    int se=th/5;if(se>tw/5)se=tw/5;
    if(edge*2>w)edge=w/2;
    if(edge*2>h)edge=h/2;
    SDL_SetTextureColorMod(t,RGB(tint));SDL_SetTextureAlphaMod(t,alpha);
    int sx[]={0,se,tw-se,tw},sy[]={0,se,th-se,th},dx[]={x,x+edge,x+w-edge,x+w},dy[]={y,y+edge,y+h-edge,y+h};
    for(int j=0;j<3;j++)for(int i=0;i<3;i++){
        SDL_Rect from={sx[i],sy[j],sx[i+1]-sx[i],sy[j+1]-sy[j]},to={dx[i],dy[j],dx[i+1]-dx[i],dy[j+1]-dy[j]};
        if(to.w>0&&to.h>0)SDL_RenderCopy(renderer,t,&from,&to);
    }
}
static int loaded;
static SDL_Texture *picture(const char *path){
    SDL_Texture *texture=NULL;
    png_image art={.version=PNG_IMAGE_VERSION};
    if(path&&png_image_begin_read_from_file(&art,path)){
        art.format=PNG_FORMAT_RGBA;
        SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,art.width,art.height,32,SDL_PIXELFORMAT_RGBA32);
        if(s&&png_image_finish_read(&art,NULL,s->pixels,s->pitch,NULL)) texture=SDL_CreateTextureFromSurface(renderer,s);
        if(texture)SDL_SetTextureScaleMode(texture,SDL_ScaleModeLinear);
        SDL_FreeSurface(s);png_image_free(&art);
    }
    return texture;
}
static void init(void){
    if(loaded)return;
    loaded=1;
    if(!TTF_WasInit())TTF_Init();
    motion=!getenv("AURORA_REDUCED_MOTION");
    const char *path=getenv("AURORA_ART");
    summit=picture(path);
    char file[4096];
    if(path&&strlen(path)<sizeof file-20){
        strcpy(file,path);
        char *base=strrchr(file,'/');
        if(base){
            // The war-room painting replaces the earlier menu art when present.
            strcpy(base+1,"warroom.png");
            SDL_Texture *room=picture(file);
            if(room){if(summit)SDL_DestroyTexture(summit);summit=room;warRoom=1;}
        }
        if(base) {strcpy(base+1,"mark.png");mark=picture(file);strcpy(base+1,"plate.png");plateButton=picture(file);strcpy(base+1,"panel.png");platePanel=picture(file);strcpy(base+1,"radar.png");radar_image=picture(file);strcpy(base+1,"portraits.png");portraits=picture(file);}
    }
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,128,128,32,SDL_PIXELFORMAT_ARGB8888);
    if(s){
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
            float a=(x-63.5)/64,b=(y-63.5)/64;
            float v=fmaxf(0,1-a*a-b*b);
            ((Uint32*)s->pixels)[128*y+x]=0xffffff|((Uint32)(255*v*v*v*v)<<24);
        }
        flare=SDL_CreateTextureFromSurface(renderer,s);SDL_FreeSurface(s);
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);SDL_SetTextureScaleMode(flare,SDL_ScaleModeLinear);
    }
}
void glow(float x,float y,float radius,unsigned c,int alpha){
    if(!flare||radius<=0||alpha<=0)return;
    SDL_SetTextureColorMod(flare,RGB(c));SDL_SetTextureAlphaMod(flare,alpha);
    SDL_RenderCopyF(renderer,flare,NULL,&(SDL_FRect){x-radius,y-radius,2*radius,2*radius});
}
void box(int x,int y,int w,int h,unsigned c,int alpha){
    c=themed(c);
    SDL_SetRenderDrawColor(renderer,RGB(c),alpha);
    SDL_RenderFillRect(renderer,&(SDL_Rect){x,y,w,h});
}
void segment(float x,float y,float a,float b,float wt,unsigned c,int alpha){
    float norm=hypotf(b-y,a-x);if(norm<.01)return;
    c=themed(c);
    float dx=wt*(y-b)/norm*.5,dy=wt*(a-x)/norm*.5;
    SDL_Color ink={RGB(c),alpha};
    SDL_Vertex v[]={{{x+dx,y+dy},ink,{0,0}},{{a+dx,b+dy},ink,{0,0}},{{a-dx,b-dy},ink,{0,0}},{{x-dx,y-dy},ink,{0,0}}};
    SDL_RenderGeometry(renderer,NULL,v,4,(int[]){0,1,2,2,3,0},6);
}
void label(const char *s,int face,int size,int x,int cy,int align,unsigned c,int alpha){
    typedef struct{char text[96];int face,size,w,h;SDL_Texture *t;} Entry;
    static Entry cache[120];static int pos;
    if(!*s||size<1||alpha<=0)return;
    Entry *e=NULL;
    for(int i=0;i<120;i++)if(cache[i].size==size&&cache[i].face==face&&!strcmp(cache[i].text,s)){e=cache+i;break;}
    if(!e){
        TTF_Font *font=TTF_OpenFont(fonts[face],size);
        if(!font)return;
        SDL_Surface *surf=TTF_RenderUTF8_Blended(font,s,(SDL_Color){255,255,255,255});
        TTF_CloseFont(font);if(!surf)return;
        e=cache+pos++%120;if(e->t)SDL_DestroyTexture(e->t);
        *e=(Entry){.face=face,.size=size,.w=surf->w,.h=surf->h,.t=SDL_CreateTextureFromSurface(renderer,surf)};
        snprintf(e->text,sizeof e->text,"%s",s);SDL_FreeSurface(surf);
    }
    if(!e->t)return;
    c=themed(c);
    SDL_SetTextureColorMod(e->t,RGB(c));SDL_SetTextureAlphaMod(e->t,alpha);
    SDL_RenderCopy(renderer,e->t,NULL,&(SDL_Rect){x-align*e->w/2,cy-e->h/2,e->w,e->h});
}
extern void auroraRawText(unsigned,char*);
extern void auroraItemText(unsigned,int,char*);
static struct Dialog{unsigned handle,id;} dialogs[64];
static int count;
static void (*previous)(uint32_t,uint32_t);
static void opened(uint32_t h, uint32_t id){
    previous(h,id);
    int j=0;
    for(int i=0;i<count;i++)if(dialogs[i].handle!=h&&hle_is_window(dialogs[i].handle))dialogs[j++]=dialogs[i];
    count=j;
    if(count<64)dialogs[count++]=(struct Dialog){h,id};
}
void __real_script_start(void);
void __wrap_script_start(void){
    __real_script_start();previous=hle_dialog_hook;hle_dialog_hook=opened;
}
static struct Dialog top(void){
    for(int i=count-1;i>=0;i--){
        unsigned h=dialogs[i].handle;
        if(hle_is_window(h)&&(hle_window_style(h)&0x10000000)&&!strcmp(hle_window_class(h),"#32770"))return dialogs[i];
    }
    return (struct Dialog){0,0};
}
static int sw,sh;
// The game's current frame, for carrying its own message text into our screens.
static const uint8_t *framePx;static int frameW,frameH,framePitch,pointerPX,pointerPY;
#include "navigation.inc"
#include "lobby.inc"
int aurora_moving(void){return enabled && ((motion && (menu_for(page)||page==0x102||page==0x6b||(!sessionMenu&&page==0)||pending))||(page==0xffff && playing() && mesh_ready));}
void aurora_draw(SDL_Renderer *r,SDL_Rect dst,int ww,int wh,const uint8_t *px,int w,int h,int pitch,int bpp){
    renderer=r;sw=ww;sh=wh;
    int old=page;int now=playing()?0xffff:top().id;
    if(now!=page){
        page=now;nav_reset();
        if(page&&page!=0xb6&&page!=0xc6)leaving=0;
        if(page!=0xffff)battle_clear();
        fprintf(stderr,"[Aurora] view %x\n",page);
    }
    frontEnd(old);
#ifdef AU_TEST
    {
        // List the controls of each newly shown dialog, once it has settled.
        static int listed=-1;static unsigned since;
        if(listed!=page){listed=page;since=SDL_GetTicks()+600;}
        if(since&&SDL_GetTicks()>since&&getenv("AURORA_DUMP_DIALOG")&&count){
            since=0;
            for(int d=0;d<count;d++)for(unsigned id=1;id<4000;id++){
                unsigned c=hle_dialog_item(dialogs[d].handle,id);
                if(!c)continue;
                char text[96];auroraRawText(c,text);
                int l=0,t=0,r=0,b=0;hle_window_screen_rect(c,&l,&t,&r,&b);
                fprintf(stderr,"[dialog] %x id %u %s style %x rect %d %d %d %d text %s\n",dialogs[d].id,id,hle_window_class(c),hle_window_style(c),l,t,r,b,text);
            }
        }
    }
#endif
    if(!enabled)return;
    if(!loaded)init();
    SDL_BlendMode mode;SDL_GetRenderDrawBlendMode(r,&mode);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    if(page==0xffff&&referenceView){SDL_SetRenderDrawBlendMode(r,mode);return;}
    themeUI=page!=0xffff;
    framePx=bpp==16?px:NULL;frameW=w;frameH=h;framePitch=pitch;
    if(page==0xffff){
        if(!stageReady&&battleReady()&&SDL_GetTicks()-entered>=140)stageReady=1;
        if(!stageReady&&summit&&SDL_GetTicks()-entered<3000)showCurtain(1);
        else {pending=0;battle_draw(dst,px,w,h,pitch,bpp);}
    }else if(summit&&(page==0x102||page==0x6b))lobbyDraw(px,w,h,pitch,bpp);
    else if(summit&&(page==0||page==0xc6)&&(leaving||!sessionMenu||pending||old==0xffff||(!startedSession&&old==0x100)))showCurtain(pending);
    else if(summit&&menu_for(page))nav_draw();
    else if(summit&&page!=0xffff&&isForm())formDraw(dst);
    themeUI=0;
    SDL_SetRenderDrawBlendMode(r,mode);
}
int aurora_event(const SDL_Event *e,SDL_Window *win,SDL_Renderer *r,SDL_Rect dst){
    if((e->type==SDL_KEYDOWN||e->type==SDL_KEYUP)&&e->key.keysym.scancode==SDL_SCANCODE_F8&&(e->key.keysym.mod&KMOD_CTRL)){
        if(e->type==SDL_KEYDOWN&&!e->key.repeat){enabled=!enabled;battle_clear();nav_reset();}
        return 1;
    }
    if(!enabled)return 0;
    // In a live match the host's window-close path can stop presenting
    // before its confirmation is visible. Let the game open its own pause
    // menu, where the player can save, resume or confirm the abort.
    if(page==0xffff&&(e->type==SDL_QUIT||
       ((e->type==SDL_KEYDOWN||e->type==SDL_KEYUP)&&
        e->key.keysym.scancode==SDL_SCANCODE_F4&&(e->key.keysym.mod&KMOD_ALT)))){
        static unsigned last;
        unsigned now=SDL_GetTicks();
        // Some platforms send both Alt+F4 and a window-close event.
        if(e->type==SDL_KEYUP||(e->type==SDL_KEYDOWN&&e->key.repeat)||
           (last&&now-last<850))return 1;
        SDL_Event escape={0};
        escape.type=SDL_KEYDOWN;
        escape.key.windowID=SDL_GetWindowID(win);
        escape.key.state=SDL_PRESSED;
        escape.key.keysym.sym=SDLK_ESCAPE;
        escape.key.keysym.scancode=SDL_SCANCODE_ESCAPE;
        if(SDL_PushEvent(&escape)!=1)return 0;
        last=now;
        escape.type=SDL_KEYUP;
        escape.key.state=SDL_RELEASED;
        SDL_PushEvent(&escape);
        return 1;
    }
    if(page==0xffff&&(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP)&&
        e->key.keysym.scancode==SDL_SCANCODE_F7&&(e->key.keysym.mod&KMOD_CTRL)){
        if(e->type==SDL_KEYDOWN&&!e->key.repeat){
            referenceView=!referenceView;
            fprintf(stderr,"[Aurora] comparison view %s\n",referenceView?"native":"Aurora");
        }
        return 1;
    }
    if(page==0xffff&&referenceView){
        // Keep physical coordinates current, even during native input.
        if(e->type==SDL_MOUSEMOTION||e->type==SDL_MOUSEBUTTONUP||e->type==SDL_MOUSEBUTTONDOWN){
            int w,h;SDL_GetWindowSize(win,&w,&h);SDL_GetRendererOutputSize(r,&sw,&sh);
            int x=e->type==SDL_MOUSEMOTION?e->motion.x:e->button.x;
            int y=e->type==SDL_MOUSEMOTION?e->motion.y:e->button.y;
            if(w&&h)battle_mouse(e,x*sw/w,y*sh/h,dst);
        }
        return 0;
    }
    if(page==0xffff && lensEvent(e,win,dst))return 1;
    int x=0,y=0;
    if(e->type==SDL_MOUSEMOTION||e->type==SDL_MOUSEBUTTONUP||e->type==SDL_MOUSEBUTTONDOWN){
        int w,h;SDL_GetWindowSize(win,&w,&h);
        SDL_GetRendererOutputSize(r,&sw,&sh);
        x=e->type==SDL_MOUSEMOTION?e->motion.x:e->button.x;
        y=e->type==SDL_MOUSEMOTION?e->motion.y:e->button.y;
        if(w&&h){x=x*sw/w;y=y*sh/h;}
        pointerPX=x;pointerPY=y;
        if(page==0xffff)battle_mouse(e,x,y,dst);
    }
    if(summit&&(page==0x102||page==0x6b))return lobbyEvent(e,x,y);
    if(summit&&menu_for(page))return nav_event(e,x,y);
    return 0;
}
