// Include studio/personnel_pose.h and then this file after uni() in world.inc.
// These functions only observe the captured actor. All passes sample the same time.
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
    if(motion&&a->anim<=4&&a->anim!=2&&!a->fallen&&a->mesh!=AU_P_DLPH&&
       a->mesh!=AU_P_SQD&&auBeast(a->mesh).hip<=0&&auStyle(a->mesh)!=AU_THRONE){
        float lean=limit(-.36f*a->lean,-.12f,.12f)*a->velocity;
        float flinch=sinf(3.14159265f*a->pulse)*a->pulse;
        if(fabsf(lean)+flinch>.001f){
            AUJoint upper=auPivot(auIdent(),2,lean,0,0,10);
            upper=auPivot(upper,0,.24f*flinch,0,0,10);
            for(int n=AU_CHEST;n<AU_FRONT;n++)pose->joint[n]=auCompose(upper,pose->joint[n]);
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
