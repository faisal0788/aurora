// Presentation-only audio. Observe the same camera, visible actors and
// confirmed events as the image. Never follow simulation pointers here.
#include "ambience.h"
static AuMix battlefieldMix;
static int soundId=-1;
static unsigned retryAudio,lastClick,heardBlast,heardSky;
static void stopSound(void){
    if(soundId>=0)hle_audio_stream_close(soundId);
    soundId=-1;memset(&battlefieldMix,0,sizeof battlefieldMix);
    lastClick=clicked;heardBlast=blastHead;heardSky=superHead;
}
static float auDistance(float x,float y){
    // Depth and distance to the viewport centre both affect the rolloff.
    float dx=2*x-1,dy=2*y-1;
    return limit(.26f/sqrtf(fmaxf(.18f,mag))+.25f*(dx*dx+dy*dy)+.28f*(.5f-y),0,1);
}
static void auImpact(AuMix *mix,int kind,WorldPoint p,float energy){
    if(!flight||atXY(p.x,p.y).visibility!=255)return;
    WorldPoint v=project3(p);
    float x=v.x/(2*centerX),y=v.y/(2*centerY);
    if(x<0||y<0||x>=1||y>=1||1-v.z*invDistance<=.01f)return;
    float d=auDistance(x,y);
    auCue(mix,kind,.04f+.92f*x,energy*(1-.81f*d),d,0);
}
static void soundEvents(AuMix *mix,unsigned now){
    if(clicked&&lastClick!=clicked){
        lastClick=clicked;
        if(now-clicked<180)auCue(mix,AU_CLICK,.5f,.93f,0,displayed.side);
    }
    // Read ring entries at most once, including on a wrapped counter or a
    // camera cut. Muting, losing focus or loading must never replay a burst.
    unsigned n=blastHead-heardBlast;
    if(n>64)n=64;
    while(n){
        Blast *b=&blasts[(blastHead-n--)%64];
        if(b->radius>5&&now-b->when<180)
            auImpact(mix,AU_CRASH,b->p,b->radius>40?1.19f:.72f);
    }
    heardBlast=blastHead;
    n=superHead-heardSky;
    if(n>48)n=48;
    while(n){
        SuperFx *e=&supers[(superHead-n--)%48];
        if(now-e->when>200)continue;
        if(e->kind==SW_BOLT)auImpact(mix,AU_THUNDER,e->p,1.34f);
        if(e->kind==SW_NUKE)auImpact(mix,AU_BOOM,e->p,2.1f);
    }
    heardSky=superHead;
}
static int motorBus(int model){
    switch(model){
    case 4:case 5:case 6:case 8:case 9:return HAUL;
    case 10:case 14:case 15:case 16:case 18:case 19:return WHEELS;
    case 20:case 23:return TURBINE;
    case 21:case 22:case 24:return ROTOR;
    case 25:return DRIVE;
    case 26:case 27:case 28:case 29:return MARINE;
    default:return TRACKS;
    }
}
static void soundField(AuStage *s){
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role==1||(flight&&!a->submitted)||a->health<=0)continue;
        float x,y;
        if(flight){
            WorldPoint p=actorPos(a),v=project3(p);
            if(1-v.z*invDistance<=.01f||atXY(p.x,p.y).visibility!=255)continue;
            x=v.x/(2*centerX);y=v.y/(2*centerY);
        }else{
            x=Xw(a->sx)/camW;y=Yw(a->sy)/camH;
        }
        if(x<0||y<0||x>=1||y>=1)continue;
        float weight=(1-.85f*auDistance(x,y))*limit(sqrtf(mag),.5f,1.5f);
        if(a->role==4){
            auPlace(s,LEAVES,x,weight*.18f);
        }else if(a->role==2){
            float active=weight*(1-a->powerLoss);
            auPlace(s,POWER_HUM,x,.37f*active);
            if(a->ownStructure)auPlace(s,FACTORY,x,active*(a->workRate+a->unloading));
            float extend=a->build<1?.36f+2.7f*a->build*(1-a->build):0;
            auPlace(s,HYDRAULICS,x,weight*(extend+3.2f*a->gate*(1-a->gate)));
        }else if(a->model>=0&&a->model<30){
            int bus=motorBus(a->model);
            float speed=limit(a->velocity,0,1);
            float energy=.13f+.87f*speed;
            if(bus==TURBINE||bus==ROTOR)energy=fmaxf(energy,a->air>1?.83f:.42f*a->rotorPower);
            auPlace(s,bus,x,weight*energy);
            s->motion+=weight*energy*speed;s->weight+=weight*energy;
        }
    }
    // Sample a small grid of the actual view, including camera rotation,
    // perspective, zoom and elevation. Only exposed sea cells make surf.
    if(flight&&landLive->ready){
        for(int y=0;y<6;y++)for(int x=0;x<9;x++){
            float u=(x+.5f)/9.f,v=(y+.5f)/6.f;
            WorldPoint p=pickGround((2*u-1)*centerX/mag,(2*v-1)*centerY/mag,
                focus.x,focus.y,focus.z,ca,sa,si,co,invDistance);
            LandCell cell=atXY(p.x,p.y);
            if(cell.visibility==255&&cell.exists&&cell.material==2)
                auPlace(s,SHORE,u,.111f*(1-.74f*auDistance(u,v)));
        }
    }
    for(int c=0;c<2;c++){
        s->level[c][BREEZE]=.7f+.47f*(weather==2);
        s->level[c][RAINFALL]=fmaxf(wetness,stormLive?.88f:0);
    }
}
static void soundScene(unsigned now){
    if(!ambience){stopSound();return;}
    if(soundId<0){
        if((int)(now-retryAudio)<0)return;
        soundId=hle_audio_stream_open(AU_RATE,2);
        if(soundId<0){retryAudio=now+3000;return;}
        retryAudio=0;
    }
    int count=AU_BLOCK-hle_audio_stream_queued(soundId);
    if(count<=0)return;
    if(count>AU_BLOCK)count=AU_BLOCK;
    AuStage stage={0};
    soundField(&stage);
    soundEvents(&battlefieldMix,now);
    int16_t pcm[AU_BLOCK*2];
    auRender(&battlefieldMix,&stage,pcm,count);
    hle_audio_stream_push(soundId,pcm,count);
#ifdef AU_TEST
    static FILE *solo;
    if(!solo&&getenv("AURORA_SOUND_RECORD"))solo=fopen(getenv("AURORA_SOUND_RECORD"),"wb");
    if(solo)fwrite(pcm,4,count,solo);
#endif
}
