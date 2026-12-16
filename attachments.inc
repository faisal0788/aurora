// Decorative geometry is drawn after the visible models into the same colour
// and depth targets. It never writes to the pick attachment or the simulation.
static WorldPoint buildingSocket(const Actor *a,float x,float y,float z){
    // Match the building turn, separate vertical scale and floor in world.vert.
    WorldPoint p=actorPos(a);
    float k=.7071067812f*a->scale;
    p.x+=(x-y)*k;p.y+=(x+y)*k;p.z+=(z-2.58f)*a->vertical;
    return p;
}

typedef struct {float iw,ih;int sun;} AttachmentView;
static void attachVertex(AttachmentView view,WorldPoint p){
    if(view.sun){
        // Match world.vert in the sun pass. The alpha channel contains
        // the height of this piece of cloth, including the current sway.
        glColor4f(0,0,0,p.z/1024.f);
        glVertex2f((p.x+p.z*airPlane[2]-airPlane[0])/1536.f,
                  -(p.y+p.z*airPlane[3]-airPlane[1])/1536.f);
        return;
    }
    WorldPoint v=project3(p);
    float w=1-v.z*invDistance;
    glVertex4f((view.iw*v.x-1)*w,(1-view.ih*v.y)*w,-v.z/4096.f,w);
}
static void attachTint(unsigned rgb,float shade){
    float k=shade*(1-.52f*night)/255.f;
    glColor3f((rgb>>16)*k,((rgb>>8)&255)*k,(rgb&255)*k);
}

#ifdef AU_TEST
static void traceSocket(const Actor *a,const char *kind,WorldPoint pin){
    if(!getenv("AURORA_ATTACH_TRACE"))return;
    WorldPoint origin=actorPos(a),v=project3(pin);
    fprintf(stderr,"[socket] %u %s %x %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.8f\n",
        a->sample,kind,(unsigned)a->id,a->mesh,origin.x,origin.y,origin.z,pin.x,pin.y,pin.z,v.x,v.y,
        focus.x,focus.y,focus.z,centerX,centerY,mag,yaw,tilt,a->scale,invDistance);
}
#endif

// The ramp and intake are in different places on the two Blender models.
// Each grain has a short arc under the lip, then travels into the mill.
static void refineryIntake(AttachmentView view,const Actor *a,float seconds){
    int allied=a->mesh==302;
    float x=allied?15.55f:13.1f,y=allied?5.1f:.85f;
    float z=allied?10.66f:10.2f,deck=allied?7.4f:4.2f;
#ifdef AU_TEST
    traceSocket(a,"intake",buildingSocket(a,x,y,z));
#endif
    unsigned seed=(unsigned)a->id*2654435761u;
    glBegin(GL_TRIANGLES);
    for(int j=0;j<26;j++){
        float rate=1.05f+.54f*sampleSeed(&seed);
        float age=seconds*rate+sampleSeed(&seed);
        float u=age-floorf(age),side=sampleSeed(&seed)-.5f;
        float size=.27f+.39f*sampleSeed(&seed);
        float h=z-(z-deck)*u*u;
        float reach=(1.1f+sampleSeed(&seed)*4.8f)*u;
        WorldPoint p=buildingSocket(a,x+reach,y+side*(5.7f+2.7f*u),h);
        float r=size*a->scale;
        WorldPoint tip=p;tip.z+=r;
        WorldPoint edge[4]={{p.x-r,p.y,p.z},{p.x,p.y-r,p.z},{p.x+r,p.y,p.z},{p.x,p.y+r,p.z}};
        for(int i=0;i<4;i++){
            attachTint(j%3==0?0xffed9c:0xfda72d,i==1?1.33f:i==2?.88f:.68f);
            attachVertex(view,edge[i]);attachVertex(view,edge[(i+1)&3]);attachVertex(view,tip);
        }
    }
    glEnd();
}

