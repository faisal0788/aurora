// Within each compatible canopy type the two transforms, pick ID, and
// variation fit in three registers. Burning or changing trees take the
// ordinary path. Never combine visibility, bounds or selection tests.
#define GROVE_SIZE 8
typedef struct {int count,reduced;ShadowRange range;GLfloat data[GROVE_SIZE][12];} Grove;
typedef void (APIENTRY *AuInstanceDraw)(GLenum,GLsizei,GLenum,const void *,GLsizei);
static AuInstanceDraw instanceDraw;
static GLint groveSwitch,groveData;
static void setupGrove(void){
    groveSwitch=uni("treeBatch");groveData=uni("canopy[0]");
    if(groveSwitch<0||groveData<0||getenv("AURORA_NO_INSTANCING"))return;
    instanceDraw=(AuInstanceDraw)SDL_GL_GetProcAddress("glDrawElementsInstanced");
    if(!instanceDraw)instanceDraw=(AuInstanceDraw)SDL_GL_GetProcAddress("glDrawElementsInstancedARB");
}
static void drawGrove(Grove *g,int slot){
    if(!g->count)return;
    glUniform1i(groveSwitch,1);
    glUniform4fv(groveData,3*g->count,g->data[0]);
    glUniform2f(uni("modelKey"),slot,slot);
    glUniform4f(uni("pose"),0,0,0,0);
    glUniform4f(uni("drive"),0,0,0,1);
    glUniform3f(uni("action"),0,0,0);glUniform2f(uni("aloft"),0,0);
    glUniform1f(uni("integrity"),1);glUniform1f(uni("flash"),0);
    rgb3(uni("paint"),0x98a2a5);
    ShadowRange stream={counts[2+2*slot],counts[3+2*slot]};
    if(g->reduced&&g->range.amount)stream=g->range;
    const PackedRun *range=findRun(stream.first);
    unsigned first=range?range->offset:stream.first;
    instanceDraw(GL_TRIANGLES,stream.amount,GL_UNSIGNED_INT,
                 (void*)(uintptr_t)(4*first),g->count);
    glUniform1i(groveSwitch,0);g->count=0;
}
static void addTree(Grove *g,Actor *a,int slot,int j,int pass){
    WorldPoint p=actorPos(a);
    if(g->count==0){g->reduced=1;g->range=pass?shadowRange[slot]:distantRange[slot];}
    if(!pass&&bounds[slot][2]*a->vertical*mag*fieldDensity/fmaxf(.1f,1-project3(p).z*invDistance)>=28.f)
        g->reduced=0;
    float record[]={a->sx,a->sy,a->scale,a->vertical,p.x,p.y,p.z,
        .78539816f+((unsigned)a->id%37)*.169816f,((j+1)&255)/255.f,((j+1)>>8)/255.f,
        ((a->id>>4)&31)*.032258f,0};
    memcpy(g->data[g->count++],record,sizeof record);
    if(g->count==GROVE_SIZE)drawGrove(g,slot);
}
