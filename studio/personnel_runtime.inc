// Include studio/personnel_pose.h and then this file after uni() in world.inc.
// These functions only observe the captured actor. All passes sample the same time.
#include "blend_pose.h"
static int auUsesPose(int slot){return slot>=AU_P_E1 && slot<AU_P_END;}
// Shadow, foot contact and colour passes share one pose for each live
// infantryman per presentation. Portraits use independent samples.
static const AUPalette *auActorPose(AUPalette *scratch,const Actor *a){
    static AUPalette cache[DRAW_LIST];
    static unsigned frames[DRAW_LIST];
    int index=a->poseIndex-1;
    AUPalette *pose=scratch;
    if((unsigned)index<DRAW_LIST&&a==live+index&&poseFrame){
        if(frames[index]==poseFrame)return cache+index;
        frames[index]=poseFrame;
        pose=cache+index;
    }
    float elapsed=motion?a->animTime:.64f;
    float t=motion?frameStamp*.001f:0.f;
    float distance=motion?a->travel/fmaxf(.05f,a->scale):0.f;
    auPersonPose(pose,a->mesh,a->anim,elapsed,t,distance,motion?a->velocity:0.f,
                 ((a->id>>4)&31)*.032258f);
    // Counterbalance a turn and recoil on observed damage. Keep feet planted
    // and leave animal, falling, prone and deployed poses to their own rigs.
    if(motion&&a->anim>=0&&a->anim<=4&&a->anim!=2&&!a->fallen&&!a->chute&&a->air<=0&&a->mesh!=AU_P_DLPH&&
       a->mesh!=AU_P_SQD&&auBeast(a->mesh).hip<=0&&auStyle(a->mesh)!=AU_THRONE){
        float lead=limit(a->lean*1.12f,-.42f,.42f)*(a->anim==4?0.f:1.f);
        float lean=-.39f*lead*a->velocity;
        if(fabsf(lead)+a->pulse>.001f){
            float hit[7]={0};
            auGesture(hit,AU_CLIP_RECOIL,1-a->pulse,1);
            // Turn the eyes first, then the shoulders. Feet, ground contact
            // and game heading still come from the same observed trajectory.
            float shock=a->pulse*(1.f-a->pulse)*4.f;
            float side=(a->id&32)?1.f:-1.f;
            AUJoint upper=auPivot(auIdent(),2,lean+hit[2]+side*.066f*shock,0,0,10);
            upper=auPivot(auPivot(upper,0,hit[0],0,0,10),1,hit[1]+.43f*lead,0,0,10);
            AUJoint nod=auPivot(auPivot(auIdent(),0,hit[3],.3f,0,19.1f),1,hit[4]+.66f*lead,.3f,0,19.1f);
            pose->joint[AU_HEAD]=auCompose(pose->joint[AU_HEAD],nod);
            pose->joint[AU_ACCENT]=auCompose(pose->joint[AU_ACCENT],nod);
            AUJoint arms=auPivot(auIdent(),0,hit[5],.51f,0,17.66f);
            if(auStyle(a->mesh)==AU_CARRY)for(int n=AU_LARM;n<=AU_PROP;n++)
                pose->joint[n]=auCompose(pose->joint[n],arms);
            for(int n=AU_CHEST;n<AU_FRONT;n++)pose->joint[n]=auCompose(upper,pose->joint[n]);
        }
    }
    if(motion&&a->mesh>=AU_P_E1&&a->historySlot>0&&a->historySlot<=HISTORY&&
       (unsigned)index<DRAW_LIST&&a==live+index){
        static AUPoseHistory states[HISTORY];
        // Quadrupeds have continuous procedural gaits and separate jaw, ear
        // and paw pivots. Blend humanoid action changes, never the fall itself.
        if(auBeast(a->mesh).hip<=0&&a->mesh!=AU_P_DLPH&&a->mesh!=AU_P_SQD)
            auTransition(&states[a->historySlot-1],pose,frameStamp,a->id,a->mesh,a->anim,
                         a->resetPose||a->fallen>0||a->chute);
        else if(auCanine(a->mesh)){
            float yaw=limit(-a->lean*.73f,-.34f,.34f);
            AUBeast dog=auBeast(a->mesh);
            AUJoint lead=auPivot(auIdent(),1,yaw,dog.length,0,dog.hip+3.5f);
            for(int k=0;k<AU_BONES;k++){
                if(k==AU_HEAD||k==AU_FRONT||k==AU_SIDES||k==AU_ACCENT)
                    pose->joint[k]=auCompose(lead,pose->joint[k]);
            }
        }
    }
    return pose;
}
static void auUploadPose(int location,const Actor *a){
    if(!auUsesPose(a->mesh))return;
    AUPalette joints;
    const AUPalette *pose=auActorPose(&joints,a);
    glUniformMatrix4fv(location,AU_BONES,GL_FALSE,pose->joint[0].m);
}
// Keep the original sidebar bounds for people. Frame long animals laterally.
static void auPortrait(const Actor *a,int w,int h,float *span,float *high,float *raise,float *yaw){
    if(!auUsesPose(a->mesh))return;
    int id=a->mesh;
    AUBeast b=auBeast(id);
    float length=b.hip>0?b.length*4.67f:0;
    if(id==AU_P_DLPH||id==AU_P_SQD)length=id==AU_P_SQD?65:57;
    if(id==AU_P_DNOA||id==AU_P_DNOB||id==AU_P_ALL)length=b.length*5.72f;
    if(length>0){
        *span=length;
        *high=fmaxf(24.f,length*h/w);
        *raise=b.hip>0?.5f*(b.hip+b.height):4.5f;
        if(id==AU_P_CAML||id==AU_P_DNOB)*raise=12.9f;
        *yaw=.56f;
    }else{
        *high=32.f;
        *span=*high*w/h;
        *raise=(id==AU_P_YURIPR?12.f:10.5f);
        *yaw=1.12f;
    }
}
