#include <stddef.h>
#ifdef _WIN32
#include "packaging/win/gl.h"
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#endif
#include <math.h>
#include <stdio.h>
#include "aurora.h"
#include "win32hle.h"
#include "recomp_types.h"
#include "recomp_target.h"
#include "fields.h"
#include "terrain.h"

Visible vehicles[MAX_VIS];
int vehicle_count;
static int funds;
static int mapX,mapY,selected,hp,maxhp,generated,drain,active;
static uint32_t tick,stamp,livePlayer,liveTactical;
#include "draw-scratch.h"
#include "native-overlay.inc"
static SDL_atomic_t requested;
#include "combat.inc"
#include "production.inc"
#include "interaction.inc"
#ifdef AU_TEST
#include "state.inc"
#include "match.inc"
#include "inventory.inc"
#endif
#include "view-sync.inc"
#include "room-state.inc"
static void surveyGround(void);
void __real_ra2_api_frame(void);
void __wrap_ra2_api_frame(void){
    __real_ra2_api_frame();
    uint32_t me=MEM32(CURRENT_PLAYER),game=MEM32(RA2_GAME_FRAME_VA),tac=MEM32(TACTICAL_INSTANCE);
    if(!me||!tac||!game||!MEM32(HOUSE_ARRAY+DVC_COUNT)){active=0;return;}
    stamp=SDL_GetTicks();livePlayer=me;liveTactical=tac;
    if(active && tick==game)return;
    active=1;tick=game;
    roomSample(game);
    syncView(me,tac);
#ifdef AU_TEST
    auditFrame();
    matchTrace();
listModels();
#endif
    mapX=(int)MEM32(tac+0xd64);mapY=(int)MEM32(tac+0xd68);
    funds=(int)MEM32(me+HOUSE_BALANCE);
    {
#ifdef AU_TEST
Uint64 t0=SDL_GetPerformanceCounter();
#endif
surveyGround();
#ifdef AU_TEST
double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();if(ms>2.)fprintf(stderr,"[slow] survey %.1f ms\n",ms);
#endif
}sampleInteraction(me);
    readOrders(me);
    generated=MEM32(me+HOUSE_POWER_OUT);drain=MEM32(me+HOUSE_POWER_DRAIN);
    selected=hp=maxhp=0;
    uint32_t array=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
    if(!array||n>65536)return;
    for(unsigned i=0;i<n;i++){
        unsigned o=MEM32(array+4*i);
        if(!o||!MEM8(o+OBJ_IS_SELECTED)||MEM32(o+TECHNO_OWNER)!=me||MEM8(o+OBJ_IN_LIMBO)||!MEM8(o+OBJ_IS_ALIVE))continue;
        unsigned type;
        switch(MEM32(o)){
          case VT_INFANTRY:type=MEM32(o+INFANTRY_TYPE);break;
          case VT_UNIT:type=MEM32(o+UNIT_TYPE);break;
          case VT_AIRCRAFT:type=MEM32(o+AIRCRAFT_TYPE);break;
          case VT_BUILDING:type=MEM32(o+BUILDING_TYPE);break;
          default:continue;
        }
        if(!type)continue;
        selected++;hp+=MEM32(o+OBJ_HEALTH);maxhp+=MEM32(type+TYPE_STRENGTH);
    }
}
int playing(void){
    if(!active || !hle_screen_cursor_hook || hle_screen_cursor_hook())return 0;
    uint32_t age=SDL_GetTicks()-stamp;
    if(age<600)return 1;
    // A slow present can take longer than one heartbeat. Keep the scene
    // only while the same player and tactical view still own the display.
    return age<8000 && MEM32(RA2_GAME_FRAME_VA) && MEM32(CURRENT_PLAYER)==livePlayer
        && MEM32(TACTICAL_INSTANCE)==liveTactical && MEM32(HOUSE_ARRAY+DVC_COUNT);
}
static GLuint load_shader(GLenum kind,const char *source){
    GLuint obj=glCreateShader(kind); GLint ok;
    glShaderSource(obj,1,&source,NULL);glCompileShader(obj);
    glGetShaderiv(obj,GL_COMPILE_STATUS,&ok);
    if(!ok){char error[1536]={0};glGetShaderInfoLog(obj,sizeof error,NULL,error);fprintf(stderr,"[Aurora] %s\n",error);glDeleteShader(obj);return 0;}
    return obj;
}
#include "scene.inc"
#include "world.inc"
#ifdef AU_TEST
#include "picks.inc"
#include "catalog.inc"
#include "air-shadows.inc"
#include "sky-fx.inc"
#endif
int battleReady(void){return !mesh_ready||!wants3D()||(flight&&received==uploaded&&vertices>0);}
#include "surface.inc"
static GLuint pipeline(void){
    GLuint vs=load_shader(GL_VERTEX_SHADER,terrainVertex);
    GLuint fs=load_shader(GL_FRAGMENT_SHADER,fragment);
    if(!vs||!fs)return 0;
    GLuint p=glCreateProgram();glAttachShader(p,vs);glAttachShader(p,fs);glLinkProgram(p);
    glDeleteShader(vs);glDeleteShader(fs);
    GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    fprintf(stderr,"[Aurora] %s on %s\n",ok?"Battlefield lighting":"Shader link failed",glGetString(GL_RENDERER));
    return ok?p:0;
}
static GLuint fieldProgram;
static int fieldAttempt;
// The render thread can finish uploads while the loading screen is up.
// Never wait for the worker here, and never expose a pickable loading view.
void loadingResources(int w,int h){
    if(meshFbo||!SDL_AtomicGet(&warm.ready)||!SDL_GL_GetCurrentContext()||getenv("AURORA_COLD_START"))return;
#ifdef _WIN32
    if(!auroraGL())return;
#endif
    SDL_RenderFlush(renderer);
    GLint vao,buffer,activeUnit;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&activeUnit);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glActiveTexture(GL_TEXTURE0);
    prepare_world(w,h);
    if(mesh_ready&&wants3D()&&!landProgram)initLand();
    if(!fieldAttempt){fieldAttempt=1;fieldProgram=pipeline();}
    mesh_ready=pickReady=0;
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glActiveTexture(activeUnit);glPopAttrib();
#ifdef AU_TEST
    fprintf(stderr,"[preload] uploaded %u\n",SDL_GetTicks());
