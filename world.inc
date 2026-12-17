#include "world.h"
#include "programs.h"
#ifndef AU_ORBIT
#define flight 0
#define wants3D() 0
#endif
#include <png.h>
int mesh_ready,battlefieldX,battlefieldY;
static GLuint cavityProgram,surfaceTex,worldProgram,modelBuffer,modelIndex,meshVAO,meshFbo,meshColor,meshDepth,meshPick,meshOwner;
#include "studio/lookup.h"
static unsigned counts[AU_TABLE_WORDS];
static float bounds[AU_SLOT_COUNT][3];
static int meshSlot(const Actor *a){
    return a->mesh>=84&&a->mesh<AU_SLOT_COUNT?a->mesh:a->model;
}
static int targetW,targetH;
static float fieldDensity;
static Hit readPick(float x,float y){
    static unsigned serial;
    static int oldX,oldY;
    static Hit last;
    if(!flight||!pickReady||!mesh_ready||x<0||y<0||x>=camW||y>=camH)return (Hit){0};
    int u=(int)(x*targetW/(camW+168)),v=targetH-1-(int)(y*targetH/(camH+32));
    if(serial==pickSerial&&u==oldX&&v==oldY)return last;
    // Called from the video thread, on input or a fallback cursor only.
    // The sidebar can reuse the color/depth buffers but never writes here.
    GLint fb,oldRead;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&fb);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,meshFbo);
    glGetIntegerv(GL_READ_BUFFER,&oldRead);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    unsigned char c[4]={0};
    glReadPixels(u,v,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);
    glPopClientAttrib();
    glReadBuffer(oldRead);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);
    Hit hit={0};
    if(c[3]==64){
        int index=c[0]+256*c[1]-1;
        if((unsigned)index<(unsigned)live_count)hit=(Hit){MODEL_HIT,0,0,index};
    }else if(c[3]>=128&&c[3]<192){
        hit=(Hit){GROUND_HIT,c[0]+256*c[2]-8192,c[1]+256*(c[3]-128)-8192,-1};
    }
    last=hit;serial=pickSerial;oldX=u;oldY=v;
    return hit;
}
static int uni(const char *name){return glGetUniformLocation(worldProgram,name);}
#include "studio/personnel_pose.h"
#include "studio/personnel_runtime.inc"
static GLuint factoryTex;
static GLuint loadAtlas(const char *file, GLenum unit){
    GLuint texture=0;
    png_image pic={.version=PNG_IMAGE_VERSION};
    if(png_image_begin_read_from_file(&pic,file)){
        pic.format=PNG_FORMAT_RGBA;
        void *data=malloc(PNG_IMAGE_SIZE(pic));
        if(data&&png_image_finish_read(&pic,NULL,data,0,NULL)){
            glActiveTexture(unit);glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
            GLint row,alignment;
            glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,pic.width,pic.height,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,row);glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glActiveTexture(GL_TEXTURE0);
        }
        free(data);png_image_free(&pic);
    }
    return texture;
}
static void setMaterials(void){
    glUniform1i(uni("earth"),1);glUniform1i(uni("facades"),2);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,surfaceTex);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,factoryTex);
    glActiveTexture(GL_TEXTURE0);
}
#include "sky.inc"
static void initCavity(void){
    GLuint v=load_shader(GL_VERTEX_SHADER,"#version 120\nvarying vec2 location;void main(){location=gl_MultiTexCoord0.xy;gl_Position=gl_Vertex;}");
    GLuint f=load_shader(GL_FRAGMENT_SHADER,cavitySource);
    if(!v||!f)return;
    GLuint p=glCreateProgram();
    glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
    glDeleteShader(v);glDeleteShader(f);
    int valid;glGetProgramiv(p,GL_LINK_STATUS,&valid);
    if(valid)cavityProgram=p;
    else glDeleteProgram(p);
}
#include "temporal.inc"
static void shadeCavities(float viewW,float viewH,float scale,float u,float v,int field,float distant){
    if(!quality||!cavityProgram)return;
    glUseProgram(cavityProgram);
    glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,meshOwner);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,meshDepth);
    glActiveTexture(GL_TEXTURE0);
    #define CP(name) glGetUniformLocation(cavityProgram,name)
    glUniform1i(CP("owners"),4);
    glUniform1i(CP("layer"),0);glUniform1i(CP("depthField"),1);
    glUniform2f(CP("texel"),1.45f/targetW,1.45f/targetH);
    // Integrate samples inside a single output pixel on the 2x target.
    // Native resolution uses the material shader without a spatial filter.
    float ratio=field?targetH/(viewH*fieldDensity):1.f;
    float step=ratio>1.99f?.5f:0.f;
    glUniform3f(CP("reconstruction"),step/targetW,step/targetH,distant);
    glUniform2f(CP("radius"),scale*u/viewW,scale*v/viewH);
    glUniform1f(CP("range"),flight&&u==1&&v==1?8192.f:(viewH+180.f)*1.73205f/.825f);
    glUniform1f(CP("quality"),quality);
    fieldOptics(viewW,viewH,field);
    #undef CP
}
const char *auTilesPath=AU_TILES;
#include "silhouette.inc"
#include "compact-index.inc"
static void setupGrove(void);
// Build CPU-only index streams while the game loads. GL calls stay on
// the render thread. The warm-up and upload use one validated file handle.
static FILE *openLibrary(void){
    FILE *f=fopen(AU_BUFFER,"rb");if(!f)return NULL;
    char version[8];
    if(fread(version,8,1,f)!=1||memcmp(version,"AURORA04",8)||
       fread(counts,sizeof counts,1,f)!=1||counts[0]>16000000||counts[1]>32000000||
       fread(bounds,sizeof bounds,1,f)!=1){fclose(f);return NULL;}
    for(int i=0;i<AU_SLOT_COUNT;i++){
        unsigned first=counts[2+2*i],amount=counts[3+2*i];
        if(first>counts[1]||amount>counts[1]-first||amount%3){fclose(f);return NULL;}
    }
    return f;
}
static struct {
    FILE *file;
    long base;
    SDL_Thread *worker;
    unsigned *index;
    size_t bytes;
    int started;
    SDL_atomic_t ready;
} warm;
static int SDLCALL warmIndices(void *arg){
    FILE *f=arg;
    size_t bytes=4ull*counts[1];
    if(fseek(f,warm.base+20L*counts[0],SEEK_SET))return 1;
    unsigned *data=malloc(bytes);
    if(!data||fread(data,1,bytes,f)!=bytes){free(data);return 1;}
    warm.index=appendShadows(f,warm.base,data,&bytes);
    warm.bytes=bytes;SDL_AtomicSet(&warm.ready,1);
    return 0;
}
void warmWorld(void){
    if(warm.started||meshFbo||worldProgram||getenv("AURORA_VOXELS"))return;
    warm.started=1;
    warm.file=openLibrary();
    if(!warm.file)return;
    warm.base=ftell(warm.file);
    if(warm.base>=0)warm.worker=SDL_CreateThread(warmIndices,"model-index",warm.file);
#ifdef AU_TEST
    if(warm.worker)fprintf(stderr,"[preload] started %u\n",SDL_GetTicks());
#endif
}
static FILE *takeLibrary(void){
    warm.started=1;
    if(!warm.file)return openLibrary();
    if(warm.worker){
        SDL_WaitThread(warm.worker,NULL);
        warm.worker=NULL;
#ifdef AU_TEST
        fprintf(stderr,"[preload] ready %u bytes %zu\n",SDL_GetTicks(),warm.bytes);
#endif
    }
    FILE *f=warm.file;warm.file=NULL;
    if(warm.base<0||fseek(f,warm.base,SEEK_SET)){
        free(warm.index);warm.index=NULL;fclose(f);
        return openLibrary();
    }
    return f;
}
static void initGPU(void){
    if(!SDL_GL_GetCurrentContext())return;
#ifdef _WIN32
    if(!auroraGL())return;
#endif
    FILE *f=takeLibrary();if(!f)return;
    GLuint vs=load_shader(GL_VERTEX_SHADER,vertex3d),fs=load_shader(GL_FRAGMENT_SHADER,pixel3d);
    if(!vs||!fs){free(warm.index);warm.index=NULL;fclose(f);return;}
    worldProgram=glCreateProgram();glAttachShader(worldProgram,vs);glAttachShader(worldProgram,fs);
    glBindAttribLocation(worldProgram,6,"info");glBindAttribLocation(worldProgram,7,"axle");glLinkProgram(worldProgram);
    glDeleteShader(vs);glDeleteShader(fs);int ok;
    glGetProgramiv(worldProgram,GL_LINK_STATUS,&ok);
    if(!ok){
        char reason[2048]={0};
        glGetProgramInfoLog(worldProgram,sizeof reason,NULL,reason);
        fprintf(stderr,"[Aurora] World link failed %s\n",reason);
        free(warm.index);warm.index=NULL;fclose(f);return;
    }
    GLint oldVAO,oldBuffer;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVAO);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&oldBuffer);
    glGenVertexArrays(1,&meshVAO);glBindVertexArray(meshVAO);
    long vertices=ftell(f);
    for(int j=0;j<2;j++){
        size_t size=counts[j]*(j?4:20);
        void *data=NULL;
        if(j&&warm.index){
            size=warm.bytes;data=warm.index;warm.index=NULL;
        }else{
            data=malloc(size);
            if(!data&&warm.index){free(warm.index);warm.index=NULL;data=malloc(size);}
            if(!data||fread(data,1,size,f)!=size){ok=0;free(data);break;}
            if(j)data=appendShadows(f,vertices,data,&size);
        }
        if(j)size=packIndices(data,size);
        GLuint *v=j?&modelIndex:&modelBuffer;
        GLenum t=j?GL_ELEMENT_ARRAY_BUFFER:GL_ARRAY_BUFFER;
        glGenBuffers(1,v);glBindBuffer(t,*v);glBufferData(t,size,data,GL_STATIC_DRAW);
        free(data);
    }
    free(warm.index);warm.index=NULL;fclose(f);
    glEnableClientState(GL_VERTEX_ARRAY);glVertexPointer(3,GL_SHORT,20,(void*)0);
    glEnableClientState(GL_NORMAL_ARRAY);glNormalPointer(GL_BYTE,20,(void*)6);
    glEnableVertexAttribArray(6);glVertexAttribPointer(6,3,GL_UNSIGNED_BYTE,GL_FALSE,20,(void*)9);
    glEnableVertexAttribArray(7);glVertexAttribPointer(7,3,GL_SHORT,GL_FALSE,20,(void*)12);
    glBindVertexArray(oldVAO);glBindBuffer(GL_ARRAY_BUFFER,oldBuffer);
    if(!ok)return;
    setupGrove();
    surfaceTex=loadAtlas(AU_EARTH,GL_TEXTURE1);
    factoryTex=loadAtlas(AU_WORKS,GL_TEXTURE2);
    glGenFramebuffers(1,&meshFbo);glGenTextures(1,&meshColor);glGenTextures(1,&meshDepth);glGenTextures(1,&meshPick);
    initCavity();initSky();
    fprintf(stderr,"[Aurora] GPU mesh library %u triangles, atlases %u %u on %s\n",counts[1]/3,surfaceTex,factoryTex,glGetString(GL_RENDERER));
}
// Hover feedback can use the frame that has just been presented. Fetch
// that one pixel before recording draw work for the next frame. A read
// at the end of the draw serialises the CPU and GPU on crowded maps.
// Clicks, placement and drag mapping always use readPick directly.
#ifdef AU_ORBIT
static struct {
    unsigned serial;
    float x,y,zoom,yaw,pitch;
    WorldPoint center;
    int pending,valid,w,h,id,mesh,owner;
} hoverSample;
static void samplePresentedHover(void){
    hoverSample.valid=0;
    if(!hoverSample.pending)return;
    hoverSample.pending=0;
    if(!flight||!mesh_ready||!pickReady||hoverSample.serial!=pickSerial)return;
    Hit h=readPick(hoverSample.x,hoverSample.y);
    hoverSample.id=0;
    if(h.kind==MODEL_HIT&&live[h.index].role!=4){
        const Actor *a=&live[h.index];
        hoverSample.id=a->id;hoverSample.mesh=a->mesh;hoverSample.owner=a->owner;
    }
    hoverSample.zoom=mag;hoverSample.yaw=sa;hoverSample.pitch=si;hoverSample.center=focus;
    hoverSample.w=targetW;hoverSample.h=targetH;
    hoverSample.valid=1;
}
static int hoverModel(float x,float y){
    int reuse=hoverSample.valid&&hoverSample.serial+1==pickSerial&&
        hoverSample.x==x&&hoverSample.y==y&&hoverSample.w==targetW&&hoverSample.h==targetH&&
        hoverSample.zoom==mag&&hoverSample.yaw==sa&&hoverSample.pitch==si&&
        hoverSample.center.x==focus.x&&hoverSample.center.y==focus.y&&hoverSample.center.z==focus.z;
    hoverSample.x=x;hoverSample.y=y;hoverSample.serial=pickSerial;hoverSample.pending=1;
    if(reuse){
        if(hoverSample.id)for(int i=0;i<live_count;i++){
            const Actor *a=live+i;
            if(a->id==hoverSample.id&&a->mesh==hoverSample.mesh&&a->owner==hoverSample.owner&&a->submitted)return i;
        }
        return -1;
    }
    Hit h=readPick(x,y);
    return h.kind==MODEL_HIT&&live[h.index].role!=4?h.index:-1;
}
#endif
int nativeBacking(void){
    // The orbit renderer rebuilds the battlefield and draws the HUD from
    // native pixels. Only the flat view needs the four legacy voxel samples.
    return mesh_ready&&flight&&wants3D();
}
int economyMode(void){return !quality;}
void prepare_world(int w,int h){
    static int tried,economyWidth=1280;
#ifdef AU_ORBIT
    if(w>0&&h>0)samplePresentedHover();
    else hoverSample.pending=hoverSample.valid=0;
#endif
    mesh_ready=0;pickReady=0;
    if(!tried){
        tried=1;
        const char *preset=getenv("AURORA_QUALITY"),*width=getenv("AURORA_FIELD_WIDTH");
        if(preset&&!SDL_strcasecmp(preset,"economy"))quality=0;
        if(preset&&!SDL_strcasecmp(preset,"balanced"))balanced=1;
        if(width){
            char *end;
            long pixels=strtol(width,&end,10);
            if(!*end&&pixels>=640&&pixels<=3840)economyWidth=(int)pixels;
        }
        initGPU();
    }
    if(!meshFbo||getenv("AURORA_VOXELS")||w<=0||h<=0)return;
    static int limit,software;
    if(!limit){
        const char *name=(const char*)glGetString(GL_RENDERER);
        software=name&&(strstr(name,"llvmpipe")||strstr(name,"softpipe")||strstr(name,"Software Rasterizer"));
        int maxTexture,maxDepth;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&maxDepth);
        limit=maxTexture<maxDepth?maxTexture:maxDepth;
    }
    int scale=(quality && !balanced && !software && (!wants3D()||w<=1920) && w<=3840 && h<=2160 && w*2<=limit && h*2<=limit && !getenv("AURORA_NATIVE_AA"))?2:1;
    int displayW=w,displayH=h;
    w*=scale;h*=scale;
    // Color, depth and picking share one target. Keep UI and camera coordinates unchanged.
    // Balanced keeps High lighting, shadows and motion. Spend at most a
    // 1440p frame on the world, preserving aspect ratio on ultrawides too.
    int cap=!quality?economyWidth:w;
    if(quality&&balanced&&(long long)w*h>2560*1440)
        cap=(int)sqrt((double)2560*1440*w/h);
    if(w>cap&&cap>0){
        h=(int)(((long long)h*cap+w/2)/w);
        if(h<1)h=1;
        w=cap;
    }
    int needOwners=quality&&cavityProgram;
    if(targetW!=w||targetH!=h||needOwners!=(meshOwner!=0)){
        int fb,prev,rbo;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&fb);
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&rbo);glGetIntegerv(GL_TEXTURE_BINDING_2D,&prev);
        glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
        glBindTexture(GL_TEXTURE_2D,meshColor);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        // Match the alternate history target when sampling near a viewport edge.
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,meshColor,0);
        glBindTexture(GL_TEXTURE_2D,meshPick);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,meshPick,0);
        // The pick target must keep terrain coordinates under placement
        // ghosts and non-interactive scenery. Keep shading IDs independent.
        if(needOwners){
            if(!meshOwner)glGenTextures(1,&meshOwner);
            glBindTexture(GL_TEXTURE_2D,meshOwner);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,w,h,0,GL_RG,GL_UNSIGNED_BYTE,NULL);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,meshOwner,0);
        }else if(meshOwner){
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,0,0);
            glDeleteTextures(1,&meshOwner);
            meshOwner=0;
        }
        glBindTexture(GL_TEXTURE_2D,meshDepth);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,meshDepth,0);
        int ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER,fb);glBindTexture(GL_TEXTURE_2D,prev);glBindRenderbuffer(GL_RENDERBUFFER,rbo);
        if(!ok)return;
        resetHistory();targetW=w;targetH=h;
        fprintf(stderr,"[Aurora] Mesh target %dx%d for %dx%d display\n",w,h,displayW,displayH);
    }
    mesh_ready=1;
}
static void rgb3(int field,unsigned c){glUniform3f(field,(c>>16)/255.f,((c>>8)&255)/255.f,(c&255)/255.f);}
static unsigned tint_team(int n){
    switch(n){
      case 21:return 0x0858f6;case 29:return 0xffe02e;case 11:return 0xf02b21;case 17:return 0x14b854;
      case 5:return 0xb0c8dc;case 13:return 0xffa51e;case 15:return 0x00e1ef;case 19:return 0xff661a;
    }
    return 0xb945f8;
}
static unsigned tint_base(Actor *a){
    switch(a->mesh){
#include "studio/fleet_tints.inc"
#include "studio/civil_tints.inc"
        default:break;
    }
#include "studio/soviet-colors.inc"
    int m=a->model;
    if(m<8)return (unsigned[]){0x8d929c,0x88785f,0x776b85,0x82735e,0x737e8d,0x857255,0x676379,0x697686}[m];
    if(m==31||m==34||m==51||m==54||a->name[0]=='N')return 0x948066;
    if(m==36||a->name[0]=='Y')return 0x7e7589;
    if(m==30||m==39)return 0x7d856e;
    return m>=50?0x98a2a5:0x788382;
}
static GLuint sunFbo,sunColor,sunDepth,reliefTexture;
// Civic windows and production areas contribute to the same capped
// world-space light list as blast flashes. No allocation or light pass.
static int civicLot(const Actor *a){
    if(a->role!=2||a->ownStructure||a->mesh<400)return 0;
    return !strncmp(a->name,"CANEWY",6)||!strncmp(a->name,"CATEXS",6)||
           !strncmp(a->name,"CAWASH",6)||!strncmp(a->name,"CASANF",6)||
           !strncmp(a->name,"CALOND",6)||!strncmp(a->name,"CAPARS",6);
}
static int productionHall(int slot){return slot==301||slot==324||slot==342;}
static void bindFieldLighting(GLuint program){
    float data[12][4],scores[6]={0};
    int n=0;
    if(quality&&motion&&flight)for(int i=-24;i<live_count;i++){
        float energy,radius,green=.43f,blue=.108f;
        WorldPoint p;
        if(i< -12){
            const Mark *m=scars+((scarHead-1-(i+24))%SCAR_COUNT);
            unsigned age=frameStamp-m->birth;
            float life=age/(m->radius>16?22500.f:8100.f);
            if(!m->scorch||!m->birth||age<560||life>=1.f)continue;
            p=(WorldPoint){m->x-.5f*camW,2*m->y-camH+1.7320508f*m->elevation,m->elevation};
            LandCell cell=atXY(p.x,p.y);
            if(cell.material==2||cell.span)continue;
            p.z+=m->radius*.48f;
            radius=m->radius*2.3f;
            float t=age*.001f+m->angle;
            energy=(1-life)*(1-life)*(.61f+.12f*sinf(13*t)+.069f*sinf(26.1f*t))*(1-.84f*wetness);
            green=.34f;blue=.054f;
        }else if(i<0){
            LocalLight *l=localLights+(i+12);
            unsigned age=frameStamp-l->born;
            if(age>=l->span)continue;
            float life=1.f-age/(float)l->span;
            p=l->p;energy=life*life*l->power;radius=l->radius;
        }else{
            const Actor *a=live+i;
            if(a->role!=2||a->build<.96f)continue;
            int hall=productionHall(a->mesh),civic=civicLot(a);
            if(a->health>=.58f&&(!hall&&!civic))continue;
            p=actorPos(a);
            if(atXY(p.x,p.y).visibility!=255)continue;
            if(a->health<.58f){
                float t=(frameStamp%3600000)*.001f+((unsigned)a->id%71);
                energy=(.58f-a->health)*(.88f+.12f*sinf(13*t)+.094f*sinf(21*t))*(1-.34f*wetness);
                radius=limit(60*a->scale,42,108);
                p.z+=13*a->vertical;
            }else{
                // Place the fixture outside the lintel, facing the apron.
                energy=(.26f*night+(hall?.17f*a->workRate:0))*(1-a->powerLoss);
                if(energy<.005f)continue;
                radius=hall?47:55;
                green=hall?.84f:.61f;blue=hall?.68f:.28f;
                float reach=(hall?21.f:16.f)*a->scale;
                p.x+=reach;p.y+=reach;p.z+=7*a->vertical;
            }
        }
        if(atXY(p.x,p.y).visibility!=255)continue;
        WorldPoint v=project3(p);
        float margin=mag*radius/fmaxf(.1f,1-v.z*invDistance);
        if(v.x< -margin||v.x>camW+168+margin||v.y< -margin||v.y>camH+32+margin)continue;
        float score=energy*radius;
        int slot=n;
        if(n==6){
            slot=0;
            for(int k=1;k<6;k++)if(scores[k]<scores[slot])slot=k;
            if(score<=scores[slot])continue;
        }else n++;
        scores[slot]=score;
        float *a=data[slot*2],*b=data[slot*2+1];
        a[0]=p.x;a[1]=p.y;a[2]=p.z;a[3]=1.f/(radius*radius);
        b[0]=energy;b[1]=energy*green;b[2]=energy*blue;b[3]=0;
    }
    glUniform1i(glGetUniformLocation(program,"sourceCount"),n);
    if(n)glUniform4fv(glGetUniformLocation(program,"sources[0]"),2*n,data[0]);
    glActiveTexture(GL_TEXTURE0+7);glBindTexture(GL_TEXTURE_2D,reliefTexture);
    glUniform1i(glGetUniformLocation(program,"relief"),7);
    glActiveTexture(GL_TEXTURE0);
}
static int sunReady;
// Red, green and blue share this window in ground coordinates. Coordinates
// are relative to the sprite origin, so native panning and orbit offsets
// cancel. The air layer keeps its own elevation-aware projection.
static float sunWindow[4];
static void groundWindow(int w,int h){
    float x=w*.5f,y=h*.5f,sx=w,sy=h;
#ifdef AU_ORBIT
    if(flight){
        // Quantise coverage in octaves. A static patch stays on exactly the
        // same texels while scrolling or turning, including outside the UI.
        sx=mag>=2.4f?1536.f:3072.f;
        if(mag<.93f || (perspective&&mag<1.35f) || (si<.385f&&mag<1.2f))sx=4608.f;
        sy=.5f*sx;
        float px=sx/3072.f,py=sy/2048.f;
        x=roundf(focus.x/px)*px+camW*.5f-sceneX;
        y=roundf((.5f*focus.y-.8660254f*focus.z)/py)*py+camH*.5f-sceneY;
    }
#endif
    sunWindow[0]=x;sunWindow[1]=y;sunWindow[2]=1.f/sx;sunWindow[3]=1.f/sy;
}
static int beyondSun(float x,float y,float rx,float ry){
    return (fabsf(x-sunWindow[0])-rx)*sunWindow[2]>.5f||
           (fabsf(y-sunWindow[1])-ry)*sunWindow[3]>.5f;
}
#ifdef AU_ORBIT
// Alpha in the sun atlas holds the highest airborne caster (height / 1024).
// A square of 3072 world units covers both axes through a quarter turn.
// Snap its origin to whole texels so camera tracking cannot move the samples.
static int airCasters;
static float airPlane[4];
static void drawAttachments(int w,int h,int sun);
static void airProjection(GLuint program){
    int loc=glGetUniformLocation(program,"airPlane");
    if(!flight||!quality||!airCasters){glUniform4f(loc,0,0,0,0);return;}
    // Same light direction and reach as a ground vehicle in world.vert.
    const float u=-1.30f*.54f,v=1.652f*.54f;
    airPlane[0]=roundf(focus.x+u*focus.z);airPlane[1]=roundf((focus.y+v*focus.z)/1.5f)*1.5f;
    airPlane[2]=u;airPlane[3]=v;
    glUniform4fv(loc,1,airPlane);
}
#endif
// Project conservative mesh bounds before doing any per-model pose work.
// The shadow pass still needs off-camera occluders. At perspective angles
// near the camera retain the model if its bounding volume crosses the lens.
static int outsideCamera(const Actor *a,int slot){
    if(!flight||a->air>0||a->chute||a->build<1)return 0;
    WorldPoint p=actorPos(a);
    const float *b=bounds[slot];
    float r=b[0]*a->scale+12.f,h=.5f*(b[2]-b[1])*a->vertical+12.f;
    p.z+=.5f*(b[1]+b[2])*a->vertical;
    float x=p.x-focus.x,y=p.y-focus.y,z=p.z-focus.z,along=sa*x+ca*y;
    float depth=co*along+si*z;
    float farW=1.f-(depth-co*r-si*h)*invDistance;
    if(farW<=0||1.f-(depth+co*r+si*h)*invDistance<=0)return 0;
    float sx=mag*(fabsf(ca*x-sa*y)-r);
    float sy=mag*(fabsf(si*along-co*z)-si*r-co*h);
    return sx>centerX*farW||sy>centerY*farW;
}
#include "grove.inc"
#include "water.inc"
static void drawEntities(int pass,int *stats){
    Grove groves[4]={0};
    int culling=0;
    int filterBacks=packedFormation&&pass!=3&&!getenv("AURORA_TWO_SIDED");
    if(filterBacks){glCullFace(GL_BACK);glFrontFace(GL_CW);}
    int mirror=pass==3?uni("waterZ"):-1;
    int hit=uni("hitCode"),cargo=uni("cargo");
    int act=uni("action"),anchor=uni("worldAnchor"),aloft=uni("aloft");
    int personPose=uni("auPerson[0]"),lod=uni("detailWeights");
    int ride=uni("ride"),operation=uni("operation");
    int drive=uni("drive"),flash=uni("flash"),variation=uni("variation");
    int sh=uni("shadow"),ori=uni("origin"),pose=uni("pose"),modelKey=uni("modelKey"),color=uni("team"),paint=uni("paint"),hp=uni("integrity");

    {
        glUniform1f(sh,pass);
        glUniform2f(uni("mapScroll"),sceneX,sceneY);
        for(int j=0;j<live_count;j++){
            Actor *a=live+j;
            if(!pass)a->submitted=0;
            // The flat view still uses the native screen-space atlas.
            if(pass==3){
                if(waterLevel[j]<0)continue;
                glUniform1f(mirror,waterLevel[j]);
            }else if(pass&&flight&&((pass==2)!=(a->air>0)))continue;
            float drop=pass&&!flight?.8660254f*a->air:0;
#ifdef AU_ORBIT
            // A partially exposed original tree may contribute just a few
            // canopy pixels. Only draw the full tree over established ground.
            if(flight&&a->role==2){
                // The anchor is the back corner cell; most foundations fit in 3x3.
                int cx=a->anchorU>>8,cy=a->anchorV>>8,open=0;
                int cols=3,rows=3;
                for(int v=0;v<rows&&!open;v++)for(int u=0;u<cols;u++){
                    int x=cx+u-visibleLand.x,y=cy+v-visibleLand.y;
                    if((unsigned)x<SIDE&&(unsigned)y<SIDE&&visibleLand.data[y*SIDE+x].visibility){open=1;break;}
                }
                if(!open)continue;
            }
            if(flight&&a->role==4){
                WorldPoint root=actorPos(a);
                if(!atXY(root.x,root.y).visibility)continue;
            }
#endif
            // Render the slab and the withdrawing cab together during the
            // handover. Both draws share the same ID in the selection buffer.
            int deploy=a->role==2&&a->model>=50&&a->model<=52&&a->mission==18&&a->build<.39f;
            int slabFirst=deploy&&a->build>.075f;
            for(int body=deploy&&!slabFirst;body<=deploy;body++){
                Actor shell;
                float folded=0;
                if(body){
                    float u=limit(a->build/.39f,0,1);
                    folded=u*u*(3-2*u);
                    shell=*a;
                    shell.role=0;shell.model=4+a->model-50;
                    strcpy(shell.name,((const char*[]){"AMCV","SMCV","PCV"})[a->model-50]);
                    shell.mesh=artSlot(shell.name);
                    shell.scale=shell.vertical=.962f;
                    shell.sy-=6*(1-folded);
                    a=&shell;
                }
                int id=a->model,slot=meshSlot(a);
                if((unsigned)slot>=AU_SLOT_COUNT||!counts[3+2*slot])continue;
                if(!pass&&outsideCamera(a,slot))continue;
                if(pass==1){
                    // Bound the entire projected caster, including the moving canopy.
                    const float *b=bounds[slot];
                    float r=b[0]*a->scale+22.f,z=fmaxf(fabsf(b[1]),fabsf(b[2]))*a->vertical;
                    float rx=r+.71f*z,ry=r*.5f+.45f*z+12;
                    if(beyondSun(a->sx,a->sy+drop,rx,ry))continue;
                }
                if(pass!=3&&instanceDraw&&flight&&a->role==4&&slot==id&&slot>=80&&slot<84&&
                   !a->workRate&&!a->pulse&&a->health>=1&&a->ground==0){
                    if(culling){glDisable(GL_CULL_FACE);culling=0;}
                    addTree(&groves[slot-80],a,slot,j,pass);
                    if(!pass){a->submitted=1;stats[4]++;}
                    continue;
                }
                glUniform2f(operation,a->unloading,a->powerLoss);
                glUniform4f(ride,a->pitch,a->bank,a->bounce,a->rotorPhase);
                auUploadPose(personPose,a);
    #ifdef AU_TEST
                if(!pass&&getenv("AURORA_FX_TRACE")){
                    static int logged[AU_SLOT_COUNT];
                    if(!logged[slot]++)fprintf(stderr,"[gpu-art] %s slot %d kind %d triangles %u\n",a->name,slot,id,counts[3+2*slot]/3);
                }
    #endif
                int firing=a->role==1&&(a->anim==4||a->anim==8||a->anim==22||a->anim==26||a->anim==29||a->anim==40||a->anim==41);
                if(slot==107||slot==93)glUniform2f(cargo,a->bedFill,a->gemShare);
                glUniform3f(act,a->role==0?a->recoil:firing,a->animTime,a->role==1?-a->fallen:folded);
                float yaw=a->a-.78539816f,yaw2=a->b-.78539816f;
                if(a->role==2||a->role==4)yaw=.78539816f;
                if(a->role==4)yaw+=((unsigned)a->id%37)*.169816f;
                glUniform1f(variation,((a->id>>4)&31)*.032258f);
                if(a->role==2||a->role==4)glUniform4f(drive,a->gate,a->workRate,0,a->build);
                else glUniform4f(drive,a->travel,a->velocity,a->lean,a->build);
                glUniform1f(flash,a->pulse*(a->role==2?.11f:.47f));
    #ifdef AU_ORBIT
                if(flight&&pass!=1){
                    if(!pass)glUniform2f(hit,((j+1)&255)/255.f,((j+1)>>8)/255.f);
                    WorldPoint p=actorPos(a);
                    glUniform3f(anchor,p.x,p.y,p.z);
                }
    #endif
                glUniform4f(ori,a->sx,a->sy+drop,a->scale,a->vertical);
                glUniform2f(aloft,a->air,a->curtain);
                glUniform4f(pose,yaw,yaw2,a->phase,a->ground);
                glUniform2f(modelKey,id,slot);
                glUniform1f(hp,a->health);
                rgb3(paint,tint_base(a));rgb3(color,tint_team(a->color));
                ShadowRange stream={counts[2+2*slot],counts[3+2*slot]};
                float projected=0;
                if(flight){
                    float depth=invDistance?project3(actorPos(a)).z*invDistance:0;
                    projected=mag/fmaxf(.1f,1.f-depth);
                }
                ModelDetail detail={0,1,stream};
                if(flight&&fieldMesh(slot)){
                    detail=pass==1?fieldDetail(slot,projected,fieldDensity):
                                   steadyDetail(slot,projected,fieldDensity,a);
                    if(!pass||pass==3)stream=detail.stream;
                }else if(flight&&!pass&&slot>=80&&slot<84&&distantRange[slot].amount&&
                         bounds[slot][2]*a->vertical*projected*fieldDensity<28.f){
                    stream=distantRange[slot];
                }
                glUniform2f(lod,detail.distant,detail.close);
                if(pass==1&&shadowRange[slot].amount){
                    stream=shadowRange[slot];
                    // A magnified contact shadow still benefits from the
                    // lit mesh. Use the cheaper joint-preserving silhouette
                    // when a caster occupies just a few dozen pixels.
                    if(flight&&projected>2.15f&&distantRange[slot].amount&&slot>=90&&slot<300)
                        stream=distantRange[slot];
                }
                // Dense formations spend most fragments on the backs of
                // small opaque solids. Preserve two-sided detail for sails,
                // wings, foliage, structures, close-ups and reflections.
                int solid=filterBacks&&projected<1.34f&&a->role<=1&&
                          (mobileMesh(slot)||auUsesPose(slot))&&!a->chute&&a->air<=0;
                if(culling!=solid){
                    if(solid)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
                    culling=solid;
                }
                drawRange(stream);
                if(!pass&&!live[j].submitted){live[j].submitted=1;stats[live[j].role]++;}
            }
        }
    }
    glUniform2f(lod,0,1);
    if(culling)glDisable(GL_CULL_FACE);
    if(filterBacks)glFrontFace(GL_CCW);
    for(int n=0;n<4;n++)drawGrove(&groves[n],80+n);
}
// Render a destroyed building or tree only in the colour pass. These shells
// never enter the actor list, selection buffer, or placement tests.
static void drawRuins(void){
    if(!flight||!motion||!ruinHead)return;
    for(int i=0;i<RUIN_LIMIT;i++){
        const Ruin *r=&ruins[i];
        unsigned age=frameStamp-r->born;
        int tree=r->actor.role==4;
        unsigned duration=tree?5100:1190+(((unsigned)r->actor.id>>5)%5)*115;
        if(!r->born||(!tree&&r->actor.role!=2)||age>=duration)continue;
        Actor a=r->actor;
        a.sx-=sceneX;a.sy-=sceneY;
        int slot=a.mesh;
        if((unsigned)slot>=AU_SLOT_COUNT||!counts[3+2*slot]||outsideCamera(&a,slot))continue;
        WorldPoint p=actorPos(&a);
        if(atXY(p.x,p.y).visibility!=255)continue;
        // Reserve high bytes 254 and 255 for unpickable crew and ruins.
        glUniform2f(uni("hitCode"),i/255.f,1);
        glUniform3f(uni("worldAnchor"),p.x,p.y,p.z);
        glUniform4f(uni("origin"),a.sx,a.sy,a.scale,a.vertical);
        glUniform4f(uni("pose"),.78539816f+(tree?((unsigned)a.id%37)*.169816f:0),0,0,0);
        glUniform2f(uni("modelKey"),a.model,slot);
        glUniform1f(uni("variation"),((a.id>>4)&31)*.032258f);
        glUniform1f(uni("integrity"),a.health);glUniform1f(uni("flash"),0);
        glUniform3f(uni("action"),0,0,0);glUniform2f(uni("aloft"),0,0);
        glUniform4f(uni("ride"),0,0,0,0);glUniform2f(uni("operation"),0,0);
        glUniform4f(uni("drive"),0,0,age/(float)duration,1);
        rgb3(uni("paint"),tint_base(&a));rgb3(uni("team"),tint_team(a.color));
        drawRange((ShadowRange){counts[2+2*slot],counts[3+2*slot]});
    }
}
#include "grounded.inc"
static void castLight(int w,int h,int displayH){
    fieldDensity=displayH/(float)h;
    countFormation();
    if(!mesh_ready||!quality)return;
    int fb,vao,prev,rb;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&fb);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    glGetIntegerv(GL_CURRENT_PROGRAM,&prev);glGetIntegerv(GL_RENDERBUFFER_BINDING,&rb);
    glPushAttrib(GL_ALL_ATTRIB_BITS);glActiveTexture(GL_TEXTURE0);
    if(!sunFbo){
        glGenFramebuffers(1,&sunFbo);glBindFramebuffer(GL_FRAMEBUFFER,sunFbo);
        glGenTextures(1,&sunColor);glBindTexture(GL_TEXTURE_2D,sunColor);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,3072,2048,0,GL_RGBA,GL_FLOAT,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sunColor,0);
        glGenRenderbuffers(1,&sunDepth);glBindRenderbuffer(GL_RENDERBUFFER,sunDepth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,3072,2048);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,sunDepth);
        sunReady=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        fprintf(stderr,"[Aurora] Sun depth atlas 3072x2048 %s\n",sunReady?"ready":"unavailable");
    }
    if(sunReady){
        glBindFramebuffer(GL_FRAMEBUFFER,sunFbo);
        glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
        glViewport(0,0,3072,2048);glColorMask(1,1,1,1);
        glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);glClearDepth(1);
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(worldProgram);glBindVertexArray(meshVAO);
        glUniform4f(uni("climate"),night,wetness,weather==2,0);
        glUniform2f(uni("view"),w,h);glUniform1f(uni("inspection"),0);
        glUniform1f(uni("clockTime"),motion?frameStamp*.001f:0);
        glColorMask(1,1,1,0);
        groundWindow(w,h);
        glUniform4fv(uni("sunWindow"),1,sunWindow);
        drawEntities(1,NULL);
