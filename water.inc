// A reduced-resolution planar reflection of visible shoreline geometry.
// The mirror has its own depth buffer and never touches the pick attachments.
static GLuint mirrorFB,mirrorRGB,mirrorDepth;
static int mirrorWidth,mirrorHeight;
static float waterLevel[DRAW_LIST];
static void drawEntities(int pass,int *stats);
static void projection(GLuint prog);

static int reflectedActors(void){
    int count=0;
    for(int i=0;i<live_count;i++){
        const Actor *a=live+i;
        waterLevel[i]=-1;
        if(a->air>0||a->role==1||a->role==3)continue;
        int slot=meshSlot(a);
        if((unsigned)slot>=AU_SLOT_COUNT||outsideCamera(a,slot))continue;
        WorldPoint p=actorPos(a);
        int u=(int)floorf((p.y+p.x)/60.f),v=(int)floorf((p.y-p.x)/60.f);
        if(cellAt(u,v).visibility!=255)continue;
        int r=a->role==2?4:a->role==4?2:1;
        int best=2*r*r+1;
        for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
            if(x*x+y*y>=best)continue;
            LandCell c=cellAt(u+x,v+y);
            if(!c.exists||c.material!=2||c.visibility!=255||c.span)continue;
            float level=cellZ(c);
            if(level>p.z+5.f||level<p.z-2*RISE)continue;
            best=x*x+y*y;
            waterLevel[i]=level;
        }
        if(waterLevel[i]>=0)count++;
    }
    return count;
}

static int drawMirror(int w,int h){
    if(!flight||!quality||!landSource->ready)return 0;
#if defined(AU_TEST) || defined(AU_WATER_TEST)
    if(getenv("AURORA_NO_MIRROR"))return 0;
#endif
    int count=reflectedActors();
    if(!count)return 0;
    int width=(targetW+2)/3,height=(targetH+2)/3;
    if(!mirrorFB){
        glGenFramebuffers(1,&mirrorFB);
        glGenTextures(1,&mirrorRGB);
        glGenRenderbuffers(1,&mirrorDepth);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,mirrorFB);
    if(width!=mirrorWidth||height!=mirrorHeight){
        GLint old;
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&old);
        glBindRenderbuffer(GL_RENDERBUFFER,mirrorDepth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,mirrorDepth);
        glBindRenderbuffer(GL_RENDERBUFFER,old);
        glActiveTexture(GL_TEXTURE0+9);
        glBindTexture(GL_TEXTURE_2D,mirrorRGB);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,mirrorRGB,0);
        glActiveTexture(GL_TEXTURE0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            mirrorWidth=mirrorHeight=0;
            glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
            return 0;
        }
        mirrorWidth=width;mirrorHeight=height;
    }
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glViewport(0,0,width,height);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(worldProgram);projection(worldProgram);
    glBindVertexArray(meshVAO);
    glUniform2f(uni("resolution"),width,height);
    glUniform2f(uni("view"),w,h);
    glUniform1f(uni("inspection"),0);glUniform1i(uni("field"),0);setMaterials();
    glUniform1f(uni("clockTime"),motion?frameStamp*.001f:0);
    glUniform4f(uni("climate"),night,wetness,weather==2,0);
    glUniform1f(uni("shadowed"),0);
    drawEntities(3,NULL);
    glUniform1f(uni("shadow"),0);
    glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
    glViewport(0,0,targetW,targetH);
#if defined(AU_TEST) || defined(AU_WATER_TEST)
    static int reported;
    if(!reported++){fprintf(stderr,"[water] %d casters at %dx%d\n",count,width,height);}
#endif
    return 1;
}
