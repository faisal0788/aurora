// Include studio/personnel_pose.h and then this file after uni() in world.inc.
// These functions only observe the captured actor. All passes sample the same time.
static int auUsesPose(int slot){return slot>=AU_P_E1 && slot<AU_P_END;}
static void auActorPose(AUPalette *pose,const Actor *a){
    float elapsed=motion?a->animTime:.64f;
    float t=motion?frameStamp*.001f:0.f;
    float distance=motion?a->travel/fmaxf(.05f,a->scale):0.f;
    auPersonPose(pose,a->mesh,a->anim,elapsed,t,distance,motion?a->velocity:0.f,
                 ((a->id>>4)&31)*.032258f);
}
static void auUploadPose(int location,const Actor *a){
    if(!auUsesPose(a->mesh))return;
    AUPalette joints;
    auActorPose(&joints,a);
    glUniformMatrix4fv(location,AU_BONES,GL_FALSE,joints.joint[0].m);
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
