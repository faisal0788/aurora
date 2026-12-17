// Visual response to observed motion, in model units and seconds.
#pragma once
#include <math.h>
typedef struct {
    float spring,rate,speed,slope,bank,pitch,height,rpm,rotor,descent,compression,load;
    float pitchSpeed,bankSpeed,climbRate,rollRate;
} AURide;
static inline float auClampSigned(float x){return fminf(1.f,fmaxf(-1.f,x));}
// Exact underdamped response to a constant target over one presentation.
// Keep the angular rates across braking and steering reversals.
static inline void auSuspension(float *pos,float *rate,float goal,float dt,float f,float damping){
    float c=cosf(f*dt),s=sinf(f*dt),decay=expf(-damping*dt);
    float error=*pos-goal,b=(*rate+damping*error)/f;
    *pos=goal+decay*(error*c+b*s);
    *rate=decay*((f*b-damping*error)*c-(f*error+damping*b)*s);
}
static inline float auKick(float age){
    float t=fmaxf(0,age);
    return (1.f-expf(-t*97.f))*expf(-t*12.5f)*1.47f;
}
static inline void auRide(AURide *m,int kind,float dt,float v,float turn,float grade,float air,
                          float distance,float clock,float seed){
    if(dt<=0)return;
    float response=1.f-expf(-11.f*dt),last=m->speed;
    m->speed+=(v-m->speed)*response;
    float change=auClampSigned((m->speed-last)*.19f/dt);
    m->slope+=(grade-m->slope)*(1-expf(-9*dt));
    int ship=kind>=26&&kind<=29;
    int aircraft=kind>=20&&kind<=25;
    int rotor=kind==21||kind==22;
    float flying=fminf(1.f,fmaxf(0,air*.12f));
    float lean=auClampSigned(turn*3.5f);
    float pitch,bank,heave;
    if(ship){
        // A common swell, with a smaller component across the beam.
        float swell=clock*1.62f+seed;
        pitch=.028f*cosf(swell)+.025f*change;
        bank=.039f*sinf(swell*.71f)-.077f*lean*v;
        heave=.72f*sinf(swell)+.27f*cosf(swell*2.15f+seed);
    }else if(aircraft){
        float climb=auClampSigned((air-m->height)/fmaxf(1.f,dt*48.f));
        // Store the sink rate during approach. A touchdown has one impulse,
        // even if the host samples zero clearance on many frames.
        m->descent+=(fmaxf(0,-climb)-m->descent)*(1-expf(-dt*14));
        m->compression*=expf(-dt*7.5f);
        if(m->height>.01f&&air<=.01f)
            m->compression=fminf(.78f,1.35f*m->descent);
        m->height=air;
        // Smooth the stepped altitude samples. Flare near the runway
        // during descent, then unload the bank as the gear takes weight.
        m->climbRate+=(climb-m->climbRate)*(1-expf(-12.f*dt));
        float flare=m->descent*(1-fminf(1,air/22.f));
        pitch=flying*(m->climbRate*.20f+flare*(rotor?.055f:.22f)+(rotor?-.119f*v:.028f*v)+.012f*sinf(clock*3+seed));
        bank=flying*flying*(lean*(rotor?-.33f:-.59f)+.022f*cosf(clock*2.3f+seed));
        heave=flying*(rotor?.94f:.42f)*sinf(clock*2.42f+seed);
        heave-=m->compression;
        pitch+=.021f*m->compression;
        float desired=fminf(1.f,.14f+flying+.7f*v);
        float old=m->rpm;
        m->rpm+=(desired-old)*(1-expf(-dt*(desired>old?4.8f:1.4f)));
        m->rotor=fmodf(m->rotor+dt*10.8f*(old+m->rpm),6.2831853f);
    }else{
        // Treads stay in contact. Only sprung mass moves about the axle line.
        m->load+=(change-m->load)*(1-expf(-dt*6.8f));
        pitch=.043f*change+.054f*m->load+.057f*m->slope+.013f*v*sinf(.29f*distance+seed);
        bank=-.078f*lean*v+.016f*v*sinf(distance*.23f+1.6f*seed)+.013f*v*cosf(.37f*distance+seed);
        heave=-.24f*fabsf(change)-.18f*fabsf(m->load)+v*(.22f*sinf(.33f*distance)+.13f*cosf(distance*.59f+seed));
    }
    // The road wheels remain seated. Let the heavy chassis settle more
    // slowly and attenuate the short bumps that make it appear weightless.
    int heavy=kind>=3&&kind<=9; // Includes the construction vehicles and loaded miners.
    if(heavy){
        float mass=kind==3?1.f:kind<=7?.85f:.63f;
        pitch*=1.f-.22f*mass;bank*=1.f-.31f*mass;heave*=1.f-.34f*mass;
    }
    if(ship||aircraft){
        m->pitch+=(pitch-m->pitch)*response;
        if(aircraft)auSuspension(&m->bank,&m->rollRate,bank,dt,11.5f,12.f);
        else m->bank+=(bank-m->bank)*response;
    }else{
        float rate=heavy?10.8f:16.8f;
        auSuspension(&m->pitch,&m->pitchSpeed,pitch,dt,rate,rate*.89f);
        auSuspension(&m->bank,&m->bankSpeed,bank,dt,rate*.83f,rate*.78f);
    }
    float f=ship?7.f:aircraft?10.f:heavy?14.f:22.f;
    auSuspension(&m->spring,&m->rate,heave,dt,f,.66f*f);
}