#endif
}
void light_scene(SDL_Texture *texture,int k,SDL_Rect dst,int ww,int wh,int w,int h){
#ifdef AU_ORBIT
    SDL_AtomicLock(&inputLock);mouseUI=inputs;SDL_AtomicUnlock(&inputLock);
#endif
    advanceScene(w,h);
    GLuint program;
    if(!SDL_GL_GetCurrentContext())return;
#ifdef _WIN32
    if(!auroraGL())return;
#endif
    SDL_RenderFlush(renderer);
    if(!fieldAttempt){fieldAttempt=1;fieldProgram=pipeline();}
    program=fieldProgram;
    if(!program)return;
    castLight(w,h,dst.h);
    GLint prev;glGetIntegerv(GL_CURRENT_PROGRAM,&prev);
    glPushAttrib(GL_ALL_ATTRIB_BITS);glActiveTexture(GL_TEXTURE0);
    float tx=1,ty=1;
    if(SDL_GL_BindTexture(texture,&tx,&ty)<0){glPopAttrib();return;}
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glViewport(dst.x,wh-(dst.y+dst.h),dst.w,dst.h);
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"source"),0);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,surfaceTex);glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program,"earth"),1);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,factoryTex);glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program,"concrete"),2);
    glUniform1i(glGetUniformLocation(program,"sunlight"),3);
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,sunColor);glActiveTexture(GL_TEXTURE0);
    glUniform1f(glGetUniformLocation(program,"shadowed"),quality&&sunReady&&mesh_ready);
    glUniform4f(glGetUniformLocation(program,"climate"),night,wetness,weather==2,quality);
    glUniform3f(glGetUniformLocation(program,"lens"),left,topEdge,mag);
    glUniform1f(glGetUniformLocation(program,"textured"),surfaceTex?1:0);
    glUniform2f(glGetUniformLocation(program,"size"),w,h);
    glUniform2f(glGetUniformLocation(program,"offset"),mesh_ready?sceneX:mapX,mesh_ready?sceneY:mapY);
    glUniform1f(glGetUniformLocation(program,"time"),motion?frameStamp*.001f:0);
    glUniform1f(glGetUniformLocation(program,"detail"),k);
#ifdef AU_ORBIT
    if(flight){
      if(!cinematic){
        // The game texture supplies the interface strips only.
        int bottom=wh-dst.y-dst.h,bar=dst.w*camW/w,foot=dst.h*32/h;
        glEnable(GL_SCISSOR_TEST);
        glScissor(dst.x+bar,bottom,dst.w-bar,dst.h);drawSurface();
        glScissor(dst.x,bottom,bar,foot);drawSurface();
        glDisable(GL_SCISSOR_TEST);
      }
    }else
#endif
    drawSurface();
    glUseProgram(prev);SDL_GL_UnbindTexture(texture);glPopAttrib();
    (void)ww;
}
#include "effects.inc"
