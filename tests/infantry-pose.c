// Standalone pose checks. No game data or GPU required.
#include <stdio.h>
#include <assert.h>
#include "../studio/personnel_pose.h"

static float gap(const AUJoint *a,const AUJoint *b){
    float dx=a->m[12]-b->m[12],dy=a->m[13]-b->m[13],dz=a->m[14]-b->m[14];
    return sqrtf(dx*dx+dy*dy+dz*dz);
}
static void checkEyes(int id,float seed){
    int closed=0,open=0;
    for(int frame=0;frame<360;frame++){
        AUPalette p;
        float t=frame/60.f;
        auPersonPose(&p,id,0,t,t,0,0,seed);
        const AUJoint *head=&p.joint[AU_HEAD],*lids=&p.joint[AU_ACCENT];
        // The lids translate in head space while the head turns.
        for(int k=0;k<12;k++)assert(fabsf(head->m[k]-lids->m[k])<.0001f);
        float d=gap(head,lids);
        assert(d<.48f);
        closed+=d>.44f;
        open+=d<.001f;
    }
    assert(closed>0&&closed<22&&open>325);
}
int main(void){
    int actors=0;
    for(int id=AU_P_E1;id<AU_P_END;id++){
        if(auBeast(id).hip>0||id==AU_P_DLPH||id==AU_P_SQD)continue;
        actors++;
        for(int n=0;n<32;n++){
            float seed=n/31.f;
            if(id==AU_P_E1||id==AU_P_E2||auFacialRig(id))checkEyes(id,seed);
            for(int seq=0;seq<=41;seq++){
                AUPalette p;
                float t=seq*.237f+seed;
                auPersonPose(&p,id,seq,seed,t,t*20,seed,seed);
                for(int k=0;k<AU_BONES;k++)
                    for(int v=0;v<16;v++)assert(isfinite(p.joint[k].m[v]));
                // Both hands must stay registered with the carried prop.
                if(auStyle(id)==AU_CARRY){
                    for(int hand=AU_LHAND;hand<=AU_RHAND;hand++)
                        for(int v=0;v<16;v++)
                            assert(fabsf(p.joint[hand].m[v]-p.joint[AU_PROP].m[v])<.0001f);
                }
            }
        }
    }
    assert(actors==55);
    printf("%d rigs, 32 variations and 42 sequences passed.\n",actors);
}