#ifdef AU_ORBIT
        airCasters=0;
        if(flight)for(int i=0;i<live_count;i++){
            if(live[i].air>0){airCasters=1;break;}
        }
        if(airCasters){
            // Independent from red depth (ground), green contact and blue
            // scars. MAX keeps the sunward surface across overlapping wings.
            glColorMask(0,0,0,1);glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);glBlendEquation(GL_MAX);glBlendFunc(GL_ONE,GL_ONE);
            airProjection(worldProgram);
            drawEntities(2,NULL);
            drawAttachments(w,h,1);
            glBlendEquation(GL_FUNC_ADD);
        }
#endif
        contactMap(w,h);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,fb);glBindRenderbuffer(GL_RENDERBUFFER,rb);
    glBindVertexArray(vao);glUseProgram(prev);glPopAttrib();
}
#ifdef AU_ORBIT
#include "land.inc"
#include "attachments.inc"
#endif
static void drawShipWakes(int w,int h,unsigned now);
void render_world(int w,int h,int k,int ww,int wh,SDL_Rect dst,SDL_Texture *source){
    if(!mesh_ready||(!live_count&&!flight)||dst.w<=0||dst.h<=0)return;
    fieldDensity=dst.h/(float)h;
    int fb,oldVAO,prev;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&fb);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVAO);glGetIntegerv(GL_CURRENT_PROGRAM,&prev);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glActiveTexture(GL_TEXTURE0);
    if(SDL_GL_BindTexture(source,NULL,NULL)){glPopAttrib();return;}
    glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
    advanceHistory();
    glViewport(0,0,targetW,targetH);
    // Color and pick samples use the very same fragment and depth test.
    // Keep this attachment away from shadows and the sidebar preview.
    GLenum targets[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2};
    int ownerPass=flight&&meshOwner;
    if(flight){
        glDisable(GL_DITHER);
        glDrawBuffers(ownerPass?3:2,targets);
    }
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);glClearDepth(1);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
#ifdef AU_ORBIT
    if(ownerPass)glDrawBuffers(2,targets); // Leave the ground at owner zero.
    if(flight){
        drawLand(w,h);
        drawShipWakes(w,h,frameStamp);
    }
