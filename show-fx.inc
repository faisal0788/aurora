// The presenter never follows a game pointer. Playback uses the surviving
// pixels from the native presentation, transformed at the event's elevation.
typedef struct {WorldPoint p; unsigned when,seed; float radius;} Blast;
static Blast blasts[64];
static unsigned blastHead;
static void takeDeaths(unsigned now){
    LastHit recent[FX_DEATHS];
    SDL_AtomicLock(&effectLock);
    unsigned count=deathCount>FX_DEATHS?FX_DEATHS:deathCount;
    memcpy(recent,deaths,count*sizeof(LastHit));deathCount=0;
    SDL_AtomicUnlock(&effectLock);
    for(unsigned j=0;j<count;j++){
        LastHit event=recent[j];
        if(tick-event.frame>5)continue;
        // The simulation can report damage while its previous surface
        // is still displayed. Wait until that body's final visible draw.
        int drawn=0;
        for(int j=0;j<live_count;j++)if((unsigned)live[j].id==event.id){drawn=1;break;}
        if(drawn){
            SDL_AtomicLock(&effectLock);
            if(deathCount<FX_DEATHS)deaths[deathCount++]=event;
            SDL_AtomicUnlock(&effectLock);
            continue;
        }
        unsigned key=(event.id*2654435761u)>>(32-11);
        for(int i=0;i<16;i++){
            Track *t=history+((key+i)&(HISTORY-1));
            if(!t->valid||t->id!=event.id||t->role!=event.role||now-t->seen>200)continue;
            if(t->mission==19||(t->role==0&&t->mission==16&&t->model>=4&&t->model<=6))break;
            WorldPoint p={t->x-camW*.5f,t->y*2-camH+1.7320508f*t->elevation,t->elevation};
            if(atXY(p.x,p.y).visibility!=255)break;
            float r=t->role==2?49:t->role==1?4:19;
            leaveRuin(t,now);
            if(t->role==4)break; // Timbers fall without a blast.
            if(r>5){
                WorldPoint light=p;light.z+=r*.61f;
                emitLight(light,r*3.55f,1.4f,530,event.id);
            }
            blasts[blastHead++%64]=(Blast){p,now,event.id,r};
#ifdef AU_TEST
            fprintf(stderr,"[destruction] %u %x role %d radius %.0f\n",event.frame,event.id,t->role,r);
#endif
            break;
        }
    }
}
static void ring(SDL_Rect dst,float k,WorldPoint c,float r,float wt,unsigned color,float alpha);
// Wake samples retain their direction through turns. Project both axes of
// each crest so the foam stays on the water at low camera angles.
typedef struct {WorldPoint p;float vx,vy,r;unsigned start;float dx,dy,power,side;} Foam;
#define FOAM_COUNT 1024
static Foam foam[FOAM_COUNT];
static unsigned foamHead;
static struct {unsigned id,at;WorldPoint p;} keel[HISTORY];
static void resetTrails(void){
    memset(keel,0,sizeof keel);memset(blasts,0,sizeof blasts);memset(foam,0,sizeof foam);
    blastHead=foamHead=0;
}
static int openWater(WorldPoint p){
    LandCell c=atXY(p.x,p.y);
    return c.exists&&c.visibility==255&&c.material==2&&!c.span&&fabsf(cellZ(c)-p.z)<3;
}
static void sampleShipWakes(unsigned now){
    if(!motion)return;
    for(int j=0;j<live_count;j++){
        const Actor *a=live+j;
        int ship=a->role==0&&((a->model>=26&&a->model<=29)||a->model==44);
        if(!ship||a->air>0)continue;
        unsigned h=a->historySlot?(unsigned)a->historySlot-1:((unsigned)a->id>>4)&(HISTORY-1);
        WorldPoint p=actorPos(a);
        if(keel[h].id!=(unsigned)a->id||now-keel[h].at>600){keel[h].id=a->id;keel[h].at=now;keel[h].p=p;continue;}
        float dx=p.x-keel[h].p.x,dy=p.y-keel[h].p.y,d=hypotf(dx,dy);
        if(now-keel[h].at<70)continue;
        float speed=d*1000/(now-keel[h].at);
        keel[h].at=now;keel[h].p=p;
        if(d<.6f||d>80||speed<6||!openWater(p))continue;
        float power=limit((speed-6)/65.f,0,1),spread=7+9*power;
        dx/=d;dy/=d;
        float len=(a->model==27?34:a->model==44?8:24)*a->scale,beam=(a->model==44?2:7)*a->scale;
        for(int side=-1;side<=1;side+=2){
            WorldPoint q=p;
            q.x+=-dx*len-dy*side*beam;q.y+=-dy*len+dx*side*beam;
            foam[foamHead++%FOAM_COUNT]=(Foam){q,-dy*side*spread-dx*5,dx*side*spread-dy*5,5+3*ran(),now,dx,dy,power,side};
        }
        // Churned water directly astern, and a bow wave on larger hulls.
        WorldPoint q=p;q.x-=dx*len*1.15f;q.y-=dy*len*1.15f;
        foam[foamHead++%FOAM_COUNT]=(Foam){q,-dx*3,-dy*3,9+4*ran(),now,dx,dy,power,0};
        if(a->model!=44){
            q=p;q.x+=dx*len*.9f;q.y+=dy*len*.9f;
            for(int side=-1;side<=1;side+=2){
                WorldPoint crest=q;
                crest.x-=dy*side*beam*.4f;crest.y+=dx*side*beam*.4f;
                foam[foamHead++%FOAM_COUNT]=(Foam){crest,-dy*side*spread-dx*9,dx*side*spread-dy*9,4+ran(),now,dx,dy,power,side};
            }
        }
    }
}
static void foamPatch(int w,int h,WorldPoint p,float dx,float dy,float length,float width,
                      float red,float green,float blue,float alpha){
    WorldPoint corners[4];
    for(int i=0;i<4;i++){
        float x=(i==0||i==3)?-length:length,y=i<2?-width:width;
        WorldPoint q={p.x+x*dx-y*dy,p.y+x*dy+y*dx,p.z};
        if(!openWater(q))return;
        corners[i]=project3(q);
    }
    glColor4f(red,green,blue,alpha);
    for(int i=0;i<4;i++){
        WorldPoint q=corners[i];
        float clip=1-q.z*invDistance;
        glTexCoord2f((i==0||i==3)?-1:1,i<2?-1:1);
        glVertex4f((2*q.x/w-1)*clip,(1-2*q.y/h)*clip,-q.z/4096.f,clip);
    }
}
// Between sea and entities, draw foam into color only. Leave depth,
// native selection coordinates and owner IDs to the opaque passes.
static void drawShipWakes(int w,int h,unsigned now){
    if(!motion||!skyProgram)return;
    sampleShipWakes(now);
    if(!foamHead)return;
    int drawing=0;
    for(int j=0;j<FOAM_COUNT;j++){
        Foam *f=foam+j;
        if(!f->start)continue;
        float t=(now-f->start)/(2850.f+2090.f*f->power);
        if(t>=1){f->start=0;continue;}
        float drift=t*(3.4f-.86f*t),curl=sinf(t*9+f->start*.005f)*t*3;
        WorldPoint q=f->p;
        q.x+=f->vx*drift-f->dy*curl;q.y+=f->vy*drift+f->dx*curl;
        if(!openWater(q)){f->start=0;continue;}
        float fade=(1-t)*(1-t)*limit(t*26,0,1)*(.43f+.57f*f->power);
        if(fade<.01f)continue;
        if(!drawing){
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            glDepthMask(GL_FALSE);
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
            glUseProgram(skyProgram);
            glUniform1i(glGetUniformLocation(skyProgram,"mode"),5);
            glBegin(GL_QUADS);
            drawing=1;
        }
        // Small depth bias to clear the water plane at shallow angles.
        q.z=cellZ(atXY(q.x,q.y))+.12f;
        float radius=f->r*(.82f+1.6f*t);
        foamPatch(w,h,q,f->dx,f->dy,radius,radius,.58f,.87f,.94f,.32f*fade);
        // Diverging crests follow each previous heading through a turn.
        // The darker centreline fades before the white ridges. Stay in
        // the water-only pass so hulls, fog and bridge decks win depth.
        if(quality&&f->power>.18f){
            WorldPoint ridge=q;
            float off=f->side*radius*(.47f+.85f*t);
            ridge.x-=f->dy*off;ridge.y+=f->dx*off;
            float sweep=f->side*(.32f+.12f*t);
            if(openWater(ridge))
                foamPatch(w,h,ridge,f->dx+sweep*f->dy,f->dy-sweep*f->dx,
                    radius*1.29f,radius*(f->side?.17f:.37f),.37f,.77f,.79f,.38f*fade*f->power);
        }
        float a=f->side*(.28f+.21f*t);
        float length=f->r*(.67f+f->power*.61f+t),width=f->r*(.21f+.65f*t);
        if(!quality)length=width=f->r*(.38f+.73f*t);
        foamPatch(w,h,q,f->dx+a*f->dy,f->dy-a*f->dx,length,width,
                  .89f,.98f,1.f,fade*(.37f+.39f*f->power));
    }
    if(drawing){
        glEnd();
        glColor4f(1,1,1,1);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        const GLenum targets[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
        glDrawBuffers(2,targets);
    }
}
// Follow the same world-space paths as the track mask. Never use the
// simulation's random stream or emit particles into unrevealed cells.
static void groundDust(SDL_Rect dst,float k,unsigned now){
    if(!flight||!motion||!flare)return;
    int drawn=0;
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    for(unsigned j=0;j<4096&&drawn<140;j++){
        unsigned slot=(markHead-1-j)&4095;
        const Mark *m=marks+slot;
        unsigned age=now-m->birth;
        if(!m->birth||age>840)break;
        if(m->scorch||(slot&2))continue;
        float u=age/840.f;
        WorldPoint p={m->x-.5f*camW,2*m->y-camH+1.7320508f*m->elevation,m->elevation};
        LandCell land=atXY(p.x,p.y);
        if(!land.exists||land.visibility!=255||land.material==2||land.span)continue;
        int paved=land.material==1||land.material==3;
        unsigned seed=slot*2654435761u;
        float jitter=sampleSeed(&seed)-.5f;
        p.x+=u*(-13+12*jitter);p.y+=u*(6+17*jitter);p.z+=1+u*(8+5*jitter);
        if(atXY(p.x,p.y).visibility!=255)continue;
        WorldPoint v=project3(p);
        if(v.x<-80||v.y<-80||v.x>dst.w/k+80||v.y>dst.h/k+80)continue;
        float s=k*mag/fmaxf(.15f,1-v.z*invDistance);
        float fade=limit(10*u,0,1)*(1-u)*(1-u)*(1-.85f*wetness);
        glow(dst.x+k*v.x,dst.y+k*v.y,s*(5.5f+16*u+3*jitter),
             paved?0xa59b89:land.material==6?0xe4ca9b:0xb6a077,fade*(paved?22:51));
        drawn++;
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
#ifdef AU_TEST
    static int reported;
    if(drawn&&!reported&&getenv("AURORA_FX_TRACE")){
        fprintf(stderr,"[dust] %d visible, %u marks\n",drawn,markHead);reported=1;
    }
#endif
}
// Cap the number of recent sites, independently of the number of actors.
// Check both the source and the wind-displaced sample against current sight.
#include "munition.inc"
static void smoulder(SDL_Rect dst,float k,unsigned now){
    if(!flight||!motion||!flare)return;
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    for(unsigned i=0;i<12;i++){
        const Mark *m=scars+((scarHead-1-i)%SCAR_COUNT);
        unsigned age=now-m->birth;
        if(!m->birth||age>22500)break;
        if(!m->scorch)continue;
        int big=m->radius>16;
        float life=age/(big?22500.f:8100.f);
        if(age<560||life>=1)continue;
        WorldPoint p={m->x-.5f*camW,2*m->y-camH+1.7320508f*m->elevation,m->elevation};
        LandCell land=atXY(p.x,p.y);
        if(!land.exists||land.visibility!=255||land.material==2||land.span)continue;
        if(quality){
            // Low secondary flames and sparks cool independently of the
            // initial flash. Every particle drifts before camera projection.
            float heat=(1-life)*(1-life)*(1-.84f*wetness),t=age*.001f;
            // A low pulsing hot spot illuminates the wreck and nearby
            // ground. Reuse a stable light instead of accumulating flashes.
            float pulse=.74f+.17f*sinf(t*19+m->angle)+.09f*sinf(t*37);
            if(heat>.09f&&i<4){
                WorldPoint coal=p;coal.z+=big?7:3;
                emitLight(coal,big?47:24,heat*pulse*.44f,120,0xfe000000u+(unsigned)(m-scars));
            }
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
            for(int n=0;n<(big?9:5);n++){
                float phase=m->angle+2.4f*n;
                float a=t*(.93f+.047f*n)+.372f*n;a-=floorf(a);
                WorldPoint q=p;
                float spread=m->radius*(.28f+.073f*(n%5));
                q.x+=cosf(phase)*spread-a*a*13*breeze(p,now*.001f);
                q.y+=sinf(phase)*spread+a*4;
                q.z+=(big?5:3)+a*(big?21:12);
                if(atXY(q.x,q.y).visibility!=255)continue;
                WorldPoint v=project3(q);
                float scale=k*mag/fmaxf(.15f,1-v.z*invDistance);
                float power=heat*(1-a)*limit(a*7,0,1);
                float radius=scale*(big?10:5)*(1-.65f*a);
                glow(dst.x+k*v.x,dst.y+k*v.y,radius*1.6f,0xff5715,power*139);
                glow(dst.x+k*v.x,dst.y+k*v.y,radius*.72f,0xffce63,power*214);
                q.z+=a*21;q.x+=4*sinf(phase+6*a);
                if(atXY(q.x,q.y).visibility==255){
                    v=project3(q);
                    glow(dst.x+k*v.x,dst.y+k*v.y,scale*1.25f,0xff9a32,power*254);
                }
            }
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
        }
        for(int j=0;j<(big?7:3);j++){
            float u=(age-560)*.00043f-j/(big?7.f:3.f);
            if(u<0)continue;
            u-=floorf(u);
            float h=big?1.f:.59f;
            WorldPoint q=p;
            q.x+=h*(6*sinf(m->angle+j)-33*u*u*breeze(p,now*.001f));
            q.y+=h*(7*cosf(m->angle+j)+13*u);
            q.z+=h*(2+53*u);
            if(atXY(q.x,q.y).visibility!=255)continue;
            WorldPoint v=project3(q);
            if(v.x<-100||v.y<-100||v.x>dst.w/k+100||v.y>dst.h/k+100)continue;
            float scale=k*mag/fmaxf(.15f,1-v.z*invDistance);
            float opacity=limit(7*u,0,1)*(1-u)*(1-life)*(1-.68f*wetness);
            glow(dst.x+k*v.x,dst.y+k*v.y,scale*h*(10+25*u),0x433e38,opacity*93);
            if(quality){
                // Roll a lighter, wind-sheared lobe off the plume.
                WorldPoint w=q;
                w.x+=h*(5+5*u)*cosf(7*u+j);
                w.y+=h*(5+7*u)*sinf(9*u+j);w.z+=h*6*u;
                if(atXY(w.x,w.y).visibility==255){
                    WorldPoint b=project3(w);
                    glow(dst.x+k*b.x,dst.y+k*b.y,scale*h*(6+16*u),0x867a69,opacity*80);
                }
            }
            if(quality&&wetness>.05f)
                glow(dst.x+k*v.x,dst.y+k*v.y,scale*h*(6+21*u),0xc9ced1,
                     wetness*limit(8*u,0,1)*(1-u)*(1-life)*57);
        }
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
static void rubble(SDL_Rect dst,float k,const Blast *b,float s,float t){
    if(t>1.36f||atXY(b->p.x,b->p.y).material==2)return;
    unsigned seed=b->seed^0x592ae2bdu;
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
    for(int j=0;j<10;j++){
        float a=(j+sampleSeed(&seed))*.62832f,life=.54f+.46f*sampleSeed(&seed);
        float d=b->radius*(.78f+1.16f*sampleSeed(&seed)),u=t/life;
        WorldPoint q=b->p;
        float dx=d*cosf(a),dy=d*sinf(a);
        q.x+=dx*u-4*u*u*breeze(q,b->when*.001f);q.y+=dy*u+1.5f*u*u;
        if(u>1.36f||atXY(q.x,q.y).visibility!=255)continue;
        WorldPoint floor=project3(q);
        float x=dst.x+k*floor.x,y=dst.y+k*floor.y,fade=limit((1.36f-u)*3,0,1);
        glow(x,y,s*(2+3*u),0x241b16,95*fade);
        // A low ring of disturbed soil and a single smaller bounce.
        glow(x,y,s*b->radius*(.36f+.58f*u),0xb69e81,65*fade*limit(5*u,0,1));
        q.z+=b->radius*(u<1?4*u*(1-u):3*(u-1)*(1.36f-u));
        WorldPoint v=project3(q);
        x=dst.x+k*v.x;y=dst.y+k*v.y;
        float spin=a+u*(7+j),size=s*(.9f+.055f*b->radius);
        segment(x-size*cosf(spin),y-size*sinf(spin),x+size*cosf(spin),y+size*sinf(spin),
                fmaxf(1,size),j&1?0x47392d:0x302c28,219*fade);
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
// Limit extra bloom around packed formations. Only actors submitted to
// this frame contribute. Nothing queries hidden positions or changes a cue.
static float traffic[16][24];
static void measureTraffic(void){
    memset(traffic,0,sizeof traffic);
    for(int i=0;i<live_count;i++){
        const Actor *a=live+i;
        if(!a->submitted||a->role==4||a->role==2||a->health<=0)continue;
        WorldPoint p=project3(actorPos(a));
        if(p.x<0||p.y<0||p.x>=camW||p.y>=camH)continue;
        float x=p.x*(22.f/camW)+.5f,y=p.y*(14.f/camH)+.5f;
        int u=(int)x,v=(int)y;
        x-=u;y-=v;
        traffic[v][u]+=(1-x)*(1-y);traffic[v][u+1]+=x*(1-y);
        traffic[v+1][u]+=(1-x)*y;traffic[v+1][u+1]+=x*y;
    }
}
static float crowding(WorldPoint p){
    if(p.x<0||p.y<0||p.x>=camW||p.y>=camH)return 0;
    int x=1+(int)(p.x*(22.f/camW)),y=1+(int)(p.y*(14.f/camH));
    x=SDL_min(22,x);y=SDL_min(14,y);
    float sum=0;
    for(int i=y-1;i<=y+1;i++)for(int j=x-1;j<=x+1;j++)sum+=traffic[i][j];
    return auSmooth((sum-3.f)*.075f);
}
static void paintBlasts(SDL_Rect dst,float k,unsigned now){
    if(!motion||!flare)return;
    for(int j=0;j<64;j++){
        Blast *b=blasts+j;
        float t=(now-b->when)*.001f;
        if(!b->when||t>2.3f||atXY(b->p.x,b->p.y).visibility!=255)continue;
        WorldPoint q=b->p;
        float r=b->radius;
        q.z+=r*.35f;
        WorldPoint pos=project3(q);
        float x=dst.x+k*pos.x,y=dst.y+k*pos.y;
        float s=k*mag/fmaxf(.12f,1.f-pos.z*invDistance);
        if(r<5){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
            glow(x,y,s*(3+t*8),0xb8a490,90*limit(1-2*t,0,1));continue;
        }
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
        rubble(dst,k,b,s,t);
        float density=crowding(pos);
        float flash=limit(1-t/.23f,0,1)*(1-.43f*density);
        glow(x,y,s*r*(.73f+1.4f*t),0xff913d,73*flash*flash);
        glow(x,y,s*r*.42f,0xffecb5,88*flash);
        unsigned seed=b->seed;
        // White-hot core, a shock ring along the ground, rolling fireballs.
        glow(x,y,s*r*(.9f+2.2f*t),0xfff8e0,235*(1-.57f*density)*limit(1-t/.16f,0,1));
        ring(dst,k,b->p,r*(.5f+6.f*t),s*3*limit(1-t/.55f,0,1)+1,0xffe2b0,137*limit(1-t/.55f,0,1));
        for(int n=0;n<5;n++){
            float delay=.07f*n,u=(t-delay)/.75f,ang=6.2831853f*sampleSeed(&seed),off=r*(.2f+.5f*sampleSeed(&seed));
            if(u<=0||u>=1)continue;
            WorldPoint p=b->p;
            p.x+=cosf(ang)*off;p.y+=sinf(ang)*off;p.z+=r*(.3f+1.5f*u);
            WorldPoint a=project3(p);
            unsigned col=u<.25f?0xfff0b8:u<.55f?0xff9a34:0xc8401a;
            glow(dst.x+k*a.x,dst.y+k*a.y,s*r*(.45f+.6f*u),col,215*(1-.32f*density)*(1-u)*(1-u));
        }
        glow(x,y,s*r*1.25f,0xb3340c,70*limit(1-t/2.f,0,1));
        // Particles use a local seed. Their parabolic paths live in map
        // coordinates, so rotating the camera also rotates the debris.
        for(int n=0;n<18;n++){
            float angle=6.2831853f*sampleSeed(&seed),life=.34f+.84f*sampleSeed(&seed);
            float velocity=r*(.66f+1.5f*sampleSeed(&seed)),u=t/life;
            velocity*=1+.32f*cosf(angle-.02454f*(b->seed&255));
            if(u>=1)continue;
            WorldPoint p=b->p;
            p.x+=cosf(angle)*velocity*t;p.y+=sinf(angle)*velocity*t;
            p.z+=r*(.1f+4.6f*u*(1-u));
            if(atXY(p.x,p.y).visibility!=255)continue;
            WorldPoint a=project3(p);
            glow(dst.x+k*a.x,dst.y+k*a.y,s*(.9f+1.4f*(1-u)),0xffbc74,111*(1-u));
            // A short burning trail behind each fragment.
            float back=fmaxf(0,t-.05f),ub=back/life;
            WorldPoint p2=b->p;
            p2.x+=cosf(angle)*velocity*back;p2.y+=sinf(angle)*velocity*back;p2.z+=r*(.1f+4.6f*ub*(1-ub));
            WorldPoint a2=project3(p2);
            segment(dst.x+k*a2.x,dst.y+k*a2.y,dst.x+k*a.x,dst.y+k*a.y,s*1.1f+1,0xff8a30,150*(1-u));
        }
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_BLEND);
        for(int n=0;n<16;n++){
            float drift=sampleSeed(&seed)-.5f;
            WorldPoint p=q;p.x+=r*(drift-.64f*t);p.y+=r*(sampleSeed(&seed)-.5f);
            p.z+=r*t*(.75f+sampleSeed(&seed));
            if(atXY(p.x,p.y).visibility!=255)continue;
            WorldPoint a=project3(p);
            glow(dst.x+k*a.x,dst.y+k*a.y,s*r*(.29f+.6f*t),0x2b2826,74*(1-.54f*density)*limit(t*5,0,1)*(1-t/2.3f));
        }
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
// The original SDL effects remain available if the volume shader is unavailable.
static void ring(SDL_Rect dst,float k,WorldPoint c,float r,float wt,unsigned color,float alpha){
    if(alpha<2)return;
    WorldPoint before={0};
    for(int i=0;i<=40;i++){
        float a=i*.15707963f;
        WorldPoint q=project3((WorldPoint){c.x+r*cosf(a),c.y+r*sinf(a),c.z});
        if(i)segment(dst.x+k*before.x,dst.y+k*before.y,dst.x+k*q.x,dst.y+k*q.y,wt,color,alpha);
        before=q;
    }
}
static void superDraw(SDL_Rect dst,float k,unsigned now){
    if(!motion||!flare)return;
    SDL_Rect field={dst.x,dst.y,camW*k,camH*k};
    // A storm overhead: the field dims and flickers.
    if(!skyDrawn&&stormLive&&now-lastStorm<2600u){
        float f=limit((2600u-(now-lastStorm))/900.f,0,1);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        box(field.x,field.y,field.w,field.h,0x0a1226,(int)(92*f));
    }
    for(int j=0;j<48;j++){
        SuperFx *e=supers+j;
        if(!e->kind||e->kind==SW_DESCENT)continue;
        if(skyDrawn&&(e->kind==SW_NUKE||e->kind==SW_BOLT))continue;
        float t=(now-e->when)*.001f;
        WorldPoint c=project3(e->p);
        float x=dst.x+k*c.x,y=dst.y+k*c.y;
        float s=k*mag/fmaxf(.12f,1-c.z*invDistance);
        unsigned seed=e->seed;
        SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
        if(e->kind==SW_NUKE){
            if(t>9){e->kind=0;continue;}
            // White-out, then the fireball, the ground shock and the rising cloud.
            if(t<.9f)box(field.x,field.y,field.w,field.h,0xfff4dc,(int)(235*powf(1-t/.9f,2)));
            float grow=1-expf(-t*2.4f),fade=limit(1-t/6.5f,0,1);
            glow(x,y,s*(90+330*grow),0xff7a1e,150*fade);
            glow(x,y-s*30*grow,s*(60+170*grow),0xffd27a,205*fade*fade);
            glow(x,y-s*20,s*(40+70*grow),0xfffbe6,255*limit(1-t/1.6f,0,1));
            for(int w=0;w<3;w++){
                float rt=t-w*.28f;
                if(rt<=0||rt>3.2f)continue;
                ring(dst,k,e->p,60+rt*(310-40*w),s*(6-1.4f*w)*(1-rt/3.2f)+1,w?0xffb060:0xfff0d0,230*(1-rt/3.2f));
            }
            // Stem and cap, built from lit puffs that climb and roll outward.
            float rise=limit(t/5.5f,0,1),top=40+270*sqrtf(rise);
            for(int n=0;n<26;n++){
                float u=sampleSeed(&seed),a=6.2831853f*sampleSeed(&seed),wob=sampleSeed(&seed);
                int cap=n>=12;
                float h=cap?top*(.86f+.2f*u):top*u*.85f;
                float spread=cap?(38+95*rise)*(.35f+.65f*wob):12+16*wob;
                WorldPoint q=e->p;
                q.x+=cosf(a+t*.35f)*spread;q.y+=sinf(a+t*.35f)*spread;q.z+=h;
                WorldPoint v=project3(q);
                float heat=limit(1-t/(cap?5.5f:3.8f),0,1);
                unsigned col=heat>.6f?0xffc46a:heat>.3f?0xd9632a:0x7a3a26;
                glow(dst.x+k*v.x,dst.y+k*v.y,s*(cap?46+40*rise:24+14*wob),col,(cap?120:95)*fade*(.45f+.55f*heat));
            }
            // Embers left on the ground.
            glow(x,y,s*(150+60*sinf(t*3.1f)),0xb3340c,70*fade);
        }else if(e->kind==SW_BOLT){
            if(t>.55f){e->kind=0;continue;}
            float life=1-t/.55f,flick=(sampleSeed(&seed)>.3f||t<.12f)?1:.45f;
            // Sheet flash, then a forked bolt from the cloud base to the ground.
            if(t<.14f)box(field.x,field.y,field.w,field.h,0xcfe0ff,(int)(70*(1-t/.14f)));
            WorldPoint a=e->p;a.z+=430;a.x+=(sampleSeed(&seed)-.5f)*120;a.y+=(sampleSeed(&seed)-.5f)*120;
            for(int branch=0;branch<3;branch++){
                WorldPoint from=a,goal=e->p;
                int steps=branch?5:11;
                if(branch){
                    float u=.25f+.4f*sampleSeed(&seed);
                    from.x=a.x+(e->p.x-a.x)*u;from.y=a.y+(e->p.y-a.y)*u;from.z=a.z+(e->p.z-a.z)*u;
                    goal=from;goal.x+=(sampleSeed(&seed)-.5f)*260;goal.y+=(sampleSeed(&seed)-.5f)*260;goal.z-=120+90*sampleSeed(&seed);
                }
                WorldPoint prev=project3(from);
                for(int i=1;i<=steps;i++){
                    float u=i/(float)steps,jit=i<steps?1:0;
                    WorldPoint q={from.x+(goal.x-from.x)*u+jit*(sampleSeed(&seed)-.5f)*46,
                                  from.y+(goal.y-from.y)*u+jit*(sampleSeed(&seed)-.5f)*46,from.z+(goal.z-from.z)*u};
                    WorldPoint v=project3(q);
                    float x0=dst.x+k*prev.x,y0=dst.y+k*prev.y,x1=dst.x+k*v.x,y1=dst.y+k*v.y;
                    segment(x0,y0,x1,y1,s*(branch?3.2f:6.5f),0x5d8cff,90*life*flick);
                    segment(x0,y0,x1,y1,s*(branch?1.2f:2.4f)+1,0xf2f7ff,250*life*flick);
                    prev=v;
                }
            }
            glow(x,y,s*(70+90*t),0xbfd4ff,230*life);
            glow(x,y,s*150,0x4a78ff,110*life);
            ring(dst,k,e->p,18+150*t,s*2+1,0xdfe9ff,170*life);
        }else{
            float span=e->kind==SW_PSI?2.6f:1.5f;
            if(t>span){e->kind=0;continue;}
            float u=t/span,life=1-u;
            unsigned core=e->kind==SW_IRON?0xff3a22:e->kind==SW_CHRONO?0x7fd0ff:0xc86bff;
            unsigned pale=e->kind==SW_IRON?0xffc0a0:e->kind==SW_CHRONO?0xf0fbff:0xf3d6ff;
            float reach=e->kind==SW_PSI?330:150;
            // The chronosphere draws inward; the others burst outward.
            float r=e->kind==SW_CHRONO?reach*(1-u):reach*sqrtf(u);
            glow(x,y,s*(60+reach*.5f*(e->kind==SW_CHRONO?life:u)),core,190*life);
            glow(x,y,s*38,pale,235*life*life);
            ring(dst,k,e->p,r,s*4*life+1,pale,235*life);
            ring(dst,k,e->p,r*.72f,s*2.2f*life+1,core,170*life);
            for(int n=0;n<10;n++){
                float a=6.2831853f*sampleSeed(&seed)+t*(e->kind==SW_CHRONO?4.f:1.2f),d=r*(.5f+.5f*sampleSeed(&seed));
                WorldPoint q=e->p;q.x+=cosf(a)*d;q.y+=sinf(a)*d;q.z+=30*sampleSeed(&seed)+(e->kind==SW_IRON?40*u:0);
                WorldPoint v=project3(q);
                glow(dst.x+k*v.x,dst.y+k*v.y,s*(7+7*life),pale,200*life);
            }
        }
    }
    SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
}
#ifdef AU_TEST
static unsigned observed;
int cueReady(const char *name){
    if(!strcmp(name,"loss"))return !!(observed&256);
    if(!strcmp(name,"destruction"))return !!(observed&128);
    if(!strcmp(name,"dispatch")||!strcmp(name,"shut")){
        for(int j=0;j<live_count;j++){
            Actor *a=live+j;
            if(!a->ownStructure||a->model!=56||a->build<1||!a->submitted)continue;
            if(!strcmp(name,"dispatch")?a->gate>.96f:a->gate<.01f&&a->workRate<.01f)return 1;
        }
        return 0;
    }
    if(!strcmp(name,"shots"))return (observed&(1<<SHOT))&&(observed&(1<<PROJECTILE));
    if(!strcmp(name,"battle"))return !!(observed&(1<<BLAST));
    if(!strcmp(name,"fire"))return !!(observed&(1<<FLAME));
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role!=2||a->model<50||a->model>52)continue;
        if(!strcmp(name,"fold"))return a->mission==18&&a->build>.03f&&a->build<.29f;
        if(!strcmp(name,"pad"))return a->mission==18&&a->build>.33f&&a->build<.58f;
        if(!strcmp(name,"roof"))return a->mission==18&&a->build>.68f&&a->build<.96f;
        if(!strcmp(name,"sell"))return a->mission==19&&a->build>.33f&&a->build<.58f;
    }
    return 0;
}
#endif
// The host's smoke and scorch frames contain palette-translucent
// pixels. Separate their contribution from the underlying terrain.
// Keep opaque flame cores and the small command flashes exact.
static uint32_t effectColor(FxPixel p,int kind){
    unsigned c=p.rgb;
    int r=(c>>11)*255/31,g=((c>>5)&63)*255/63,b=(c&31)*255/31;
    int a=255;
    if((kind==SPRITE||kind==SMOKE||kind==BLAST||kind==FLAME)&&
       !(r>=235&&g>=90&&r-b>120)&&!(r>=239&&g>=222)){
        int base=p.prior;
        int dr=r-(base>>11)*255/31,dg=g-((base>>5)&63)*255/63,db=b-(base&31)*255/31;
        int delta=abs(dr)+abs(dg)+abs(db);
        // A faint color shift should only lightly tint the new ground.
        // Use the observed delta to reconstruct straight-alpha source.
        if(delta<288){
            a=14+delta*241/288;
            float k=(255-a)/(float)a;
            r=(int)limit(r+dr*k,0,255);
            g=(int)limit(g+dg*k,0,255);
            b=(int)limit(b+db*k,0,255);
            // Palette blending across red paving can produce a cyan
            // residual. Keep drifting ash neutral without recoloring
            // sprite or flame cores.
            if((kind==SMOKE||kind==BLAST)&&b>r+9){
                int ash=(2*r+3*g+b)/6;
                r=ash;g=ash;b=ash+2;
            }
        }
    }
    return (uint32_t)a<<24|r<<16|g<<8|b;
}
static void combatDraw(SDL_Rect dst,float k,const uint8_t *px,int pitch,unsigned now){
    static FxStamp frame;
    static SDL_Texture *tiles[FX_SLOTS];
    static uint32_t rgba[FX_SIDE*FX_SIDE];
    takeDeaths(now);
#ifdef AU_TEST
    observed=0;
    // A confirmed loss can precede the first large host burst. Capture
    // the original explosion in progress, once the host has advanced the debris.
    for(unsigned i=0;i<64;i++)if(blasts[i].when&&blasts[i].radius>40){
        unsigned age=now-blasts[i].when;
        if(age==0)observed|=256;
        if(age>=100&&age<=280)observed|=128;
    }
#endif
    // Light the ground and debris first. The extra flash must never bleach
    // the original highlights, or obscure the native sprite silhouette.
    measureTraffic();
    groundDust(dst,k,now);
    smoulder(dst,k,now);
    paintBlasts(dst,k,now);
    superDraw(dst,k,now);
    for(int j=0;j<FX_SLOTS;j++){
        SDL_AtomicLock(&effectLock);
        FxStamp *src=fxQueue+j;
        // The native draw can be one tick ahead of the frame callback.
        // Always validate against the exact presented image below.
        int age=(int)(tick-src->frame);
        int active=src->id&&age>=-1&&age<=2;
        if(active)memcpy(&frame,src,offsetof(FxStamp,px)+src->n*sizeof(FxPixel));
        SDL_AtomicUnlock(&effectLock);
        if(!active)continue;
        FxStamp *f=&frame;
        // A second, native sprite would cover the animated volume.
        if(skyDrawn&&replacedSkyCue(f,frameStamp))continue;
        int x=f->x+f->mapX-sceneX,y=f->y+f->mapY-sceneY,shown=0;
        long sumX=0,sumY=0;
        memset(rgba,0,sizeof(*rgba)*f->width*f->height);
        for(int i=0;i<f->n;i++){
            FxPixel p=f->px[i];int u=x+f->dx+p.x,v=y+f->dy+p.y;
            if((unsigned)u>=(unsigned)camW||(unsigned)v>=(unsigned)camH)continue;
            if(((const uint16_t*)(px+v*pitch))[u]!=p.rgb)continue;
            rgba[p.y*f->width+p.x]=effectColor(p,f->kind);
            sumX+=p.x;sumY+=p.y;
            shown++;
        }
        if(!shown||shown*16<f->n)continue;
        float z=limit(f->z*RISE/104.f,-2*RISE,40*RISE);
        WorldPoint p={x-camW*.5f+sceneX,(y-camH*.5f+sceneY)*2+1.7320508f*z,z};
        WorldPoint q=project3(p);
        if(q.x<-160||q.y<-160||q.x>camW+320||q.y>camH+192)continue;
        float busy=crowding(q);
        // Only emit after matching this sprite against the actual frame.
        if(motion&&(f->kind==SHOT||f->kind==PROJECTILE))shotPath(f,p,dst,k,busy,now);
        if(f->kind==FLAME||f->kind==BLAST||f->kind==SHOT){
            WorldPoint source=p;
            source.z+=f->kind==FLAME?13.f:9.f;
            float size=limit(sqrtf(shown),3,45);
            float power=f->kind==BLAST?.83f:f->kind==FLAME?.54f:.69f;
            emitLight(source,26+size*1.76f,power*(1-.37f*busy),f->kind==SHOT?105:245,f->id);
        }
        float s=k*mag/fmaxf(.12f,1-q.z*invDistance);
        if(!tiles[j]){
            tiles[j]=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,FX_SIDE,FX_SIDE);
            if(!tiles[j])continue;
            SDL_SetTextureBlendMode(tiles[j],SDL_BLENDMODE_BLEND);
        }
        // Preserve the original palette at normal framing. Linear sampling
        // at this size blends tiny flashes into translucent black edges.
        SDL_SetTextureScaleMode(tiles[j],nativeLens()?SDL_ScaleModeNearest:SDL_ScaleModeLinear);
        SDL_Rect from={0,0,f->width,f->height};
        if(SDL_UpdateTexture(tiles[j],&from,rgba,4*f->width))continue;
        float u=dst.x+k*(nativeLens()?x:q.x),v=dst.y+k*(nativeLens()?y:q.y);
        SDL_FRect to={u+f->dx*s,v+f->dy*s,s*f->width,s*f->height};
        if(flare&&motion&&(f->kind==FLAME||f->kind==SHOT)){
            SDL_SetTextureBlendMode(flare,SDL_BLENDMODE_ADD);
            glow(u,v,s*limit(4+.57f*sqrtf(shown),5,32),0xff9836,(f->kind==SHOT?102:46)*(1-.58f*busy));
        }
        if(flare&&motion&&f->kind==SHOT){
            // Muzzle flash: hot core, halo and a star that turns each frame.
            float fx=to.x+s*sumX/shown,fy=to.y+s*sumY/shown,turn=f->frame*1.9f+f->id*.37f;
            float hot=s*(1-.45f*busy);
            glow(fx,fy,hot*14,0xff8a24,145*(1-.48f*busy));
            glow(fx,fy,hot*6,0xfff6d8,225*(1-.31f*busy));
            for(int n=0;n<4;n++){
                float a=turn+n*1.5707963f,l=hot*(n&1?7:12);
                segment(fx,fy,fx+cosf(a)*l,fy+.6f*sinf(a)*l,hot+1,0xffe9b0,186*(1-.75f*busy));
            }
        }
        if(flare&&motion&&f->kind==PROJECTILE){
            float fx=to.x+s*sumX/shown,fy=to.y+s*sumY/shown;
            glow(fx,fy,s*8,0xffb04a,120*(1-.63f*busy));
            glow(fx,fy,s*3.2f,0xfffbe8,235*(1-.35f*busy));
        }
        SDL_RenderCopyF(renderer,tiles[j],&from,&to);
#ifdef AU_TEST
        observed|=1u<<f->kind;
        if(getenv("AURORA_FX_TRACE"))fprintf(stderr,"[cue] %u %s %d at %d %d matched %d\n",f->frame,f->name,f->kind,x,y,shown);
#endif
    }
}
