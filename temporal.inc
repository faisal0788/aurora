// Colour/depth history belongs to the field. Never swap or filter meshPick.
// Alternate the two raw targets instead of copying two 4K textures per frame.
// A portrait may borrow the lower left corner after presentation. Exclude it.
typedef struct {
    GLuint color,depth;
    int w,h,valid,ready,phase,skipW,skipH;
    unsigned stamp,epoch;
    float camera[12],exclude[2];
} FieldHistory;
static FieldHistory past;
static void resetHistory(void){
    if(past.color)glDeleteTextures(1,&past.color);
    if(past.depth)glDeleteTextures(1,&past.depth);
    past=(FieldHistory){0};
}
static void fieldTargets(GLuint color,GLuint depth){
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
}
static void advanceHistory(void){
    if(!flight||!quality||!motion||!cavityProgram||getenv("AURORA_NO_HISTORY")){
        // Reclaim the spare pair in reduced-motion and economy mode.
        // Only the current pair is attached to the framebuffer.
        if(past.color)resetHistory();
        past.ready=past.valid=0;return;
    }
    if(!past.color){
        if(past.w<0)return;
        GLint old;
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);
        past.w=targetW;past.h=targetH;
        for(int d=0;d<2;d++){
            GLuint *texture=d?&past.depth:&past.color;
            glGenTextures(1,texture);glBindTexture(GL_TEXTURE_2D,*texture);
            glTexImage2D(GL_TEXTURE_2D,0,d?GL_DEPTH_COMPONENT24:GL_RGBA8,past.w,past.h,0,
                         d?GL_DEPTH_COMPONENT:GL_RGBA,d?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,NULL);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,d?GL_NEAREST:GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,d?GL_NEAREST:GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
        glBindTexture(GL_TEXTURE_2D,old);
        fieldTargets(past.color,past.depth);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            fieldTargets(meshColor,meshDepth);
            resetHistory();past.w=-1;return;
        }
    }
    GLuint color=meshColor,depth=meshDepth;
    meshColor=past.color;meshDepth=past.depth;
    past.color=color;past.depth=depth;
    fieldTargets(meshColor,meshDepth);
    float camera[]={focus.x,focus.y,focus.z,ca,sa,si,co,mag,invDistance,centerX,centerY,weather};
    past.valid=past.ready&&past.epoch==sceneEpoch&&frameStamp-past.stamp<110&&
               !memcmp(camera,past.camera,sizeof camera);
    memcpy(past.camera,camera,sizeof camera);
    past.exclude[0]=(past.skipW+2.f)/targetW;past.exclude[1]=(past.skipH+2.f)/targetH;
    past.skipW=past.skipH=0;past.ready=1;past.phase^=1;
    past.stamp=frameStamp;past.epoch=sceneEpoch;
#ifdef AU_TEST
    if(getenv("AURORA_HISTORY_TRACE"))
        fprintf(stderr,"[history] %d %d %d %d\n",targetW,targetH,past.valid,past.phase);
#endif
}
static void fieldOptics(float w,float h,int field){
    #define LOC(s) glGetUniformLocation(cavityProgram,s)
    int use=field&&past.valid;
    glUniform4f(LOC("temporal"),use,past.phase,past.exclude[0],past.exclude[1]);
    glUniform1i(LOC("lastColor"),2);glUniform1i(LOC("lastDepth"),3);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,use?past.color:meshColor);
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,use?past.depth:meshDepth);
    glActiveTexture(GL_TEXTURE0);
    glUniform1f(LOC("snowAmount"),weather==2);
    glUniform4f(LOC("weather"),field,night,wetness,motion?(frameStamp%60000)*.001f:0);
    glUniform2f(LOC("towardSun"),(.54f*ca+.69f*sa)/w,(co*.49f-si*(.54f*sa-.69f*ca))/h);
    float jet[4][4];int n=0;
    if(field&&motion)for(int i=0;i<live_count&&n<4;i++){
        const Actor *a=live+i;
        if(!a->submitted||a->mesh<170||a->mesh>173||a->air<1)continue;
        WorldPoint p=actorPos(a);
        if(atXY(p.x,p.y).visibility!=255)continue;
        float yaw=a->a-.78539816f;
        p.x-=cosf(yaw)*26*a->scale;p.y-=sinf(yaw)*26*a->scale;p.z+=8*a->vertical;
        WorldPoint q=project3(p);
        float z=fmaxf(.1f,1-q.z*invDistance);
        jet[n][0]=q.x/w;jet[n][1]=1-q.y/h;
        jet[n][2]=mag*a->scale*13/z;jet[n][3]=.5f-q.z/(8192*z);
        n++;
    }
    glUniform2f(LOC("fieldSize"),w,h);
    glUniform1i(LOC("jets"),n);
    if(n)glUniform4fv(LOC("exhaust[0]"),n,jet[0]);
    // Visible smoke is a short column of overlapping density volumes.
    // No host objects or locations hidden by the shroud are sampled here.
    float plumes[3][4];int columns=0;
    if(field&&motion)for(int i=0;i<live_count&&columns<3;i++){
        const Actor *a=live+i;
        if(!a->submitted||a->role!=2||a->health>.52f||a->build<1)continue;
        WorldPoint p=actorPos(a);
        if(atXY(p.x,p.y).visibility!=255)continue;
        float size=limit((.6f-a->health)*2.1f,.22f,1.f)*a->scale;
        p.x-=9*size;p.y+=4*size;
        p.z+=.57f*bounds[meshSlot(a)][2]*a->vertical+18*size;
        if(atXY(p.x,p.y).visibility!=255)continue;
        WorldPoint q=project3(p);
        float z=fmaxf(.1f,1-q.z*invDistance);
        plumes[columns][0]=q.x/w;plumes[columns][1]=1-q.y/h;
        plumes[columns][2]=mag*size*17/z;plumes[columns][3]=q.z/z;
        columns++;
    }
    glUniform1i(LOC("columns"),columns);
    if(columns)glUniform4fv(LOC("plumes[0]"),columns,plumes[0]);
    glUniform2f(LOC("plumeDrift"),-.91f*ca-.42f*sa,co*1.8f-si*(-.91f*sa+.42f*ca));
    #undef LOC
}
