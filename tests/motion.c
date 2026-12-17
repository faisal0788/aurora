// cc -O2 -Wall -Wextra tests/motion.c -lm -o work/motion && work/motion
#include "../studio/blend_pose.h"
#include "../studio/dynamics.h"
#include <assert.h>
#include <stdio.h>
static void rotations(void){
    for(int i=0;i<360;i++){
        AUJoint a=auPivot(auIdent(),i%3,.31f*i,2,4,1),b=auPivot(auIdent(),(i+1)%3,.47f*i,0,4,6);
        AUJoint mid=auInterpolateJoint(a,b,.5f),same=auInterpolateJoint(b,b,.6f);
        for(int k=0;k<16;k++)assert(fabsf(same.m[k]-b.m[k])<.00001f);
        for(int j=0;j<3;j++)for(int k=0;k<3;k++){
            float d=0;
            for(int n=0;n<3;n++)d+=mid.m[j*4+n]*mid.m[k*4+n];
            assert(fabsf(d-(k==j))<.00001f);
        }
    }
    AUPoseHistory h={0};AUPalette a,b,c;
    auPersonPose(&a,AU_P_E1,0,0,0,0,0,0);
    auPersonPose(&b,AU_P_E1,3,.2f,.2f,12,1,0);
    c=b;
    auTransition(&h,&a,21,777,AU_P_E1,0,0);
    auTransition(&h,&b,30,777,AU_P_E1,3,0);
    assert(!memcmp(&a,&b,sizeof a));
    b=c;auTransition(&h,&b,70,777,AU_P_E1,3,0);
    assert(memcmp(&b,&a,sizeof a)&&memcmp(&b,&c,sizeof b));
    auTransition(&h,&c,71,777,AU_P_E1,27,0);
    assert(!memcmp(&b,&c,sizeof b));
    b=a;auTransition(&h,&b,72,778,AU_P_E1,27,0);assert(!memcmp(&a,&b,sizeof a));
}
static AURide simulate(int kind,int hz){
    AURide ride={0};
    for(int n=0;n<2*hz;n++){
        float t=(n+.5f)/hz;
        auRide(&ride,kind,1.f/hz,auSmooth(t*3)*auSmooth((2-t)*2),sinf(3*t)*.25f,
               .21f,18*auSmooth(t),t*40,t,1);
        assert(isfinite(ride.spring)&&fabsf(ride.spring)<2);
    }
    return ride;
}
static void gallop(int id){
    AUBeast b=auBeast(id);
    int flight=0;
    float last[4]={0};
    int contact[4]={0};
    for(int k=0;k<160;k++){
        AUPalette p;
        float travel=k*(1.61f*b.hip/160);
        auPersonPose(&p,id,3,1,1,travel,.97f,0);
        int planted=0;
        for(int leg=0;leg<4;leg++){
            float x=(leg<2?1.f:-1.f)*(b.span+.03f*b.hip),z=.09f*b.hip;
            AUJoint a=auCompose(p.joint[auPaw(leg)],auTranslation(x,0,z));
            float h=a.m[14]-z;
            assert(h>=-.0001f);
            if(h<.0001f){
                if(contact[leg])assert(fabsf(last[leg]-a.m[12]-travel)<.0001f);
                last[leg]=a.m[12]+travel;planted++;
            }
            contact[leg]=h<.0001f;
        }
        if(!planted)flight++;
    }
    assert(flight>16&&flight<50);
}
static void supportFoot(void){
    // Transform the actual ankle pivot. Each planted boot must stay fixed
    // in world space across both a slow walk and a full run.
    const int people[]={AU_P_E1,AU_P_E2,AU_P_SHK,AU_P_ENGINEER};
    const float velocities[]={.13f,.22f,.37f,.57f,.98f};
    for(int r=0;r<4;r++)for(int k=0;k<5;k++)for(int side=0;side<2;side++){
        float first=0;
        int id=people[r];
        float stride=auSquadRig(id)||auFacialRig(id)||auStyle(id)==AU_CASE||auStyle(id)==AU_WALK?18.6f:20.f;
        for(int i=0;i<33;i++){
            float travel=stride*(.5f*side+i*.01f);
            AUPalette p;
            auPersonPose(&p,id,3,i/60.f,i/60.f,travel,velocities[k],0);
            AUJoint point=auCompose(p.joint[AU_LBOOT+side],
                                    auTranslation(-.32f+(side?-1.51f:1.51f),0,1.54f));
            if(!i)first=point.m[12]+travel;
            assert(fabsf(point.m[12]+travel-first)<.0001f);
            assert(fabsf(point.m[14]-1.54f)<.0001f);
        }
    }
    puts("Both planted boots hold position at five speeds on four rigs");
}
int main(void){
    supportFoot();
    rotations();
    int rates[]={30,60,120,144};
    for(int i=0;i<4;i++){
        int hz=rates[i];
        float peak=0;
        for(int j=0;j<hz;j++)peak=fmaxf(peak,auKick(j/(float)hz));
        assert(peak>.86f&&peak<1.1f&&auKick(0)==0&&auKick(.41f)<.01f);
        AURide landing={.height=30};
        float low=0;
        for(int n=1;n<=hz*2;n++){
            float t=(float)n/hz;
            auRide(&landing,20,1.f/hz,0,0,0,fmaxf(0,30-30*t),0,t,0);
            if(t>=1)low=fminf(low,landing.spring);
        }
        assert(low<-.12f&&low>-.86f&&fabsf(landing.spring)<.01f);
    }
    for(int i=0;i<AU_CLIPS;i++){
        float start[7]={0},end[7]={0},extent=0;
        auGesture(start,i,-.1f,1);auGesture(end,i,1.1f,1);
        for(int j=0;j<7;j++)assert(start[j]==end[j]);
        for(int f=0;f<100;f++){
            float sample[7]={0};auGesture(sample,i,.01f*f,1);
            for(int k=0;k<7;k++)extent=fmaxf(extent,fabsf(sample[k]));
        }
        assert(extent>.1f&&extent<3);
    }
    for(int id=AU_P_E1;id<AU_P_END;id++)if(auCanine(id))gallop(id);
    for(int k=0;k<30;k++){
        AURide x=simulate(k,60),y=simulate(k,120),z=simulate(k,144);
        assert(fabsf(x.spring-z.spring)<.04f&&fabsf(x.pitch-z.pitch)<.01f&&fabsf(x.bank-z.bank)<.01f);
        assert(fabsf(x.spring-y.spring)<.04f&&fabsf(x.pitch-y.pitch)<.01f&&fabsf(x.bank-y.bank)<.01f);
    }
    puts("60/120/144 Hz motion, gallop contact, rigid joint blending and interruptions passed");
}