#endif
    glUseProgram(worldProgram);
#ifdef AU_ORBIT
    projection(worldProgram);
    if(flight){
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,veil);glActiveTexture(GL_TEXTURE0);
        glUniform1i(uni("veil"),4);
        glUniform3f(uni("veilRect"),visibleLand.x,visibleLand.y,1.f/SIDE);
    }
#endif
    glBindVertexArray(meshVAO);
    glUniform2f(uni("resolution"),targetW,targetH);glUniform2f(uni("view"),w,h);
    glUniform1f(uni("inspection"),0);glUniform1i(uni("field"),0);setMaterials();
    glUniform1f(uni("clockTime"),motion?frameStamp*.001f:0);
    int stats[5]={0};
    glUniform3f(uni("lens"),left,topEdge,mag);
    glUniform4f(uni("climate"),night,wetness,weather==2,0);
    glUniform1i(uni("sunlight"),3);
    glUniform1f(uni("shadowed"),sunReady&&quality);
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,sunColor);glActiveTexture(GL_TEXTURE0);
    // Placement targets the land under a building, including a blocked cell.
    if(mouseUI.n)targets[1]=GL_NONE;
    if(flight)glDrawBuffers(ownerPass?3:2,targets);
    bindFieldLighting(worldProgram);
    // Use the final display footprint, including the user's logical
    // playfield size. Fade back to the close-up shader as models grow.
    float distant=flight?1.f-auSmooth((fieldDensity*mag-.80f)/1.15f):0.f;
    float ratio=targetH/(float)dst.h;
    glUniform2f(uni("materialFilter"),1.f+distant*fmaxf(0.f,ratio-1.f),distant);
    drawEntities(0,stats);
    if(ownerPass){
        targets[1]=GL_NONE;
        glDrawBuffers(3,targets);
    }else glDrawBuffer(GL_COLOR_ATTACHMENT0);
    drawRuins();
