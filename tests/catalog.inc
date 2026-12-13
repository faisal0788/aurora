// Render every registered mesh through the real inspection pass. Fixture
// actors are private to the QA draw and never inserted into a game array.
void checkLibrary(void){
    static const struct {const char *id;int slot;} art[]={
#define AU_MESH(type,slot,builder) {#type,slot},
#include "studio/catalog.inc"
#undef AU_MESH
    };
    if(!mesh_ready||!flight)exit(10);
    enum { W=384,H=320 };
    static unsigned char frame[H][W][4];
    GLint fb;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&fb);
    int failures=0;
    for(unsigned i=0;i<sizeof art/sizeof *art;i++){
        Actor a={.id=777,.health=1,.build=1,.color=21,.animTime=.1f};
        strcpy(a.name,art[i].id);
        int s=art[i].slot;
        a.role=s>=300?2:s>=200&&s<265?1:0;
        routeActor(&a);
        if(a.mesh!=s||a.model<0||!counts[s*2+3])exit(11);
        preview(&a,0,0,W/2,H/2);
        glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glPixelStorei(GL_PACK_ROW_LENGTH,0);
        glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,frame);
        glBindFramebuffer(GL_FRAMEBUFFER,fb);
        int visible=0,light=0,rim=0;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            unsigned char *p=frame[y][x];
            if(!p[3])continue;
            visible++;light+=p[0]+p[1]+p[2]>64;
            rim+=!x||!y||x==W-1||y==H-1;
        }
        GLenum err=glGetError();
        fprintf(stderr,"[catalog] %d %s %d %d %d %d %d error=%x\n",
            s,a.name,a.model,counts[s*2+3]/3,visible,light,rim,err);
        if(visible<32||light<12||err)failures++;
        char path[512];
        snprintf(path,sizeof path,"%s/%s.rgba",getenv("SNAPS"),a.name);
        FILE *out=fopen(path,"wb");
        if(!out||fwrite(frame,1,sizeof frame,out)!=sizeof frame||fclose(out))exit(12);
    }
    if(failures)exit(13);
}
