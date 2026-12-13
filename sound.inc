// Independent stereo layer. The host owns the device and the master volume.
// Only actors that made it through the visible-frame test contribute.
static int soundId=-1;
static unsigned retryAudio,noiseSeed=0x725cf1;
static float gain[2][5],windLP[2],rumble[2],rainLP[2],clickEnv,enginePhase,whirrPhase;
static unsigned lastClick,playedSamples;
static float hiss(void){
    noiseSeed=1664525u*noiseSeed+1013904223u;
    return (int)(noiseSeed>>8)*(1.f/8388608.f)-1;
}
static void stopSound(void){
    if(soundId>=0)hle_audio_stream_close(soundId);
    soundId=-1;memset(gain,0,sizeof gain);clickEnv=0;lastClick=0;
}
static void soundScene(unsigned now){
    if(!ambience){stopSound();return;}
    if(soundId<0){
        if((int)(now-retryAudio)<0)return;
        soundId=hle_audio_stream_open(22050,2);
        retryAudio=now+3000;
        if(soundId<0)return;
    }
    int count=2205-hle_audio_stream_queued(soundId);
    if(count<=0)return;
    if(count>2205)count=2205;
    float demand[2][5]={{0}};
    float speed=0,weight=0;
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role!=0&&a->role!=2&&a->role!=3)continue;
        float x=Xw(a->sx)/camW,y=Yw(a->sy)/camH;
        if(flight){WorldPoint pos=project3(actorPos(a));x=pos.x/(2*centerX);y=pos.y/(2*centerY);}
        if(x<0||x>1||y<0||y>1)continue;
        float d=limit((.33f+.42f*y)*sqrtf(mag),0,1.4f);
        for(int c=0;c<2;c++){
            float f=d*sqrtf(c?x:1-x);
            if(a->role==2)demand[c][2]+=f;
            else{
                demand[c][0]+=f*(.24f+.76f*a->velocity);
                demand[c][1]+=f*a->velocity;
            }
        }
        if(a->role!=2){speed+=d*a->velocity;weight+=d;}
    }
    for(int c=0;c<2;c++){
        for(int j=0;j<3;j++)demand[c][j]=1-expf(-demand[c][j]);
        demand[c][3]=.82f+.3f*(weather==2);
        demand[c][4]=wetness;
    }
    if(clicked&&lastClick!=clicked){lastClick=clicked;clickEnv=1;}
    int16_t pcm[4410];
    float hz=42+34*speed/fmaxf(.1f,weight);
    for(int i=0;i<count;i++){
        enginePhase+=hz*(6.2831853f/22050);
        if(enginePhase>6.2831853f)enginePhase-=6.2831853f;
        whirrPhase+=6.2831853f*(58.f/22050);
        if(whirrPhase>6.2831853f)whirrPhase-=6.2831853f;
        float t=(playedSamples++%2205000)/22050.f;
        float engine=510*sinf(enginePhase)+193*sinf(2*enginePhase+.73f)+68*sinf(5*enginePhase);
        float hum=(215*sinf(whirrPhase)+94*sinf(2*whirrPhase))*(1+.14f*sinf(t*2.7f));
        float click=clickEnv*1070*sinf(t*6.2831853f*862);
        clickEnv*=.9951f;
        float breeze=1+.31f*sinf(.879646f*t)+.12f*sinf(2.2f*t);
        for(int c=0;c<2;c++){
            float n=hiss(),*g=gain[c];
            windLP[c]+=.029f*(n-windLP[c]);
            rumble[c]+=.068f*(n-rumble[c]);
            rainLP[c]+=.56f*(n-rainLP[c]);
            for(int j=0;j<5;j++)g[j]+=.0011f*(demand[c][j]-g[j]);
            float out=click+engine*g[0]+rumble[c]*1280*g[1]+hum*g[2]
                +windLP[c]*798*breeze*g[3]+rainLP[c]*522*g[4];
            pcm[i*2+c]=(int16_t)out;
        }
    }
    hle_audio_stream_push(soundId,pcm,count);
#ifdef AU_TEST
    static FILE *solo;
    if(!solo&&getenv("AURORA_SOUND_RECORD"))solo=fopen(getenv("AURORA_SOUND_RECORD"),"wb");
    if(solo)fwrite(pcm,4,count,solo);
#endif
}