#ifdef AU_ORBIT
    if(flight){
        drawCrew();
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        drawAttachments(w,h,0);
    }
#endif
    pickReady=flight;
    pickSerial++;
    glDisable(GL_SCISSOR_TEST);
    glBindVertexArray(oldVAO);glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glViewport(dst.x,wh-dst.y-dst.h,dst.w,dst.h);
    glUseProgram(0);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
    SDL_GL_UnbindTexture(source);
    glActiveTexture(GL_TEXTURE0);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,meshColor);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glColor4f(1,1,1,1);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    shadeCavities(w,h,mag,1,1,flight,distant);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);
    glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);
    glEnd();
    skyDrawn=0;
    if(flight){
        collectSky(frameStamp);
        if(motion)drawSky(dst,w,h,wh,fb);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();
    glUseProgram(prev);glPopAttrib();
#ifdef AU_TEST
    static int nth;
    if(nth++%70==0)fprintf(stderr,"[GPU] %dx%d vehicles %d people %d sites %d air %d trees %d error=%x\n",targetW,targetH,stats[0],stats[1],stats[2],stats[3],stats[4],glGetError());
#endif
    (void)k;(void)ww;
}
// Detail viewport in unused space below the production queue. It renders the
// live selection from the same indexed vertex buffer as the field.
static void renderPortrait(Actor *p,int x,int y,int w,int h,SDL_Surface *card){
    if(!p || !mesh_ready || !meshFbo || !w || !h)return;
    // The sidebar can be larger than the Economy target on a high-DPI display.
    // Fit the preview into the shared buffer before scaling it back to the UI.
    int rw=2*w<targetW?2*w:targetW,rh=2*h<targetH?2*h:targetH;
    if(card&&(card->w!=rw||card->h!=rh||card->pitch<4*rw||card->pitch%4))return;
    int ww,wh,fb,vao,prev;
    SDL_GetRendererOutputSize(renderer,&ww,&wh);SDL_RenderFlush(renderer);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&fb);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_CURRENT_PROGRAM,&prev);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
    if(past.skipW<rw)past.skipW=rw;
    if(past.skipH<rh)past.skipH=rh;
    glViewport(0,0,rw,rh);glEnable(GL_SCISSOR_TEST);glScissor(0,0,rw,rh);
    glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);glClearColor(0,0,0,0);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(meshVAO);glUseProgram(worldProgram);
    setMaterials();
    glUniform4f(uni("ride"),0,0,0,0);glUniform2f(uni("operation"),0,0);
    glUniform4f(uni("drive"),p->travel,p->velocity,0,1);glUniform1f(uni("flash"),0);
    glUniform1f(uni("variation"),((p->id>>4)&31)*.032258f);
    glUniform3f(uni("action"),0,p->animTime,0);
    glUniform2f(uni("cargo"),p->bedFill,p->gemShare);
    int id=p->model,slot=meshSlot(p);
    auUploadPose(uni("auPerson[0]"),p);
    float span=id>=50?138:id>=30?41:id==27?150:id>=24&&id<30?118:id<4?86:97;
    float high=span*h/w,raise=id>=50?19:id>=30?10:id<4?8:12;
    float a=motion?2.27f+.45f*sinf(.00074f*SDL_GetTicks()):2.27f;
    if(id>=30&&id<43){span=high*.82f;a=1.12f;high=32;raise=10.5f;}
    if(slot>=84){
        // Contain the rotating silhouette at every aspect ratio, including
        // aircraft tails, city towers and the extended construction crane.
        const float *b=bounds[slot];
        float vertical=b[0]+.8660254f*(b[2]-b[1]);
        high=1.06f*fmaxf(vertical,2*b[0]*h/w);
        span=high*w/h;raise=.4330127f*(b[1]+b[2]);
    }
    auPortrait(p,w,h,&span,&high,&raise,&a);
    if(card){
        // The card is a fixed illustration. Keep it separate from the
        // rotating selection preview and independent of camera zoom.
        a=auUsesPose(slot)?1.03f:id>=50?.785398f:.91f;
        if(!auUsesPose(slot)){span*=.90f;high*=.90f;}
    }
    glUniform1f(uni("clockTime"),card||!motion?0.f:frameStamp*.001f);
    glUniform2f(uni("resolution"),rw,rh);glUniform2f(uni("view"),span,high);
    glUniform1f(uni("inspection"),1);glUniform2f(uni("modelKey"),id,slot);
    glUniform2f(uni("detailWeights"),0,1);
    glUniform2f(uni("materialFilter"),1,0);
    glUniform1f(uni("integrity"),p->health);glUniform1f(uni("shadow"),0);
    glUniform4f(uni("origin"),span*.5,high*.5+raise,1,1);
    glUniform2f(uni("aloft"),0,0);
    glUniform4f(uni("pose"),a,a-.13,0,0);
    rgb3(uni("paint"),tint_base(p));rgb3(uni("team"),tint_team(p->color));
    drawRange((ShadowRange){counts[2+2*slot],counts[3+2*slot]});
    if(card){
        // SDL screenshots leave a full-window row length in the client
        // state. A preview is a much smaller RGBA surface. Use its pitch
        // for this read only, and never read from the picking attachment.
        GLint oldRead;
        glGetIntegerv(GL_READ_BUFFER,&oldRead);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
        glPixelStorei(GL_PACK_ALIGNMENT,1);
        glPixelStorei(GL_PACK_ROW_LENGTH,card->pitch/4);
        glPixelStorei(GL_PACK_SKIP_ROWS,0);
        glPixelStorei(GL_PACK_SKIP_PIXELS,0);
        glReadPixels(0,0,card->w,card->h,GL_RGBA,GL_UNSIGNED_BYTE,card->pixels);
        glPopClientAttrib();
        glReadBuffer(oldRead);
        glBindVertexArray(vao);glBindFramebuffer(GL_FRAMEBUFFER,fb);
        glUseProgram(prev);glPopAttrib();
        return;
    }
    glBindVertexArray(vao);glDisable(GL_SCISSOR_TEST);glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glViewport(x,wh-y-h,w,h);glUseProgram(0);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
    glActiveTexture(GL_TEXTURE0);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,meshColor);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glColor4f(1,1,1,1);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float u=(float)rw/targetW,v=(float)rh/targetH;
    shadeCavities(span,high,1,u,v,0,0);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(u,0);glVertex2f(1,-1);
    glTexCoord2f(u,v);glVertex2f(1,1);glTexCoord2f(0,v);glVertex2f(-1,1);
    glEnd();glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glUseProgram(prev);glPopAttrib();
}

static void preview(Actor *p,int x,int y,int w,int h){
    renderPortrait(p,x,y,w,h,NULL);
}
