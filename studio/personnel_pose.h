// Aurora personnel. Column-major joint transforms for world, portrait and shadow passes.
// Positions, phase and sequence are observations. This file has no game dependencies.
#pragma once
#include <math.h>
#include <string.h>

enum AUPersonType {
#define AU_MESH(name,slot,builder) AU_P_##name=slot,
#include "personnel_types.inc"
#undef AU_MESH
    AU_P_END
};
static inline int auPersonId(const char *name) {
#define AU_MESH(label,slot,builder) if(!strcmp(name,#label))return slot;
#include "personnel_types.inc"
#undef AU_MESH
    return -1;
}
enum AUBone { AU_LTHIGH,AU_RTHIGH,AU_LSHIN,AU_RSHIN,AU_LBOOT,AU_RBOOT,
    AU_HIPS,AU_CHEST,AU_HEAD,AU_LARM,AU_RARM,AU_LHAND,AU_RHAND,AU_PROP,
    AU_TAIL,AU_ACCENT,AU_FAN,AU_FRONT,AU_SIDES,AU_EXTRA,AU_BONES };
enum AUPose { AU_CARRY,AU_WALK,AU_CASE,AU_AURA,AU_DUAL,AU_FISTS,AU_TOOL,AU_WRAPPED,AU_THRONE,AU_FLOAT };
static inline int auSquadRig(int id){
    return id==AU_P_E1||id==AU_P_E2||id==AU_P_SHK||
           id==AU_P_GGI||id==AU_P_GHOST||id==AU_P_INIT;
}
static inline int auStyle(int id) {
    switch(id) {
        case AU_P_ENGINEER:case AU_P_SENGINEER:case AU_P_YENGINEER:
        case AU_P_CTECH:case AU_P_SPY:return AU_CASE;
        case AU_P_YURI:case AU_P_INIT:case AU_P_PTROOP:return AU_AURA;
        case AU_P_TANY:case AU_P_STLN:return AU_DUAL;
        case AU_P_BRUTE:case AU_P_WWLF:case AU_P_JOSH:case AU_P_CIVBBP:return AU_FISTS;
        case AU_P_SLAV:return AU_TOOL;
        case AU_P_MUMY:return AU_WRAPPED;
        case AU_P_YURIPR:return AU_THRONE;
        case AU_P_LUNR:case AU_P_JUMPJET:return AU_FLOAT;
        case AU_P_CIV1:case AU_P_CIV2:case AU_P_CIV3:case AU_P_CIVA:case AU_P_CIVB:
        case AU_P_CIVC:case AU_P_CIVBFM:case AU_P_CIVBF:case AU_P_CIVBTM:case AU_P_CIVSFM:
        case AU_P_CIVSF:case AU_P_CIVSTM:case AU_P_RMNV:case AU_P_PRES:case AU_P_EINS:
        case AU_P_PENTGEN:case AU_P_VLADIMIR:case AU_P_TERROR:case AU_P_SSRV:case AU_P_IVAN:
        case AU_P_CIVAN:return AU_WALK;
        default:return AU_CARRY;
    }
}
static inline float auWidth(int id) {
    switch(id){
        case AU_P_BRUTE:return 1.53f;
        case AU_P_WWLF:case AU_P_CIVBBP:return 1.26f;
        case AU_P_CIVSFM:case AU_P_CIVBFM:case AU_P_JOSH:return 1.14f;
        case AU_P_SHK:case AU_P_DESO:case AU_P_LUNR:case AU_P_GGI:case AU_P_ARND:return 1.1f;
        case AU_P_TANY:case AU_P_VIRUS:case AU_P_CIVBF:case AU_P_CIVC:case AU_P_CIVSF:
        case AU_P_CIVSTM:case AU_P_CIVBTM:case AU_P_MUMY:case AU_P_SLAV:return .87f;
        default:return 1.f;
    }
}
static inline int auFacialRig(int id){
    switch(id){
    case AU_P_CIV1:case AU_P_CIV2:case AU_P_CIV3:case AU_P_CIVA:case AU_P_CIVB:
    case AU_P_CIVC:case AU_P_CIVSFM:case AU_P_CIVSF:case AU_P_CIVSTM:case AU_P_CIVBFM:
    case AU_P_BORIS:case AU_P_SNIPE:case AU_P_PRES:case AU_P_PENTGEN:case AU_P_RMNV:
    case AU_P_VLADIMIR:case AU_P_STLN:case AU_P_CLNT:case AU_P_TERROR:return 1;
    default:return 0;
    }
}
static inline int auCanine(int id){
    return id==AU_P_DOG||id==AU_P_ADOG||id==AU_P_YDOG||id==AU_P_YADOG;
}
// Height, half-length, shoulder width, leg span, hip height in mesh units.
typedef struct {float height,length,girth,span,hip;} AUBeast;
static inline AUBeast auBeast(int id){
    const AUBeast dog={3.15f,7.05f,2.31f,4.85f,7.3f},
        alsatian={3.48f,7.45f,2.35f,5.3f,7.67f},husky={3.5f,6.92f,2.65f,4.86f,7.36f},
        cow={5.4f,11.9f,4.9f,7.3f,10.8f},camel={5.1f,11.28f,4.26f,7.34f,14.81f},
        bear={5.21f,10.83f,5.12f,7.64f,8.49f},gator={2.89f,10.5f,3.88f,5.73f,3.12f},
        rex={6.79f,13.7f,6.21f,4.43f,13.02f},saur={8.04f,14.7f,7.11f,8.5f,13.12f},
        none={0,0,0,0,0};
    switch(id){
        case AU_P_DOG:return husky;
        case AU_P_ADOG:return alsatian;
        case AU_P_YDOG:case AU_P_YADOG:return dog;
        case AU_P_COW:return cow;
        case AU_P_CAML:return camel;
        case AU_P_POLARB:return bear;
        case AU_P_ALL:return gator;
        case AU_P_DNOA:return rex;
        case AU_P_DNOB:return saur;
        default:return none;
    }
}
typedef struct { float m[16]; } AUJoint;
typedef struct { AUJoint joint[AU_BONES]; } AUPalette;
static inline AUJoint auIdent(void){
    const AUJoint j={{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    return j;
}
static inline AUJoint auTranslation(float x,float y,float z){
    AUJoint a=auIdent();a.m[12]=x;a.m[13]=y;a.m[14]=z;return a;
}
static inline AUJoint auCompose(AUJoint a,AUJoint b){
    AUJoint out=auIdent();
    for(int c=0;c<4;c++)for(int r=0;r<3;r++){
        out.m[4*c+r]=a.m[r]*b.m[4*c]+a.m[4+r]*b.m[4*c+1]+a.m[8+r]*b.m[4*c+2];
        if(c==3)out.m[4*c+r]+=a.m[12+r];
    }
    return out;
}
// Axis 0 = forward/up, 1 = forward/lateral, 2 = lateral/up.
static inline AUJoint auPivot(AUJoint parent,int axis,float a,float x,float y,float z){
    float pt[3]={x,y,z};
    int d=axis==2?1:0,e=axis==1?1:2;
    AUJoint t=auIdent();
    float s=sinf(a),c=cosf(a);
    t.m[d*4+d]=t.m[e*4+e]=c;t.m[d*4+e]=s;t.m[e*4+d]=-s;
    t.m[12+d]=(1-c)*pt[d]+s*pt[e];
    t.m[12+e]=(1-c)*pt[e]-s*pt[d];
    return auCompose(parent,t);
}
static inline float auUnit(float x){return fminf(1.f,fmaxf(0.f,x));}
static inline float auSmooth(float x){float q=auUnit(x);return q*q*(3-2*q);}
static inline float auTurn(float x,float z,float u,float v){return atan2f(x*v-z*u,x*u+z*v);}
#include "gesture_keys.h"
// A clip is an additive layer. Endpoints are sampled explicitly so a
// non-looping clip can also play backwards during an interrupted action.
static inline void auGesture(float out[7],int clip,float progress,float weight){
    if(weight<=.0001f)return;
    int end=auKeys[clip][1];
    float at=auUnit(progress)*end;
    int frame=(int)at;
    const short *a=auAngles[auKeys[clip][0]+frame],*b=frame==end?a:auAngles[auKeys[clip][0]+frame+1];
    for(int i=0;i<7;i++)out[i]+=(a[i]+(at-frame)*(b[i]-a[i]))*(weight*.0001f);
}
static inline int auPaw(int leg){return leg==3?9:4+leg;}
static inline void auPersonPose(AUPalette *out,int id,int seq,float elapsed,float t,float travel,float velocity,float variation){
    const float tau=6.28318530718f;
    AUJoint *j=out->joint;
    for(int i=0;i<AU_BONES;i++)j[i]=auIdent();
    float k=variation*tau, speed=auSmooth((velocity-.018f)/.39f);
    float breath=sinf(t*2.13f+k),glance=sinf(.86f*t+2*k);
    float attack=(seq==4||seq==8||seq==22||seq==26||seq==29||seq==40||seq==41||seq==38)?1.f:0.f;
    float aim=attack*auSmooth(elapsed*12.f);
    float gesture=aim*expf(2.7f*(cosf((elapsed-.065f)*tau/.27f)-1.f));
    AUBeast b=auBeast(id);
    if(id==AU_P_DLPH||id==AU_P_SQD){
        int dolphin=id==AU_P_DLPH;
        float cycle=t*(dolphin?3.1f:2.6f)+k+travel*.17f;
        j[AU_CHEST]=auPivot(auTranslation(0,0,.55f*sinf(cycle)),0,.085f*cosf(cycle),0,0,4);
        if(dolphin){
            // Delayed downstroke at the flukes. The narrow tail root stays
            // inside the torso during both the recovery and the power stroke.
            j[AU_TAIL]=auPivot(j[AU_CHEST],0,(.115f+.225f*speed)*sinf(cycle-.65f),-7.76f,0,4.24f);
            j[AU_FAN]=auPivot(j[AU_TAIL],0,(.174f+.251f*speed)*sinf(cycle-1.14f),-12.85f,0,3.13f);
            for(int n=0;n<2;n++){
                float side=n?-1.f:1.f;
                j[n]=auPivot(j[AU_CHEST],2,side*.135f*cosf(cycle+.25f*side),4.13f,2.17f*side,3.77f);
            }
        }else for(int n=0;n<10;n++){
            // Pivot each arm at its own socket on the mantle.
            float a=tau*n/10, wave=cycle+2.f*a, y=cosf(a)*2.48f,z=5.146f+sinf(a)*2.16f;
            AUJoint base=auPivot(j[AU_CHEST],1,.083f*cosf(wave)-.056f*speed*cosf(a),3.12f,y,z);
            j[n<6?n:n+3]=auPivot(base,0,.091f*sinf(wave)+.039f*sinf(cycle+a),3.12f,y,z);
        }
        return;
    }
    if(b.hip>0){
        int dog=auCanine(id);
        float step=(dog?1.61f:1.49f)*b.hip,cycle=variation+travel/step,phase=cycle*tau;
        float swing=sinf(phase)*speed;
        float gallop=dog?auSmooth((velocity-.39f)/.35f):0;
        float bob=b.hip*(.012f*breath-speed*(.101f+.011f*cosf(phase*2)));
        // At a gallop the back flexes between fore and hind contacts.
        bob+=b.hip*gallop*(.056f-.069f*sinf(2*phase+.4f));
        AUJoint body=auPivot(auTranslation(0,0,bob),0,(.012f+.112f*gallop)*swing,0,0,b.hip);
        j[AU_CHEST]=body;
        j[AU_HEAD]=auPivot(auPivot(body,1,.18f*glance,b.span,0,b.hip),0,.09f*breath-.36f*gesture,b.span,0,b.hip);
        j[AU_ACCENT]=auPivot(j[AU_HEAD],0,-.15f-.23f*aim,b.length+1,0,b.hip+1);
        j[AU_TAIL]=auPivot(body,1,.285f*sinf(t*3.48f+k)+.11f*swing,-b.span,0,b.hip);
        j[AU_FAN]=auPivot(j[AU_TAIL],1,.178f*sinf(t*3.48f+k-.6f),-b.length,0,b.hip);
        if(dog){
            // Keep the lower jaw hinged under the cheek. The ear pivots
            // follow the head, with brief independent flicks while resting.
            int north=id==AU_P_DOG||id==AU_P_YDOG;
            float h=b.hip+4.16f,x=b.length+1.41f;
            float sniff=auSmooth((cosf(t*1.46f+k)-.04f)*1.39f);
            sniff*=.91f+.09f*sinf(13.8f*t+k);
            float look=(1-speed)*(1-aim);
            j[AU_HEAD]=auPivot(auPivot(body,1,.53f*glance*look,b.length,0,h-.66f),
                0,.067f*breath-.51f*sniff*look-.24f*gesture+.054f*swing,b.length,0,h-.66f);
            float pant=.5f+.5f*sinf(t*7.8f+k);
            j[AU_ACCENT]=auPivot(j[AU_HEAD],0,-.029f-.076f*pant-.087f*speed-.29f*gesture,x+.63f,0,h-.78f);
            for(int i=0;i<2;i++){
                float flick=expf(18.f*(cosf(t*2.21f+k+.68f*i)-1.f));
                float side=i?-1.f:1.f;
                j[AU_FRONT+i]=auPivot(j[AU_HEAD],2,-side*(.35f*flick*look+.09f*speed),x-.54f,side*1.14f,h+1.42f);
            }
            float wag=t*(north?3.2f:3.81f)+k;
            j[AU_TAIL]=auPivot(body,1,(.36f+.12f*breath)*sinf(wag)+.12f*swing,-b.length,0,b.hip+1.27f);
            j[AU_TAIL]=auPivot(j[AU_TAIL],0,(north?.16f:-.49f)*speed,-b.length,0,b.hip+1.27f);
            j[AU_FAN]=auPivot(j[AU_TAIL],1,.217f*sinf(wag-.74f),-b.length-(north?2.3f:2.8f),0,b.hip);
        }
        for(int n=0;n<4;n++){
            float front=n<2?1:-1,side=n%2==0?1:-1;
            float x=b.span*front,y=.55f*b.girth*side;
            if(id==AU_P_DNOA && n<2){
                j[n]=auPivot(body,0,.23f*side*swing,x,y,b.hip);
                continue;
            }
            // A diagonal trot lengthens into a four-beat gallop with two
            // short suspension phases. Offset each paw without resetting phase.
            float f=cycle+(front*side>0?.5f:0.f);
            f+=gallop*(side>0?0.f:-.41f);
            f-=floorf(f);
            float stance=.5f-.176f*gallop;
            float u=auUnit((f-stance)/(1.f-stance)),lift=sinf(3.14159265f*u);
            float kx=x-.12f*b.hip*front,kz=.53f*b.hip+(id==AU_P_ALL?.54f:0);
            float ax=x+.03f*b.hip*front,az=.09f*b.hip;
            float hx=body.m[0]*x+body.m[8]*b.hip+body.m[12];
            float hz=body.m[2]*x+body.m[10]*b.hip+body.m[14];
            float tx=ax+step*speed*(.5f*stance-f+auSmooth(u)),tz=az+(.21f+.143f*gallop)*b.hip*lift*speed;
            float dx=tx-hx,dz=tz-hz,len=hypotf(dx,dz);
            float upper=hypotf(kx-x,kz-b.hip),lower=hypotf(ax-kx,az-kz);
            float along=(upper*upper-lower*lower+len*len)/(2.f*len);
            float bend=-front*sqrtf(fmaxf(0.f,upper*upper-along*along));
            float bx=hx+(along*dx-bend*dz)/len,bz=hz+(along*dz+bend*dx)/len;
            j[n]=auPivot(auTranslation(hx-x,0,hz-b.hip),0,auTurn(kx-x,kz-b.hip,bx-hx,bz-hz),x,0,b.hip);
            j[10+n]=auPivot(auTranslation(bx-kx,0,bz-kz),0,auTurn(ax-kx,az-kz,tx-bx,tz-bz),kx,0,kz);
            j[auPaw(n)]=auPivot(auTranslation(tx-ax,0,tz-az),0,
                -.21f*lift*speed*cosf(3.14159265f*u),ax,0,az);
        }
        return;
    }
    int style=auStyle(id);
    // 27 through 30 are deployed states. Sequence 30 is the idle loop.
    float deploy=seq==27?auSmooth(elapsed*2.85f):seq==31?1.f-auSmooth(elapsed*2.85f):
        (seq==28||seq==29||seq==30)?1.f:0.f;
    float ground=(seq==2||seq==6||seq==8||seq==41)?1.f:
        seq==5?auSmooth(elapsed*4.23f):seq==7?1.f-auSmooth(elapsed*4.23f):0.f;
    float kneel=(id==AU_P_E1||id==AU_P_GGI||id==AU_P_DESO)?deploy:0.f;
    float fall=((seq>=11&&seq<=15)||seq==20||seq==21||seq==36)?auSmooth(elapsed*1.87f):0.f;
    float idle=(seq==9||seq==10||seq==30||seq==18||seq==19)?sinf(t*2.9f+k):0.f;
    float cheer=seq==32?auSmooth(elapsed*3.8f)*(.97f+.09f*breath):0.f;
    float wet=seq>=16&&seq<=22?1.f:0.f;
    float swim=wet*auUnit(speed+.19f);
    float crawl=ground*speed;
    float stroke=sinf(k+travel*.37f+t*1.32f);
    speed*=(1.f-ground)*(1.f-wet);
    float w=auWidth(id);
    float airborne=(style==AU_FLOAT||style==AU_THRONE)?1.f:0.f;
    float hover=airborne*(.72f+.36f*breath);
    if(airborne>.5f)speed*=.1f;
    // A stride belongs to the individual. The support boot moves back by
    // exactly the distance travelled, even when cadence differs in a squad.
    int squad=auSquadRig(id);
    int individual=squad||auFacialRig(id)||style==AU_CASE||style==AU_WALK;
    float stride=individual?18.6f+2.8f*variation:20.f;
    float gait=travel/stride+variation*.58f;
    float sprint=auSmooth((velocity-.38f)/.43f)*(1.f-ground)*(1.f-kneel)*(1.f-swim)*(1.f-aim)*(1.f-airborne);
    // Catch the weight on the support leg, then extend on toe-off. A short
    // stride still moves the planted ankle back by the distance travelled.
    float walking=(1.f-ground)*(1.f-airborne)*(1.f-wet)*(1.f-kneel)*(1.f-fall);
    float contact=walking*auSmooth((velocity-.01f)/.105f);
    float drive=walking*speed;
    float swing=sinf(gait*tau)*speed;
    // Each resting soldier shifts weight and looks around at a different
    // cadence. Blend out through the native movement and action sequences.
    float rest=(style==AU_CARRY||individual)*(1-speed)*(1-aim)*(1-ground)*(1-kneel)*(1-wet)*(1-fall)*(1-cheer);
    float scan=rest*sinf(t*(.89f+.27f*variation)+k)*auSmooth(.5f+.5f*sinf(.72f*t+2*k));
    float shift=rest*sinf(.94f*t+1.91f*k);
    // Let a resting squad settle onto one leg. The gaze leads the shoulder
    // turn, holds briefly, then returns. No simulation randomness or new
    // timers. Contact points and both hands still share their original rig.
    float look=0,follow=0,settle=0;
    // Restrain the resting gesture on non-combatants and keep the original
    // rig for seated, hovering, working and performing characters.
    int glanceRig=squad||(!airborne&&seq!=-2&&(style==AU_CASE||style==AU_WALK||style==AU_CARRY));
    if(glanceRig){
        float cycle=t*(.146f+.047f*variation)+variation*3.64f;
        float phase=cycle-floorf(cycle);
        float side=variation<.5f?1.f:-1.f;
        look=side*rest*auSmooth((phase-.15f)*27.f)*auSmooth((.44f-phase)*15.f);
        follow=side*rest*auSmooth((phase-.183f)*13.f)*auSmooth((.51f-phase)*10.f);
        settle=rest*sinf(phase*tau+.38f*k);
        if(!squad){look*=.48f;follow*=.42f;settle*=.44f;}
    }
    // A short look to the flank with a pause, led by the head. Draw the
    // shoulders around more slowly and leave stance and aim independent.
    float watch=t*(.131f+.052f*variation)+variation*2.71f;
    watch-=floorf(watch);
    float layer[7]={0};
    if(individual||style==AU_AURA){
        auGesture(layer,AU_CLIP_STRIDE,gait-floorf(gait),
                  speed*(.36f+.59f*sprint)*(1-aim)*(1-fall)*(1-kneel));
        if(kneel>0)auGesture(layer,AU_CLIP_LOWER,kneel,1-fall);
        int clip=seq==-2?AU_CLIP_SERVICE:style==AU_AURA?AU_CLIP_FOCUS:
            style==AU_CASE?AU_CLIP_CHECK:id==AU_P_E2?AU_CLIP_SETTLE:
            ((id>=AU_P_CIV1&&id<=AU_P_CIV3)||(id>=AU_P_CIVA&&id<=AU_P_CIVC))?AU_CLIP_WAVE:AU_CLIP_SURVEY;
        // The crew works in a continuous loop. Others pause between gestures.
        float phase=seq==-2?t*.50f+variation:watch;
        float weight=seq==-2?1-speed:rest*(1-airborne);
        auGesture(layer,clip,(phase-floorf(phase))*(seq==-2?1.f:2.16f),weight);
    }
    float glanceAside=.29f*(auSmooth((watch-.2f)*18)-auSmooth((watch-.47f)*10))*rest*
        (variation<.5f?-1.f:1.f);
    // Load the support leg just after contact, then recover as the
    // trailing boot clears the ground. Keep both hands on the same rig.
    float support=cosf(tau*gait)*speed;
    float load=sinf(2*tau*gait)*speed;
    float brace=(style==AU_CARRY)*aim*(1.f-ground)*(1.f-wet)*(1.f-fall);
    float crouch=kneel;
    float drop=.21f+.11f*variation+speed*(1.24f+.27f*cosf(2*tau*gait))+3.77f*crouch;
    drop+=sprint*(.14f+.48f*sinf(2*tau*gait-.38f));
    drop+=.19f*load+brace*(.37f+.15f*gesture);
    drop+=.42f*4.f*crouch*(1-crouch)+.23f*sprint*load;
    // Widen the silhouettes at rest and let the knees flex under the pack.
    // The existing foot solver still owns the ground contacts.
    if(squad)drop+=rest*(.24f+.10f*shift);
    drop+=.21f*settle;
    float impact=auSmooth(.5f+.5f*cosf(2*tau*(gait-.073f)));
    drop+=drive*(.31f+.18f*sprint)*(impact-.38f);
    // Let the shoulders receive a short impulse, followed by a slower
    // recovery. Use the existing action time, independent of render rate.
    float strike=aim*(1-ground)*(1-airborne)*(1-wet)*expf(-9.5f*fmaxf(0,elapsed));
    // A delayed shoulder recovery reads at normal gameplay speed.
    // Foot placement and both hands stay attached to the existing rig.
    float recover=strike*sinf(24.f*fmaxf(elapsed,0.f));
    drop+=strike*.49f+.25f*recover;
    if(squad)drop+=.14f*drive*(impact-.5f);
    float bodyHeight=hover-drop-wet*(12.1f+.5f*breath);
    float extra=style==AU_FISTS?.12f:style==AU_TOOL?.18f:style==AU_WRAPPED?.086f:0.f;
    AUJoint root=auTranslation(0,0,bodyHeight);
    j[AU_HIPS]=root;
    AUJoint chest=auPivot(root,0,-.078f-.142f*speed-.155f*sprint-.027f*load-.045f*brace-.083f*crouch-.015f*breath-extra+.045f*gesture+.155f*ground-.31f*swim,0,0,11.4f);
    chest=auPivot(chest,1,.145f*swing+.054f*support+.092f*(variation-.5f)+idle*.12f+.072f*scan,0,0,11.4f);
    chest=auPivot(chest,2,.049f*swing-.029f*support+.046f*shift,0,0,11.4f);
    if(squad){
        chest=auPivot(chest,1,rest*(.26f-.52f*variation)+.053f*swing+.19f*follow,0,0,11.4f);
        chest=auPivot(chest,2,.055f*settle+.025f*support,0,0,11.4f);
    }
    if(individual)chest=auPivot(chest,1,.13f*glanceAside,0,0,11.4f);
    if(drive>.0001f){
        chest=auPivot(chest,2,.068f*drive*sinf(tau*gait+.53f),0,0,11.4f);
        chest=auPivot(chest,0,drive*(.033f*impact-.044f*sprint),0,0,11.4f);
    }
    if(strike>.0001f)chest=auPivot(chest,0,.15f*strike+.055f*recover,0,0,11.4f);
    if(squad&&drive>.001f)
        chest=auPivot(chest,1,.062f*drive*sinf(tau*gait-.27f),0,0,11.4f);
    for(int axis=0;axis<3;axis++)
        if(layer[axis]!=0)chest=auPivot(chest,axis,layer[axis],0,0,11.4f);
    j[AU_CHEST]=chest;
    j[AU_HEAD]=auPivot(auPivot(chest,1,(.17f*glance-.093f*swing-.05f*support+.24f*idle+.29f*scan+(individual?.39f*glanceAside:0))*(1.f-aim),.3f,0,19.1f),
        0,.066f+.033f*breath+.092f*speed+.10f*sprint+.019f*load+.07f*crouch+.67f*ground+.28f*swim,.3f,0,19.1f);
    if(glanceRig){
        j[AU_HEAD]=auPivot(j[AU_HEAD],1,.484f*look-.15f*follow,.3f,0,19.1f);
        j[AU_HEAD]=auPivot(j[AU_HEAD],0,-.09f*fabsf(look)-.039f*load,.3f,0,19.1f);
    }
    // Stabilise the gaze against the sideways motion of the chest.
    if(drive>.0001f)j[AU_HEAD]=auPivot(j[AU_HEAD],2,-.057f*drive*sinf(tau*gait+.53f),.3f,0,19.1f);
    if(layer[3]!=0)j[AU_HEAD]=auPivot(j[AU_HEAD],0,layer[3],.3f,0,19.1f);
    if(layer[4]!=0)j[AU_HEAD]=auPivot(j[AU_HEAD],1,layer[4],.3f,0,19.1f);
    j[AU_TAIL]=auPivot(chest,0,-.06f*breath-.26f*speed,0,0,17.4f);
    j[AU_ACCENT]=auPivot(j[AU_HEAD],2,.066f*breath,0,0,22);
    j[AU_FAN]=auPivot(chest,1,t*.84f,0,0,15.4f);
    if(id==AU_P_E1||id==AU_P_E2||auFacialRig(id)){
        // The accent joint closes the eyelids. Phase and rate vary by
        // actor, so a formation never blinks in unison.
        float cycle=t*(.257f+.061f*variation)+variation*3.7f;
        float blink=auSmooth(1.2f-fabsf(cycle-floorf(cycle)-.5f)*40.f);
        blink=fmaxf(blink,fall);
        j[AU_ACCENT]=auCompose(j[AU_HEAD],auTranslation(.375f*blink,0,-.297f*blink));
    }
    // Hand-held silhouettes and both grasping hands use a common shoulder pivot.
    float shoulder=(style==AU_CARRY||style==AU_FLOAT||style==AU_DUAL)?
           -.17f+.033f*breath+.09f*speed+.285f*aim+.035f*gesture:0;
    if(style==AU_TOOL)shoulder=-.38f+.85f*aim*sinf(7*elapsed);
    shoulder=shoulder*(1-ground)+ground*(1.36f+.06f*aim+.05f*gesture-.04f*crawl*stroke);
    shoulder+=.063f*brace+.039f*load+.5f*swim+.036f*shift-.048f*scan;
    if(squad)shoulder+=rest*(.22f*variation-.175f);
    shoulder+=.073f*settle+.077f*follow;
    shoulder+=layer[5]+.132f*strike-.077f*recover;
    if(squad)shoulder-=.068f*drive*(1-aim)*sinf(tau*gait+.42f);
    if(style==AU_CARRY)shoulder+=drive*(.073f*cosf(tau*gait-.53f)+.037f*impact);
    j[AU_PROP]=auPivot(chest,0,shoulder,.51f,0,17.66f);
    for(int i=0;i<2;i++){
        float side=i==0?1.f:-1.f;
        float jx=0,jz=11.4f,kx=.83f+.70f*side,kz=6.13f,ax=-.32f+1.51f*side,az=1.54f;
        float cycle=gait+(i?.5f:0.f);cycle-=floorf(cycle);
        float stance=.5f-.119f*sprint;
        float u=auUnit((cycle-stance)/(1.f-stance));
        float lift=sinf(3.14159265f*u)*auSmooth(5.f*u)*auSmooth(5.f-5.f*u);
        float planted=ax+(variation-.5f)*side*.53f;
        if(squad)planted+=side*rest*.62f;
        // A changing stance duration may move the swing phase but never
        // the contact point. The heel folds back before the knee advances.
        float stepWeight=fmaxf(speed,contact);
        float tx=planted+stepWeight*(stride*(.222f-cycle+auSmooth(u))-planted);
        float heel=lift*drive*(1.f-auSmooth(u*1.8f));
        tx-=heel*(.37f+1.02f*sprint);
        float tz=az+lift*stepWeight*(2.49f+1.84f*sprint+.65f*cosf(u*3.14159265f))+.73f*heel;
        tx=tx*(1-crouch)+crouch*(i?-4.21f:4.95f);
        tx-=airborne*(.86f+.31f*side);
        tz+=hover+airborne*(.6f+.45f*side);
        tx=tx*(1-ground)+ground*(.096f+.63f*side*crawl*stroke);
        tz+=ground*.95f*crawl*(1+side*stroke);
        if(wet>0){tx=-1.4f+1.22f*side*stroke;tz+=bodyHeight+2.f;}
        if(style==AU_THRONE){tx=3.89f+.33f*side;tz=4.79f+hover;}
        float dx=tx-jx,dz=tz-(jz+bodyHeight);
        float upper=hypotf(kx-jx,kz-jz),lower=hypotf(ax-kx,az-kz);
        float len=hypotf(dx,dz),along=(upper*upper-lower*lower+len*len)/(2.f*len);
        float bend=sqrtf(fmaxf(0.f,upper*upper-along*along));
        float bx=jx+(along*dx-bend*dz)/len,bz=jz+bodyHeight+(along*dz+bend*dx)/len;
        j[AU_LTHIGH+i]=auPivot(root,0,auTurn(kx-jx,kz-jz,bx-jx,bz-jz-bodyHeight),jx,0,jz);
        j[AU_LSHIN+i]=auPivot(auTranslation(bx-kx,0,bz-kz),0,auTurn(ax-kx,az-kz,tx-bx,tz-bz),kx,0,kz);
        j[AU_LBOOT+i]=auPivot(auTranslation(tx-ax,0,tz-az),0,-(.47f+.24f*sprint)*lift*stepWeight*cosf(u*3.14159265f)-.22f*airborne,ax,0,az);
        float arm=shoulder,fore=0;
        if(style==AU_WALK||style==AU_CASE){
            arm=side*(.035f*breath-(.62f+.16f*sprint)*swing);
            fore=.16f*speed+.043f*idle;
            if(style==AU_CASE&&i==0)arm*=.33f;
        }else if(style==AU_AURA||style==AU_THRONE){
            arm=.16f*breath+.67f*aim+.08f*side*idle;fore=.31f*aim;
        }else if(style==AU_FISTS||style==AU_WRAPPED){
            arm=-side*.35f*swing+(i==0?.68f:.43f)*aim+.064f*breath;fore=.29f*aim;
        }
        if(style==AU_WALK||style==AU_CASE||style==AU_AURA||style==AU_FISTS){
            arm+=i?layer[6]:layer[5];
            fore+=i?.26f*fminf(1.f,layer[6]):0.f;
            arm+=ground*(1.28f+.25f*side*stroke*crawl)+swim*(1.17f+.74f*side*stroke);
            if(i==1||style==AU_FISTS)arm+=cheer*2.81f;
        }else if(style==AU_DUAL)arm+=cheer*1.32f;
        if(style==AU_WRAPPED)fore=0.f;
        j[AU_LARM+i]=auPivot(chest,0,arm,.51f,0,17.66f);
        j[AU_LHAND+i]=auPivot(j[AU_LARM+i],0,fore,1.1f+.45f*side,3.56f*w*side,13.58f+.25f*side);
    }
    // Collapse only the reserved presentation pieces while not deployed.
    for(int n=AU_FRONT;n<AU_BONES;n++){
        float d=deploy;
        if(d<.002f){const AUJoint hidden={{0}};j[n]=hidden;}
        else j[n]=auTranslation(0,0,-(1-d)*9.f);
    }
    if(fall>0||ground>0){
        float lean=fall>0?1.54f*fall:-1.46f*ground;
        float center=11.4f+bodyHeight,s=sinf(lean);
        float shift=center*(cosf(lean)-1.f)+(fall>0?3.27f:2.45f)*s*s;
        AUJoint settle=auPivot(auTranslation(0,0,shift),0,lean,0,0,center);
        for(int n=0;n<AU_FRONT;n++)j[n]=auCompose(settle,j[n]);
    }
}
