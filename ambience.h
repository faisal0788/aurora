#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>

// A stereo stem mixed by the host alongside the original voices and score.
// Everything here runs on the presentation thread. Time is measured in PCM
// frames, independent of rendering cadence and the simulation's random seed.
enum { AU_RATE=22050, AU_BLOCK=2205, AU_VOICES=12 };
enum AuBus { TRACKS, WHEELS, HAUL, ROTOR, TURBINE, MARINE, DRIVE, FACTORY,
             HYDRAULICS, POWER_HUM, BREEZE, LEAVES, SHORE, RAINFALL, AU_BUSES };
enum AuCue { AU_CLICK, AU_CRASH, AU_THUNDER, AU_BOOM };
typedef struct {float level[2][AU_BUSES],motion,weight;} AuStage;
typedef struct {
    int kind,age,length;
    float left,right,gain,decay,phase,pitch,atone,low,crack;
} AuVoice;
typedef struct {
    float level[2][AU_BUSES],filter[2][5],phase[12],rpm;
    AuVoice voice[AU_VOICES];
    uint32_t seed;
} AuMix;
static float auNoise(AuMix *m){
    m->seed=1664525u*m->seed+1013904223u;
    return (m->seed>>8)*(1.f/8388608.f)-1;
}
static float auFilter(float *y,float x,float a){*y+=a*(x-*y);return *y;}
static float auCycle(float *p,float hz){
    *p+=hz/AU_RATE;
    *p-=(*p>=1);
    return *p;
}
static float auSin(float p){return sinf(6.28318531f*p);}
static void auPlace(AuStage *s,int bus,float x,float strength){
    s->level[0][bus]+=strength*sqrtf(1-x);
    s->level[1][bus]+=strength*sqrtf(x);
}
static void auCue(AuMix *m,int kind,float pan,float strength,float range,int side){
    // One reserved interface channel. Prefer a quiet tail over a new attack.
    AuVoice *v=m->voice;
    if(kind!=AU_CLICK){
        v++;
        for(int j=2;j<AU_VOICES;j++)if(m->voice[j].gain<v->gain)v=m->voice+j;
        if(v->gain>strength)return;
    }
    float duration=kind==AU_CLICK?.125f:kind==AU_CRASH?.85f:kind==AU_BOOM?1.95f:3.5f;
    float wait=kind==AU_THUNDER?.12f+.65f*range:kind==AU_CLICK?0:.055f*range;
    *v=(AuVoice){.kind=kind,.age=-(int)(wait*AU_RATE),.length=(int)(duration*AU_RATE),
        .left=sqrtf(1-pan),.right=sqrtf(pan),.gain=strength,.decay=expf(-6.f/(duration*AU_RATE)),
        .pitch=kind==AU_CLICK?(side==1?420:side==2?683:925):kind==AU_CRASH?103:kind==AU_THUNDER?39:63,
        .atone=kind==AU_CLICK?(side==1?.75f:side==2?1.498f:1.26f):.64f-.54f*range};
}
static void auVoices(AuMix *m,float *out){
    for(int j=0;j<AU_VOICES;j++){
        AuVoice *v=m->voice+j;
        if(!v->gain||v->age++<0)continue;
        float t=v->age/(float)AU_RATE,y;
        if(v->kind==AU_CLICK){
            float p=auCycle(&v->phase,v->pitch*(t<.031f?1.f:v->atone));
            y=(auSin(p)+.26f*auSin(p*2)+.07f*auNoise(m))*1800;
        }else{
            float n=auNoise(m);
            float snap=auFilter(&v->crack,n,v->atone);
            float body=auFilter(&v->low,n,.046f);
            float roll=v->kind==AU_THUNDER?(.69f+.31f*auSin(3.5f*t))*(.8f+.2f*auSin(5.9f*t)):1.f;
            float p=auCycle(&v->phase,v->pitch*(.64f+.73f/(1+18*t)));
            y=roll*(11700*body+3850*snap/(1+30*t)+1670*auSin(p)/(1+8*t));
        }
        y*=v->gain*fminf(1,t*450);
        out[0]+=y*v->left;out[1]+=y*v->right;
        v->gain=v->age<v->length?v->gain*v->decay:0;
    }
}
static void auRender(AuMix *m,const AuStage *s,int16_t *pcm,int frames){
    float target[2][AU_BUSES],rpm=s->motion/fmaxf(.001f,s->weight);
    for(int c=0;c<2;c++)for(int j=0;j<AU_BUSES;j++){
        float x=s->level[c][j];
        // Soft saturation keeps the average level bounded in large battles.
        target[c][j]=x/(1+.73f*x);
    }
    for(int i=0;i<frames;i++){
        auFilter(&m->rpm,rpm,.00064f);
        float *p=m->phase;
        float diesel=auCycle(p,40+33*m->rpm),wheel=auCycle(p+1,83+79*m->rpm);
        float blade=auCycle(p+2,17+6*m->rpm),jet=auCycle(p+3,388+310*m->rpm);
        float shaft=auCycle(p+4,57.7f),gear=auCycle(p+5,2.16f);
        float tide=auCycle(p+6,.171f),gust=auCycle(p+7,.115f),surf=auCycle(p+8,.252f);
        float shimmer=auCycle(p+9,132.2f),motor=auCycle(p+10,115+31*auSin(gear));
        float clank=auCycle(p+11,8+21*m->rpm);
        float ebb=.56f+.32f*auSin(tide)+.12f*auSin(surf),air=.73f+.25f*auSin(gust);
        float pulse=1.f/(1+34*gear),links=1.f/(1+17*clank);
        float track=506*auSin(diesel)+215*auSin(2*diesel+.16f)+97*auSin(5*diesel);
        float tires=308*auSin(wheel)+128*auSin(2*wheel);
        float thump=auSin(blade),flutter=(.5f+.5f*thump);
        float rotor=405*auSin(4*blade)+230*auSin(7*blade);
        float fan=252*auSin(jet)+116*auSin(jet*2);
        float hum=169*auSin(shaft)+85*auSin(shaft*2);
        float whine=312*auSin(motor)+81*auSin(2*motor);
        float hover=287*auSin(shimmer)+142*auSin(2*shimmer+.08f*thump);
        float out[2]={0};
        auVoices(m,out);
        for(int c=0;c<2;c++){
            float *g=m->level[c],*f=m->filter[c];
            for(int j=0;j<AU_BUSES;j++){
                auFilter(g+j,target[c][j],.00115f);
                if(g[j]<1.e-7f)g[j]=0;
            }
            float n=auNoise(m),lo=auFilter(f,n,.031f),wash=auFilter(f+1,n,.139f);
            float hiss=auFilter(f+2,n,.64f)-wash;
            float wind=auFilter(f+3,auNoise(m),.045f),rustle=auFilter(f+4,auNoise(m),.36f);
            float y=out[c]+g[TRACKS]*(track+links*1440*wash)+g[WHEELS]*(tires+386*wash)
                +g[HAUL]*(track+hum+900*lo)+g[ROTOR]*(rotor+flutter*flutter*2350*wash)
                +g[TURBINE]*(fan+1354*wash+359*hiss)+g[MARINE]*(hum+531*lo+396*rustle)
                +g[DRIVE]*hover+g[FACTORY]*(whine*.62f+pulse*(1685*rustle+822*hum/215))
                +g[HYDRAULICS]*(whine+616*hiss+698*wash)+g[POWER_HUM]*hum
                +g[BREEZE]*wind*air*1080+g[LEAVES]*(air*air*rustle*551)
                +g[SHORE]*ebb*(2037*wash+534*rustle+520*ebb*hiss)+g[RAINFALL]*795*hiss;
            // Leave headroom for the original game even on a simultaneous burst.
            pcm[i*2+c]=(int16_t)(y/(1.f+fabsf(y)/10300.f));
        }
    }
}
