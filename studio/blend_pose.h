// Rigid cross-fades in presentation time. An interrupted transition starts
// from the last displayed pose, never from the target of the interrupted clip.
#pragma once
#include "personnel_pose.h"
typedef struct { float v[4]; } AURotation;
static inline AURotation auRotation(AUJoint pose){
    const float *m=pose.m;
    AURotation q;
    float *v=q.v, trace=m[0]+m[5]+m[10];
    if(trace>0){
        float s=2*sqrtf(1+trace);
        v[0]=(m[6]-m[9])/s;v[1]=(m[8]-m[2])/s;v[2]=(m[1]-m[4])/s;v[3]=.25f*s;
    }else{
        int i=m[0]>m[5]?0:1;
        if(m[10]>m[i*5])i=2;
        int j=(i+1)%3,k=(i+2)%3;
        float s=2*sqrtf(1+m[i*5]-m[j*5]-m[k*5]);
        v[i]=.25f*s;
        v[j]=(m[4*i+j]+m[4*j+i])/s;
        v[k]=(m[4*i+k]+m[4*k+i])/s;
        v[3]=(m[4*j+k]-m[4*k+j])/s;
    }
    return q;
}
static inline AUJoint auInterpolateJoint(AUJoint a,AUJoint b,float u){
    if(u<=0)return a;
    if(u>=1)return b;
    AURotation x=auRotation(a),y=auRotation(b);
    float v[4],d=0,len=0;
    for(int i=0;i<4;i++)d+=x.v[i]*y.v[i];
    for(int i=0;i<4;i++){
        v[i]=x.v[i]*(1-u)+y.v[i]*(d<0?-u:u);
        len+=v[i]*v[i];
    }
    float s=2.f/len;
    AUJoint r=auIdent();
    for(int i=0;i<3;i++){
        int j=(i+1)%3,k=(i+2)%3;
        r.m[5*i]=1-s*(v[j]*v[j]+v[k]*v[k]);
        r.m[i*4+j]=s*(v[i]*v[j]+v[k]*v[3]);
        r.m[j*4+i]=s*(v[i]*v[j]-v[k]*v[3]);
        r.m[12+i]=a.m[12+i]+u*(b.m[12+i]-a.m[12+i]);
    }
    return r;
}
typedef struct {
    unsigned seen,start,duration;
    int id,slot,sequence,valid;
    AUPalette from,last;
} AUPoseHistory;
static inline void auTransition(AUPoseHistory *h,AUPalette *pose,unsigned now,int id,int slot,int seq,int snap){
    if(snap||!h->valid||h->id!=id||h->slot!=slot||now-h->seen>220){
        h->duration=0;
    }else if(h->sequence!=seq){
        h->from=h->last;
        h->start=now;
        h->duration=(seq==2||seq==5||seq==6||seq==7||seq==27||seq==31)?136:
            (seq==4||seq==8||seq==29||seq==40||seq==41)?48:88;
    }
    if(now-h->start<h->duration){
        float u=auSmooth((now-h->start)/(float)h->duration);
        for(int k=0;k<AU_BONES;k++)pose->joint[k]=auInterpolateJoint(h->from.joint[k],pose->joint[k],u);
    }
    h->last=*pose;h->seen=now;h->sequence=seq;h->id=id;h->slot=slot;h->valid=1;
}