// Use the exact chest pose uploaded for this draw, including idle movement.
// A non-humanoid passenger instead has a pair of fixed sling mounts.
static WorldPoint riserMount(const Actor *a,const float *m,float side){
    float x=0,y=side*3.3f,z=17.3f;
    if(m){
        x=m[4]*y+m[8]*z+m[12];
        float v=m[5]*y+m[9]*z+m[13];
        z=m[6]*y+m[10]*z+m[14];y=v;
    }
    float angle=a->a-.78539816f,c=cosf(angle),s=sinf(angle);
    WorldPoint p=actorPos(a);
    p.x+=(c*x-s*y)*a->scale;p.y+=(s*x+c*y)*a->scale;p.z+=z*a->vertical;
    return p;
}
static void suspension(AttachmentView view,const Actor *a,float seconds){
    AUPalette scratch;
    const float *m=auUsesPose(a->mesh)?auActorPose(&scratch,a)->joint[AU_CHEST].m:NULL;
    WorldPoint mounts[2]={riserMount(a,m,-1),riserMount(a,m,1)};
    WorldPoint hub={(mounts[0].x+mounts[1].x)*.5f,(mounts[0].y+mounts[1].y)*.5f,
                    (mounts[0].z+mounts[1].z)*.5f};
#ifdef AU_TEST
    if(!view.sun)traceSocket(a,"harness",hub);
#endif
    float t=seconds*1.74f+((unsigned)a->id%137)*.137f;
    float roll=.055f*sinf(t),sway=3.6f*sinf(.81f*t);
    float scale=a->role==1?a->scale:1.5f;
    hub.x+=scale*sway;hub.y+=scale*1.8f*cosf(t);hub.z+=scale*(31.5f-.03f*sway*sway);
    // Panel seams run from a reinforced skirt to a small central vent.
    enum {PANELS=16,STEPS=PANELS*2,RINGS=6};
    WorldPoint cloth[STEPS][RINGS+1];
    float light[STEPS][RINGS+1];
    float radius=23.1f*scale;
    for(int i=0;i<STEPS;i++){
        float az=i*(6.28318531f/STEPS)+.31f,c=cosf(az),s=sinf(az);
        for(int j=0;j<=RINGS;j++){
            float arc=.095f+j*(1.439f/RINGS),u=cosf(arc),v=sinf(arc);
            float rib=(i&1)?1.f:.966f;
            float r=radius*u*rib;
            float lift=radius*(.61f*v+roll*u*c)+scale*((i&1)?1.08f*u:0);
            cloth[i][j]=(WorldPoint){hub.x+r*c,hub.y+r*s,hub.z+lift};
            float sun=.52f*c-.68f*s;
            light[i][j]=(.68f+.21f*v+.33f*sun*u)*((i&1)?1.13f:.84f);
        }
    }
    // Do not cast the subpixel rigging. The canopy and its central
    // opening use exactly the same geometry in both passes.
    if(!view.sun){
        // Attach the near and far groups to their corresponding shoulder.
        glBegin(GL_LINES);
        for(int i=0;i<STEPS;i+=2){
            WorldPoint hem=cloth[i][0];
            int side=(hem.x-hub.x)*(mounts[1].x-mounts[0].x)+(hem.y-hub.y)*(mounts[1].y-mounts[0].y)>0;
            attachTint(0x302c27,1);attachVertex(view,mounts[side]);
            attachTint(0x96866b,1);attachVertex(view,hem);
        }
        glEnd();
    }
    unsigned team=tint_team(a->color);
    glBegin(GL_QUADS);
    for(int i=0;i<STEPS;i++){
        int next=(i+1)%STEPS;
        for(int j=0;j<RINGS;j++){
            unsigned clothColor=j==0||j==RINGS-1?team:
                               (i/2%2==0?0xb9b9a7:0xa5a692);
            attachTint(clothColor,light[i][j]);attachVertex(view,cloth[i][j]);
            attachTint(clothColor,light[next][j]);attachVertex(view,cloth[next][j]);
            attachTint(clothColor,light[next][j+1]);attachVertex(view,cloth[next][j+1]);
            attachTint(clothColor,light[i][j+1]);attachVertex(view,cloth[i][j+1]);
        }
    }
    glEnd();
}
#include "wreckage.inc"
static void beginAttachments(void){
    glUseProgram(0);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glShadeModel(GL_SMOOTH);
}
static void drawAttachments(int w,int h,int sun){
    AttachmentView view={2.f/w,2.f/h,sun};
    int active=0;
    float seconds=motion?(frameStamp%3600000)*.001f:0;
    for(int i=0;i<live_count;i++){
        const Actor *a=live+i;
        if((!sun&&!a->submitted)||a->health<=0)continue;
        int chute=a->chute&&a->role<2;
        int refinery=!sun&&a->role==2&&(a->mesh==302||a->mesh==325)&&a->build>=.99f;
        if(!chute&&!refinery)continue;
        if(!active){beginAttachments();active=1;}
        if(chute)suspension(view,a,seconds);
        if(refinery)refineryIntake(view,a,seconds);
    }
    if(!sun&&motion&&ruinHead){
        if(!active){beginAttachments();active=1;}
        scatterWreckage(view);
    }
    if(active){
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();
    }
}
