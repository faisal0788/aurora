// Local lens controls. A save is explicit, so a cinematic close-up cannot
// accidentally become the player's starting view. Keep tests isolated.
static float panRate=1,acceleration=1,pivotZ;
static int readLens=1,showRange;
static unsigned lensStatus;
static char lensMessage[80];
static void cameraNote(const char *message){
    lensStatus=modeUntil=SDL_GetTicks()+1950;
    SDL_strlcpy(lensMessage,message,sizeof lensMessage);
}
static void lensFile(int save){
#ifdef AU_TEST
    const char *dir=getenv("AURORA_TEST_PREFS");
    if(!dir||!*dir)return;
#else
    char *dir=SDL_GetPrefPath("Aurora","Meridian");
    if(!dir){if(save)cameraNote("Camera folder unavailable");return;}
#endif
    char file[1024];
    int length=snprintf(file,sizeof file,"%scamera-v1.txt",dir);
#ifndef AU_TEST
    SDL_free(dir);
#endif
    if(length<0||length>=(int)sizeof file)return;
    FILE *f=fopen(file,save?"w":"r");
    if(save){
        int ok=f&&fprintf(f,"%.5f %.5f %.5f %d %.3f %.3f\n",goal,remainderf(yawTarget,360),
            tiltTarget,perspective,panRate,acceleration)>0;
        if(f&&fclose(f))ok=0;
        cameraNote(ok?"Starting camera saved":"Cannot save starting camera");
    }else if(f){
        float m,r,t,s,a;int p;
        if(fscanf(f,"%f %f %f %d %f %f",&m,&r,&t,&p,&s,&a)==6&&m>=.75f&&m<=6&&
           r>=-180&&r<=180&&t>=18&&t<=72&&(p==0||p==1)&&s>=.5f&&s<=2&&a>=0&&a<=2){
            mag=goal=m;yaw=yawTarget=r;tilt=tiltTarget=t;perspective=p;
            panRate=s;acceleration=a;
        }
        fclose(f);
    }
#ifdef AU_TEST
    fprintf(stderr,"[lens] %s %.2f %.2f %.2f %d %.2f %.2f\n",save?"save":"load",
        goal,yawTarget,tiltTarget,perspective,panRate,acceleration);
#endif
}
static void panSetting(int direction,int inertia){
    if(inertia)acceleration=limit(acceleration+direction*.25f,0,2);
    else panRate=limit(panRate+direction*.25f,.5f,2);
    char msg[60];
    snprintf(msg,sizeof msg,"Pan speed %.0f%%   Acceleration %.0f%%",100*panRate,100*acceleration);
    cameraNote(msg);
}
// Track only groups assigned through normal controls during this match.
// Never consume the digit or guess a group from an unrelated selection.
static struct {int ids[128],n;} teams[10];
static int digit=-1,recall=-1;
static unsigned digitTime,recallTime;
static void groupKey(const SDL_Event *e){
    if(e->type==SDL_MOUSEWHEEL||e->type==SDL_MOUSEBUTTONDOWN){digit=recall=-1;return;}
    if(e->type!=SDL_KEYDOWN||e->key.repeat)return;
    int n=e->key.keysym.scancode-SDL_SCANCODE_1;
    unsigned now=SDL_GetTicks(),mods=e->key.keysym.mod;
    recall=-1;
    if((unsigned)n>=9||mods&(KMOD_ALT|KMOD_GUI|KMOD_SHIFT)){digit=-1;return;}
    if(mods&KMOD_CTRL){
        teams[n].n=mouseUI.members;
        memcpy(teams[n].ids,mouseUI.group,mouseUI.members*sizeof(int));
        digit=-1;
    }else{
        if(digit==n&&now-digitTime<=350&&teams[n].n){
            recall=n;recallTime=now;digit=-1;
        }else{digit=n;digitTime=now;}
    }
}
