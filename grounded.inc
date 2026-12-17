#include "model-fit.h"
// The sun atlas stores caster height in red. Its green channel carries a
// separate, soft falloff from the actual contact patch in map coordinates.
static void sunVertex(float x,float twiceY){
    glVertex2f((x-sunWindow[0])*2.f*sunWindow[2],(2.f*sunWindow[1]-twiceY)*sunWindow[3]);
}
static void footprint(float x,float y,float width,float length,float a,float strength,
                      float inset,float softness,int square,int w,int h){
    (void)w;(void)h;
    float c=cosf(a),s=sinf(a);
    for(int ring=0;ring<3;ring++){
        glBegin(GL_QUAD_STRIP);
        for(int i=0;i<=24;i++){
            float angle=i*.26179939f,u=cosf(angle),v=sinf(angle);
            if(square){
                float f=1.f/sqrtf(sqrtf(u*u*u*u+v*v*v*v));
                u*=f;v*=f;
            }
            for(int b=0;b<2;b++){
                int j=ring+b;
                float f=j==0?0:j==1?inset:j==2?1.:1.+softness;
                float q=u*width*f,r=v*length*f;
                float alpha=strength*(j==0?1.f:j==1?.89f:j==2?.40f:0);
                glColor4f(0,alpha,alpha,1); // write only the masked channel
                sunVertex(x+c*q-s*r,2*y+s*q+c*r);
            }
        }
        glEnd();
    }
}
static void contactMap(int w,int h){
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glColorMask(0,1,0,0);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    int old=getenv("AURORA_OLD_CONTACT")!=0;
    for(int i=0;i<live_count;i++){
        Actor *a=live+i;
        if(a->air>0||a->chute||beyondSun(a->sx,a->sy,120*a->scale,60*a->scale))continue;
        float x=a->sx,y=a->sy,s=a->scale,angle=a->a-.78539816f;
        if(a->role==2){
            float r=(a->model>=60&&a->model<=63?24:33)*s;
            r*=fminf(1,.26f+a->build*1.45f);
            // Match the placed foundation's real aspect ratio. Give the
            // edge a narrow dark seam and a wider, lighter contact shadow.
            Footprint plan=footprintFor(a->mesh);
            float dx=r,dy=r;
            if(plan.width&&plan.depth&&a->mesh<400){
                float unit=2*r/(plan.width+plan.depth);
                dx=plan.width*unit;dy=plan.depth*unit;
            }
            footprint(x,y,dx,dy,.78539816f,.46,.92,.41,1,w,h);
            footprint(x,y,dx*1.027f,dy*1.027f,.78539816f,.68,.94,.109,1,w,h);
        }else if(a->role==0 && a->model<20){
            float len=(a->model<3?25:a->model==3?30:a->model<8?34:23)*s;
            float width=(a->model<3?13.1:a->model<8?16:11.7)*s;
            if(old)footprint(x,y,len,width,angle,.96,.72,.52,1,w,h);else footprint(x,y,len*.93,width*.99,angle,.35,.72,.37,1,w,h);
            for(int j=-1;j<=1;j+=2){
                float offset=j*width*.79;
                if(old)footprint(x-sinf(angle)*offset,y+.5*cosf(angle)*offset,len*.94,width*.29,angle,.37,.76,.96,1,w,h);else footprint(x-sinf(angle)*offset,y+.5*cosf(angle)*offset,len*.94,width*.28,angle,.61,.79,.64,1,w,h);
            }
        }else if(a->role==1){
            footprint(x,y,4.6*s,3.45*s,angle,.68,.49,1.09,0,w,h);
            if(auUsesPose(a->mesh)){
                AUBeast b=auBeast(a->mesh);
                float cs=cosf(angle),sn=sinf(angle);
                if(auStyle(a->mesh)==AU_THRONE||auStyle(a->mesh)==AU_FLOAT)continue;
                if(a->anim>=16&&a->anim<=22)continue;
                AUPalette joints;
                const AUPalette *pose=auActorPose(&joints,a);
                for(int j=0;j<(b.hip>0?4:2);j++){
                    if(a->mesh==AU_P_DNOA&&j<2)continue;
                    float side=(j&1)?-1.f:1.f,front=j<2?1.f:-1.f;
                    int bone=b.hip>0?auPaw(j):AU_LBOOT+j;
                    const float *p=pose->joint[bone].m;
                    float fx=b.hip>0?front*(b.span+.03f*b.hip)+.52f:.26f+1.51f*side;
                    float fy=b.hip>0?side*(.779f*b.girth+(a->mesh==AU_P_ALL?2.041f:0.f)):
                                     side*1.868f*auWidth(a->mesh);
                    float dx=s*(p[0]*fx+p[4]*fy+p[12]),dy=s*(p[1]*fx+p[5]*fy+p[13]);
                    float dz=p[2]*fx+p[6]*fy+p[14];
                    float weight=.76f*(1.f-auSmooth(dz*.7f));
                    if(weight>.005f)footprint(x+cs*dx-sn*dy,y+.5f*(sn*dx+cs*dy),
                        2.13f*s,1.27f*s,angle,weight,.64,.83,0,w,h);
                }
            }else if(a->model>=30&&a->model<43){
                // Follow each heel using the stride in world.vert. Fade the
                // short contact patch as the foot lifts clear of the ground.
                float variation=((a->id>>4)&31)*.032258f;
                float v=fminf(1,fmaxf(0,(a->velocity-.018f)/.372f));
                float speed=v*v*(3-2*v),phase=a->travel/(20*s)+.58f*variation;
                float cs=cosf(angle),sn=sinf(angle);
                for(int j=-1;j<=1;j+=2){
                    float f=phase+(j<0?.5f:0);
                    f-=floorf(f);
                    float u=fmaxf(0,2*f-1);
                    float travel=5-20*f+20*u*u*(3-2*u);
                    float idle=-.32f+j*(1.51f+(variation-.5f)*.87f);
                    float dx=s*(idle+(travel-idle)*speed+.56f),dy=j*s*(1.8f-.35f*speed);
                    float weight=.76f*(1-speed*sinf(3.141593f*u));
                    footprint(x+cs*dx-sn*dy,y+.5f*(sn*dx+cs*dy),2.13f*s,1.27f*s,angle,weight,.64,.83,0,w,h);
                }
            }
        }else if(a->role==4)footprint(x,y,8*s,7*s,0,.62,.52,.99,0,w,h);
    }
    // Blue is a ground-only wear mask. A maximum blend keeps the same
    // darkness through a turn or when a convoy follows the same path.
    if(flight&&motion){
        glColorMask(0,0,1,0);glBlendEquation(GL_MAX);
        // A separate ring keeps tracks from immediately evicting craters.
        for(unsigned j=0;j<SCAR_COUNT;j++){
            const Mark *m=scars+((scarHead-1-j)%SCAR_COUNT);
            unsigned age=frameStamp-m->birth;
            if(!m->birth)break;
            if(!m->scorch)continue;
            float x=m->x-sceneX,y=m->y-sceneY,r=m->radius;
            if(beyondSun(x,y,2*r,r))continue;
            WorldPoint ground={m->x-camW*.5f,2*m->y-camH+1.7320508f*m->elevation,m->elevation};
            LandCell cell=atXY(ground.x,ground.y);
            if(cell.visibility!=255||cell.material==2||cell.span||fabsf(cellZ(cell)-ground.z)>RISE*.8f)continue;
            float strength=.98f-.18f*limit(age/150000.f,0,1);
            footprint(x,y,r,r*.86f,m->angle,strength,.55,.6,0,w,h);
            for(int i=0;i<3;i++){
                float a=m->angle+2.095f*i;
                footprint(x+.82f*r*cosf(a),y+.41f*r*sinf(a),r*.52f,r*.27f,a,
                          .8f*strength,.45,.64,0,w,h);
            }
        }
        glBegin(GL_QUADS);
        for(unsigned j=0;j<4096;j++){
            const Mark *m=marks+((markHead-1-j)&4095);
            unsigned age=frameStamp-m->birth;
            if(!m->birth||age>32000)break;
            float x=m->x-sceneX,y=m->y-sceneY;
            if(beyondSun(x,y,30,30))continue;
            if(m->scorch){
                if(age>13000)continue;
                glEnd();
                footprint(x,y,m->radius,m->radius,0,.86f*(1-age/13000.f),.47f,.57f,0,w,h);
                glBegin(GL_QUADS);
                continue;
            }
            float fade=1-age/(32000.f-17000.f*wetness);
            if(fade<=0)continue;
            float c=cosf(m->angle),s=sinf(m->angle);
            // The shoulder and the deeper centre fade at different rates.
            for(int band=0;band<2;band++){
                glColor4f(0,0,(band?.374f:.196f)*fade,1);
                for(int j=0;j<4;j++){
                    float u=(j<2?-1.f:.17f)*m->radius;
                    float v=(j==0||j==3?-.52f:.52f)*m->width*(band?.73f:1.15f);
                    sunVertex(x+c*u-s*v,2*y+s*u+c*v);
                }
            }
        }
        glEnd();glBlendEquation(GL_FUNC_ADD);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();
    glColorMask(1,1,1,1);
}
