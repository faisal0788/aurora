// Terminal test in the offscreen QA build. Use the current skirmish map
// and replace only the renderer's snapshot, leaving all host objects alone.
// At 1.7x and 90 degrees the canopy passes the old 150px half-width.
// Measure its entire footprint and fail explicitly on clipped samples.
enum { AIR_SAMPLE=432 };
typedef unsigned char AirFrame[AIR_SAMPLE][AIR_SAMPLE][4];
static void airFrame(AirFrame frame){
    int w=camW+168,h=camH+32;
    castLight(w,h,h);
    glBindFramebuffer(GL_FRAMEBUFFER,meshFbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glViewport(0,0,w,h);
    glClear(GL_DEPTH_BUFFER_BIT);
    drawLand(w,h);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glReadPixels((camW-AIR_SAMPLE)/2,h-(camH+AIR_SAMPLE)/2,AIR_SAMPLE,AIR_SAMPLE,
                 GL_RGBA,GL_UNSIGNED_BYTE,frame);
    if(glGetError()!=GL_NO_ERROR)exit(23);
}
void checkAirShadows(void){
    static const struct {const char *name;int role;} models[]={
        {"JUMPJET",1},{"LUNR",1},{"E1",1},{"CIVP",0},{"SHAD",0},{"HIND",0},
        {"SCHD",0},{"SCHP",0},{"ZEP",0},{"DISK",0},{"APACHE",3},{"ASW",3},
        {"BEAG",3},{"BPLN",3},{"HORNET",3},{"ORCA",3},{"SPYP",3},{"CARGOPLANE",3},{"PDPLANE",3}
    };
    static const float views[][4]={{0,30,1,0},{-90,30,1.7f,0},{135,57,1.35f,0},{42,46,1.55f,1}};
    enum {COUNT=sizeof models/sizeof *models};
    float firstX[COUNT],firstY[COUNT];
    static AirFrame before,after;
    if(!flight||!sunReady||!quality||camW<AIR_SAMPLE||camH<AIR_SAMPLE)exit(24);
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);glClearDepth(1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,0);
    centerX=camW*.5f;centerY=camH*.5f;
    int errors=0;
    const float heights[]={83.28f,36.0f,172.0f};
    for(unsigned v=0;v<sizeof views/sizeof *views;v++){
        float turn=views[v][0]*.01745329252f,pitch=views[v][1]*.01745329252f;
        ca=cosf(turn);sa=sinf(turn);si=sinf(pitch);co=cosf(pitch);mag=views[v][2];
        invDistance=views[v][3]/fmaxf(camW*1.34f,camH*2.3f);
        live_count=0;
        airFrame(before);
        for(unsigned h=0;h<sizeof heights/sizeof *heights;h++)for(int j=0;j<COUNT;j++){
            live_count=1;
            Actor *a=live;
            *a=(Actor){.role=models[j].role,.id=777,.health=1,.build=1,.color=21,
                       .animTime=.1f,.air=heights[h],.a=.7f,.b=.7f};
            strcpy(a->name,models[j].name);
            routeActor(a);
            if(a->mesh<0||a->model<0||!counts[2*a->mesh+3])exit(25);
            if(a->role==1){
                a->scale=.932f*1.3f;a->vertical=1.044f*1.3f;
                a->chute=!strcmp(a->name,"E1");
            }else fitVehicle(a);
            // Keep the shadow on the flat, revealed spawn pad. Do not
            // center it exactly or a stationary screen-space blot could pass.
            a->elevation=focus.z+a->air;
            // Translate along the light ray at three altitudes. All
            // three silhouettes must strike the very same patch of ground.
            a->sx=focus.x+21.54f+.702f*a->air+camW*.5f-sceneX;
            a->sy=(focus.y+9.29f-.89208f*a->air)*.5f-.8660254f*a->elevation+camH*.5f-sceneY;
            airFrame(after);
            double weight=0,x=0,y=0,outer=0;int clipped=0;
            // Compare actual terrain pixels without the model obscuring them.
            for(int row=0;row<AIR_SAMPLE;row++)for(int col=0;col<AIR_SAMPLE;col++){
                int diff=before[row][col][1]-after[row][col][1];
                if(diff<4)continue;
                if(!row||!col||row==AIR_SAMPLE-1||col==AIR_SAMPLE-1)clipped=1;
                if(abs(row-AIR_SAMPLE/2)>=150||abs(col-AIR_SAMPLE/2)>=150)outer+=diff;
                float r=(col+.5f-AIR_SAMPLE*.5f)/mag,t=(AIR_SAMPLE*.5f-row-.5f)/mag;
                float along=t/(si+t*co*invDistance);
                r*=1-along*co*invDistance;
                x+=diff*(ca*r+sa*along);y+=diff*(ca*along-sa*r);weight+=diff;
            }
            x/=fmax(1,weight);y/=fmax(1,weight);
            if(!v&&!h){firstX[j]=x;firstY[j]=y;}
            double drift=hypot(x-firstX[j],y-firstY[j]);
            fprintf(stderr,"[sun-test] %s view %u height %.1f weight %.0f center %.2f %.2f drift %.2f\n",a->name,v,a->air,weight,x,y,drift);
            // Ignore small centroid changes from perspective and subpixel edges.
            double offset=hypot(x-21.54,y-9.29);
            if(outer>0)fprintf(stderr,"[sun-edge] %s view %u weight %.0f beyond 150px\n",a->name,v,outer);
            if(clipped||weight<120||drift>3.5||(a->chute?offset<52||offset>108:offset>48))errors++;
        }
    }
    if(errors){fprintf(stderr,"[sun-test] %d failed\n",errors);exit(26);}
}
