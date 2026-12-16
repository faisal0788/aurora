// Standalone animal rig checks. Does not require a running game or graphics driver.
#include <assert.h>
#include <stdio.h>
#include "../studio/personnel_pose.h"

static void rigid(AUJoint a){
    for(int n=0;n<16;n++)assert(isfinite(a.m[n]));
    for(int i=0;i<3;i++)for(int j=i;j<3;j++){
        float dot=0;
        for(int k=0;k<3;k++)dot+=a.m[4*i+k]*a.m[4*j+k];
        assert(fabsf(dot-(i==j))<.0001f);
    }
    assert(a.m[3]==0&&a.m[7]==0&&a.m[11]==0&&a.m[15]==1);
}
static void attached(AUJoint base,AUJoint child,float x,float y,float z){
    AUJoint joint=auTranslation(x,y,z);
    AUJoint a=auCompose(base,joint),b=auCompose(child,joint);
    for(int k=12;k<15;k++)assert(fabsf(a.m[k]-b.m[k])<.0001f);
}
static void gait(int id){
    AUBeast b=auBeast(id);
    AUPalette p;
    for(int n=0;n<32;n++){
        // Follow one full stride. Opposite diagonal pairs have the same
        // height, and one pair remains planted throughout the stride.
        float u=n/32.f;
        auPersonPose(&p,id,3,u,u,u*1.61f*b.hip,.39f,0);
        float h[4];
        for(int leg=0;leg<4;leg++){
            // Sample the ankle pivot. The origin moves as the paw pitches.
            float x=(leg<2?1.f:-1.f)*(b.span+.03f*b.hip),z=.09f*b.hip;
            AUJoint ankle=auCompose(p.joint[auPaw(leg)],auTranslation(x,0,z));
            h[leg]=ankle.m[14]-z;
        }
        assert(fabsf(h[0]-h[3])<.0001f&&fabsf(h[1]-h[2])<.0001f);
        assert(fabsf(fminf(h[0],h[1]))<.0001f);
        if(n==8)assert(h[0]>.2f*b.hip);
        if(n==24)assert(h[1]>.2f*b.hip);
    }
}
int main(void){
    const int animals[]={AU_P_ADOG,AU_P_DOG,AU_P_YADOG,AU_P_YDOG,
        AU_P_COW,AU_P_CAML,AU_P_POLARB,AU_P_ALL,AU_P_DNOA,AU_P_DNOB,
        AU_P_DLPH,AU_P_SQD};
    for(size_t i=0;i<sizeof(animals)/sizeof(*animals);i++){
        int id=animals[i],earFlick=0;
        AUBeast b=auBeast(id);
        for(int frame=0;frame<240;frame++)for(int phase=0;phase<3;phase++){
            AUPalette p;
            float t=frame/60.f,speed=phase==1?1.f:0.f;
            auPersonPose(&p,id,phase==2?4:phase*3,t,t,20*t*speed,speed,.32f);
            AUJoint *j=p.joint;
            for(int n=0;n<AU_BONES;n++)rigid(j[n]);
            if(auCanine(id)){
                for(int n=0;n<2;n++)
                    attached(j[AU_HEAD],j[AU_FRONT+n],b.length+.87f,n?-1.14f:1.14f,b.hip+5.58f);
                if(!phase&&fabsf(j[AU_FRONT].m[6]-j[AU_SIDES].m[6])>.15f)earFlick++;
            }else if(id==AU_P_DLPH){
                attached(j[AU_CHEST],j[AU_TAIL],-7.76f,0,4.24f);
                attached(j[AU_TAIL],j[AU_FAN],-12.85f,0,3.13f);
                for(int n=0;n<2;n++)attached(j[AU_CHEST],j[n],4.13f,n?-2.17f:2.17f,3.77f);
            }else if(id==AU_P_SQD){
                for(int n=0;n<10;n++){
                    float a=6.28318530718f*n/10;
                    attached(j[AU_CHEST],j[n<6?n:n+3],3.12f,2.48f*cosf(a),5.146f+2.16f*sinf(a));
                }
            }
        }
        if(auCanine(id)){assert(earFlick>0);gait(id);}
    }
    puts("12 rigs passed pose, stride and attachment checks.");
}
