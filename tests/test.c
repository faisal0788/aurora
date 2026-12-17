#include "aurora.h"
#include <stdlib.h>
#include <stdio.h>
void testSky(const char *cmd);
static int stage, last=-1;
static unsigned start;
void test_frame(SDL_Renderer *r,int w,int h,const uint8_t *px,int sw,int sh,int pitch,int bpp){
    // Test builds only. Count whole presentation intervals including the
    // simulation and swap. Screenshots and loading stay outside the sample.
    static Uint64 times[4096];
    static unsigned measured;
    if(measured){
        if(page!=0xffff || measured>=sizeof times/sizeof times[0])exit(9);
        times[measured++]=SDL_GetPerformanceCounter();
    }
    if(last!=page){
        fprintf(stderr,"[test] page %x %dx%d at %u\n",page,w,h,SDL_GetTicks());
        last=page; start=SDL_GetTicks();
    }
    const char *file=getenv("STEPS");
    if(!file)return;
    FILE *f=fopen(file,"r"); if(!f)return;
    char s[100],cmd[60];int i=0,p,delay;
    while(fgets(s,sizeof s,f)&&i++<stage){}
    fclose(f);
    if(i<=stage || sscanf(s,"%x %d %59s",&p,&delay,cmd)!=3||page!=p||SDL_GetTicks()-start<(unsigned)delay)return;
    // A match can finish as soon as the last yard falls. End a combat
    // sample on the effect itself, before the results screen or a readback.
    if(!strncmp(cmd,"measured+",9)){
        if(!cueReady(cmd+9)){
            if(SDL_GetTicks()-start>20000){fprintf(stderr,"[test] missing %s\n",cmd+9);exit(8);}
            return;
        }
        cmd[8]=0;
    }
    if(cmd[0]=='!'&&cmd[1]=='+'){
        if(!cueReady(cmd+2)){
            // A production cycle spans many more ticks than an effect.
            unsigned timeout=!strcmp(cmd+2,"dispatch")?24500:11000;
            if(SDL_GetTicks()-start>timeout){fprintf(stderr,"[test] missing %s\n",cmd);exit(8);}
            return;
        }
        memmove(cmd+1,cmd+2,strlen(cmd+2)+1);
    }
    if(!strncmp(cmd,"!cargo-",7)){
        float threshold=atoi(cmd+7)*.01f;
        int ok=0;
        for(int j=0;j<live_count;j++){
            Actor *a=live+j;
            if(!a->capacity||!a->localSelection)continue;
            if(threshold>0?a->load>=threshold:a->load==0){
                fprintf(stderr,"[cargo] %s %s %.3f %.3f %d\n",cmd+1,a->name,a->load,a->bedFill,a->capacity);
                ok=1;break;
            }
        }
        if(!ok){
            if(SDL_GetTicks()-start>58000){fprintf(stderr,"[test] missing %s\n",cmd);exit(8);}
            return;
        }
    }
    // Deployment length is measured in host ticks. Under GPU contention
    // the wall-clock delay can expire before a clickable yard exists.
    if(!strcmp(cmd,"yard")){
        int ready=0;
        for(int j=0;j<live_count;j++){
            Actor *a=&live[j];
            if(a->role==2&&a->model>=50&&a->model<=52&&a->ownStructure&&a->hasPick&&a->build>.95f)ready=1;
        }
        if(!ready&&SDL_GetTicks()-start<9500)return;
    }
    if(!strcmp(cmd,"waitBuilt")&&!isReady()&&SDL_GetTicks()-start<((getenv("AURORA_MATCH_TRACE")||getenv("AURORA_UI_TRACE"))?76000u:32000u))return;
    if(!strcmp(cmd,"placeEast")||!strcmp(cmd,"placeWest")){
        int result=testPlace(w,h,!strcmp(cmd,"placeEast"));
        if(result<0||SDL_GetTicks()-start>10500)exit(7);
        if(!result)return;
        stage++;start=SDL_GetTicks();return;
    }
    fprintf(stderr,"[test] %d %s %ums\n",stage,cmd,SDL_GetTicks()-start);
    if(!strcmp(cmd,"measure")){
        measured=1;
        times[0]=SDL_GetPerformanceCounter();
    }else if(!strcmp(cmd,"measured")){
        if(measured<3)exit(9);
        fprintf(stderr,"[intervals] %d %d %llu",w,h,(unsigned long long)SDL_GetPerformanceFrequency());
        for(unsigned n=1;n<measured;n++)
            fprintf(stderr," %llu",(unsigned long long)(times[n]-times[n-1]));
        fprintf(stderr,"\n");
        measured=0;
    }else if(!strncmp(cmd,"sky",3))testSky(cmd);
    else if(!strcmp(cmd,"toggle")){
        SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.scancode=SDL_SCANCODE_F8;ev.key.keysym.mod=KMOD_CTRL;
        SDL_PushEvent(&ev);ev.type=SDL_KEYUP;SDL_PushEvent(&ev);
    }else if(!strcmp(cmd,"pick")||!strcmp(cmd,"move")){
        orbitClick(w,h,!strcmp(cmd,"move"));
    }else if(!strcmp(cmd,"ctrlDown")||!strcmp(cmd,"ctrlUp")){
        SDL_Event ev={0};ev.type=!strcmp(cmd,"ctrlDown")?SDL_KEYDOWN:SDL_KEYUP;
        ev.key.keysym.scancode=SDL_SCANCODE_LCTRL;
        ev.key.keysym.mod=ev.type==SDL_KEYDOWN?KMOD_LCTRL:0;
        SDL_PushEvent(&ev);
    }else if(!strcmp(cmd,"windowClose")){
        SDL_Event close={.type=SDL_QUIT};
        if(SDL_PushEvent(&close)!=1)exit(7);
    }else if(!strcmp(cmd,"mcv"))orbitClick(w,h,2);
    else if(!strcmp(cmd,"truck"))orbitClick(w,h,11);
    else if(!strcmp(cmd,"edgeLeft")||!strcmp(cmd,"edgeRight")){
        // A burst of motion events ending a few physical pixels inside the edge.
        SDL_Event e={0};e.type=SDL_MOUSEMOTION;e.motion.y=h/2;
        for(int j=0;j<64;j++){
            e.motion.x=!strcmp(cmd,"edgeLeft")?65-j:w-66+j;
            SDL_PushEvent(&e);
        }
    }else if(!strcmp(cmd,"pan")||!strcmp(cmd,"fastPan")){
        SDL_SetModState(!strcmp(cmd,"pan")?KMOD_NONE:KMOD_LSHIFT);
        SDL_Event e={0};e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_MIDDLE;
        e.button.x=w/2;e.button.y=h/2;SDL_PushEvent(&e);
        e=(SDL_Event){0};e.type=SDL_MOUSEMOTION;e.motion.state=SDL_BUTTON_MMASK;
        e.motion.xrel=w/16;e.motion.x=w/2+w/16;e.motion.y=h/2;SDL_PushEvent(&e);
        e=(SDL_Event){0};e.type=SDL_MOUSEBUTTONUP;e.button.button=SDL_BUTTON_MIDDLE;
        e.button.x=w/2+w/16;e.button.y=h/2;SDL_PushEvent(&e);
    }
    else if(!strcmp(cmd,"trooper"))orbitClick(w,h,9);
    else if(!strcmp(cmd,"abortYard"))orbitClick(w,h,15);
    else if(!strcmp(cmd,"pickYard"))orbitClick(w,h,10);
    else if(!strcmp(cmd,"pickBarracks"))orbitClick(w,h,13);
    else if(!strcmp(cmd,"pickFactory"))orbitClick(w,h,14);
    else if(!strcmp(cmd,"yard"))orbitClick(w,h,3);
    else if(!strcmp(cmd,"farYard"))orbitClick(w,h,12);
    else if(!strcmp(cmd,"east"))orbitClick(w,h,4);
    else if(!strcmp(cmd,"west"))orbitClick(w,h,5);
    else if(!strcmp(cmd,"soldier"))orbitClick(w,h,6);
    else if(!strcmp(cmd,"nearEast"))orbitClick(w,h,7);
    else if(!strcmp(cmd,"nearWest"))orbitClick(w,h,8);
    else if(!strcmp(cmd,"waitBuilt")){if(!isReady())exit(5);}
    else if(!strcmp(cmd,"oldContact"))setenv("AURORA_OLD_CONTACT","1",1);
    else if(!strcmp(cmd,"newContact"))unsetenv("AURORA_OLD_CONTACT");
    else if(!strcmp(cmd,"voxel")){
        setenv("AURORA_VOXELS","1",1);
    }else if(!strcmp(cmd,"gpu")){
        unsetenv("AURORA_VOXELS");
    }else if(cmd[0]=='!'){
        if(getenv("AURORA_PICK_AUDIT")&&page==0xffff){
            if(!referenceView)checkPicks(cmd+1);
            else checkReference(cmd+1);
        }
        fprintf(stderr,"[test] snapshot %dx%d\n",w,h);
        if(page==0xffff&&bpp==16&&px){
            char ref[512];snprintf(ref,sizeof ref,"%s/%s-native.bmp",getenv("SNAPS"),cmd+1);
            SDL_Surface *original=SDL_CreateRGBSurfaceWithFormatFrom((void*)px,sw,sh,16,pitch,SDL_PIXELFORMAT_RGB565);
            if(!original||SDL_SaveBMP(original,ref)<0){fprintf(stderr,"[test] native capture failed\n");exit(3);}
            SDL_FreeSurface(original);
        }
        SDL_Surface *sf=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        SDL_RenderReadPixels(r,NULL,sf->format->format,sf->pixels,sf->pitch);
        char path[200];snprintf(path,sizeof path,"%s/%s.bmp",getenv("SNAPS"),cmd+1);SDL_SaveBMP(sf,path);SDL_FreeSurface(sf);
    } else if(cmd[0]=='#'){if(!strcmp(cmd,"#fixture"))pickGeometry();if(!strcmp(cmd,"#library"))checkLibrary();if(!strcmp(cmd,"#air"))checkAirShadows();fprintf(stderr,"[test] PASSED\n");exit(0);}
    else if(cmd[0]=='['||cmd[0]==']'){
        SDL_Event ev={0};int a,b;sscanf(cmd+1,"%d,%d",&a,&b);
        ev.type=SDL_MOUSEMOTION;ev.motion.x=a;ev.motion.y=b;SDL_PushEvent(&ev);
        ev.type=cmd[0]=='['?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;
        ev.button.button=1;ev.button.x=a;ev.button.y=b;SDL_PushEvent(&ev);
    }else if(cmd[0]=='*'||cmd[0]=='~'||cmd[0]=='>'||cmd[0]=='@'){
        SDL_Event ev={0};int a,b;sscanf(cmd+1,"%d,%d",&a,&b);
        // Replay the reviewer's positions relative to the initial MCV
        // at either spawn. Both views receive the exact same SDL input.
        if(cmd[0]=='@'){
            if(!testAnchorX)exit(6);
            a=testAnchorX+(a-495)*w/1920;b=testAnchorY+(b-507)*h/1080;
            fprintf(stderr,"[same-input] %d,%d logical %d,%d\n",a,b,a*1280/w,b*720/h);
        }
        ev.type=SDL_MOUSEMOTION;ev.motion.x=a;ev.motion.y=b;SDL_PushEvent(&ev);
        if(cmd[0]!='~'){ev.type=SDL_MOUSEBUTTONDOWN;ev.button.button=cmd[0]=='>'?3:1;ev.button.x=a;ev.button.y=b;SDL_PushEvent(&ev);ev.type=SDL_MOUSEBUTTONUP;SDL_PushEvent(&ev);}
    } else {
        SDL_Event ev={0};ev.type=SDL_KEYDOWN;
        const char *key=cmd;
        if(*key=='^'){
            ev.key.keysym.mod=KMOD_CTRL;
            if(*++key=='+'){ev.key.keysym.mod|=KMOD_SHIFT;key++;}
        }
        ev.key.keysym.scancode=SDL_GetScancodeFromName(key);
        SDL_PushEvent(&ev);ev.type=SDL_KEYUP;SDL_PushEvent(&ev);
    }
    stage++;start=SDL_GetTicks();
}
void test_input(void){if(getenv("AURORA_OFF"))enabled=0;}
