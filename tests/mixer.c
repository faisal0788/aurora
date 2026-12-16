// Portable test with no game files, host device or audio output required.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../ambience.h"

static int16_t a[AU_RATE*2],b[AU_RATE*2];
static double power(const int16_t *pcm,int channel,int first,int end){
    double p=0;
    for(int i=first;i<end;i++)p+=pcm[2*i+channel]*pcm[2*i+channel];
    return sqrt(p/(end-first));
}
int main(void){
    AuStage s={0};AuMix m={0};
    auRender(&m,&s,a,AU_RATE);
    assert(!memcmp(a,b,sizeof a));
    for(int n=0;n<AU_BUSES;n++){
        s=(AuStage){0};
        auPlace(&s,n,.1f,1);
        m=(AuMix){0};
        auRender(&m,&s,a,AU_RATE);
        double left=power(a,0,0,AU_RATE),right=power(a,1,0,AU_RATE);
        assert(left>16&&left>1.6*right);
        AuMix split={0};
        for(int pos=0;pos<AU_RATE;){
            int count=AU_RATE-pos<623?AU_RATE-pos:623;
            auRender(&split,&s,b+pos*2,count);pos+=count;
        }
        assert(!memcmp(a,b,sizeof a));
        s=(AuStage){0};
        auPlace(&s,n,.9f,1);
        auRender(&m,&s,b,AU_RATE);
        assert(power(b,1,5000,AU_RATE)>power(b,0,5000,AU_RATE)*1.6);
    }
    s=(AuStage){0};
    for(int side=0;side<3;side++){
        m=(AuMix){0};
        auCue(&m,AU_CLICK,.5f,1,0,side);
        auRender(&m,&s,a,AU_RATE);
        assert(power(a,0,0,900)>100&&!power(a,0,3000,AU_RATE));
        assert(!side||memcmp(a,b,sizeof a));
        memcpy(b,a,sizeof a);
    }
    m=(AuMix){0};
    auCue(&m,AU_THUNDER,.35f,1,1,0);
    auRender(&m,&s,a,AU_RATE);
    assert(!power(a,0,0,16000)&&power(a,0,18000,AU_RATE)>100);
    for(int n=0;n<512;n++){
        auPlace(&s,n%AU_BUSES,.5f,1);
        auCue(&m,n&1?AU_BOOM:AU_CRASH,.5f,1.8f,0,0);
    }
    auRender(&m,&s,a,AU_RATE);
    int peak=0;
    for(int j=0;j<2*AU_RATE;j++)if(abs(a[j])>peak)peak=(int)abs(a[j]);
    assert(peak>500&&peak<10300);
    printf("%d stereo buses, chunk continuity, three factions, delayed thunder and 512 inputs passed. Peak %d/32767\n",AU_BUSES,peak);
}
