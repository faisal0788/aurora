// Count the pixels owned by each draw in the actual depth-tested pass.
// A black silhouette on known ground must fail even if the click succeeded.
void checkPicks(const char *name){
    if(!flight||!pickReady||!mesh_ready)exit(7);
    for(int i=0;i<mouseUI.members;i++)
        fprintf(stderr,"[selected] %s %x\n",name,mouseUI.group[i]);
    GLint fb,oldRead;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&fb);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,meshFbo);
    glGetIntegerv(GL_READ_BUFFER,&oldRead);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    unsigned count[DRAW_LIST]={0},lit[DRAW_LIST]={0},masked[DRAW_LIST]={0};
    int width=targetW*camW/(camW+168),height=targetH*camH/(camH+32);
    uint8_t *data=malloc((size_t)width*128*8);
    if(!data)exit(7);
    for(int y=targetH-height;y<targetH;y+=128){
        int rows=targetH-y<128?targetH-y:128;
        uint8_t *rgb=data+width*rows*4;
        glReadBuffer(GL_COLOR_ATTACHMENT1);
        glReadPixels(0,y,width,rows,GL_RGBA,GL_UNSIGNED_BYTE,data);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glReadPixels(0,y,width,rows,GL_RGBA,GL_UNSIGNED_BYTE,rgb);
        for(int i=0;i<width*rows*4;i+=4){
            if(data[i+3]!=64)continue;
            int j=data[i]+256*data[i+1]-1;
            if((unsigned)j>=(unsigned)live_count)exit(7);
            count[j]++;
            lit[j]+=rgb[i]>35||rgb[i+1]>35||rgb[i+2]>35;
            masked[j]+=data[i+2]<20;
        }
    }
    free(data);glPopClientAttrib();
    glReadBuffer(oldRead);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role>1||count[j]<100)continue;
        WorldPoint p=actorPos(a);
        int open=atXY(p.x,p.y).visibility;
        fprintf(stderr,"[pixels] %s %x role %d open %d lit %u total %u masked %u\n",
          name,a->id,a->role,open,lit[j],count[j],masked[j]);
    }
}

// Exit-only GL fixture. Use a private presentation snapshot after all game
// captures. Never change the live game map, issue an order, or resume play.
static void sampleGround(const char *name,WorldPoint p){
    WorldPoint q=project3(p);
    Hit hit=readPick(q.x,q.y);
    float x=p.x+camW*.5f-sceneX,y=p.y*.5f-.8660254f*p.z+camH*.5f-sceneY;
    fprintf(stderr,"[fixture] %s %.2f %.2f -> %d %d expected %.2f %.2f\n",name,q.x,q.y,hit.x,hit.y,x,y);
    if(hit.kind!=GROUND_HIT||fabsf(x-hit.x)>1.5f||fabsf(y-hit.y)>1.5f)exit(7);
}
void pickGeometry(void){
    int vehicle=-1;
    for(int j=0;j<live_count;j++)if(live[j].role==0&&live[j].model<4){vehicle=j;break;}
    if(vehicle<0||!flight||!mesh_ready||!landProgram)exit(7);
    Actor unit=live[vehicle];
    int w=camW+168,h=camH+32;
    sceneX=0;sceneY=1455;focus=(WorldPoint){0,2910,0};
    shiftX=shiftY=0;mag=1.82f;
    ca=.8660254f;sa=.5f;si=.5f;co=.8660254f;
    cinematic=0;motion=0;quality=0;mouseUI.n=0;
    memset(&visibleLand,0,sizeof visibleLand);
    visibleLand.ready=1;
    for(int y=29;y<67;y++)for(int x=29;x<67;x++)
        visibleLand.data[y*SIDE+x]=(LandCell){.exists=1,.visibility=255};
    visibleLand.data[48*SIDE+46].slope=1;
    visibleLand.data[48*SIDE+47].level=1;
    visibleLand.data[48*SIDE+50].span=1;
    received=uploaded+1;
    glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
    glViewport(0,0,targetW,targetH);
    glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);glClearDepth(1);
    const GLenum targets[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2,targets);
    // A replacement terrain patch uploads asynchronously. Do not sample
    // the last live camera's depth buffer as if it were the test slope.
    unsigned until=SDL_GetTicks()+4000;
    while(uploaded!=received){
        glBindVertexArray(landVAO);glBindBuffer(GL_ARRAY_BUFFER,landBuffer);
        rebuildPatch();
        if(SDL_TICKS_PASSED(SDL_GetTicks(),until))exit(7);
        if(uploaded!=received)SDL_Delay(1);
    }
    for(int lens=0;lens<=1;lens++){
        invDistance=lens/1540.f;
        glDisable(GL_SCISSOR_TEST);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        drawLand(w,h);
        pickSerial++;pickReady=1;
        sampleGround("slope",(WorldPoint){-60,2850,.5f*RISE});
        sampleGround("deck",(WorldPoint){60,2970,4*RISE});
        sampleGround("water-level",(WorldPoint){120,2910,0});
        // Put a second draw exactly along the sightline of the first.
        // Check the depth winner in both submission orders, including
        // indices above 255 via the actual encoding and readback.
        glUseProgram(worldProgram);glBindVertexArray(meshVAO);projection(worldProgram);
        glUniform1f(uni("inspection"),0);glUniform2f(uni("view"),w,h);
        glUniform2f(uni("resolution"),targetW,targetH);
        glUniform1i(uni("veil"),4);
        glUniform3f(uni("veilRect"),0,0,1.f/SIDE);
        glUniform1f(uni("shadowed"),0);setMaterials();
        Actor far=unit,near=unit;
        far.id=1001;near.id=1002;
        far.sx=camW*.5f;far.sy=camH*.5f;far.elevation=0;
        near.sx=far.sx+sa*120;near.sy=far.sy+ca*60-60;near.elevation=4*RISE;
        for(int order=0;order<3;order++){
            glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
            live_count=order?257:1;
            live[0]=order==1?near:far;
            for(int i=1;i<256;i++)live[i]=(Actor){.role=4,.sx=-5000,.sy=-5000};
            live[256]=order==1?far:near;
            int stats[5]={0};
            drawEntities(0,stats);
            pickSerial++;
            Hit hit=readPick(centerX,centerY-5*mag);
            int id=hit.kind==MODEL_HIT?live[hit.index].id:-1;
            fprintf(stderr,"[fixture] overlap lens %d order %d winner %d\n",lens,order,id);
            if(id!=(order?1002:1001))exit(7);
        }
    }
    if(glGetError()!=GL_NO_ERROR)exit(7);
}

void checkReference(const char *name){
    SDL_AtomicLock(&inputLock);
    Interaction ref=inputs;
    SDL_AtomicUnlock(&inputLock);
    for(int i=0;i<ref.members;i++)fprintf(stderr,"[selected] %s %x\n",name,ref.group[i]);
}
