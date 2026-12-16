// A premultiplied light and density layer, composited after the solid world.
// Only depth is sampled. Model IDs, pick positions and game data stay intact.
static GLuint skyProgram,skyNoise,skyFbo,skyTexture;
static int skyWidth,skyHeight;
static void initSky(void){
    GLuint v=load_shader(GL_VERTEX_SHADER,
        "#version 120\nvarying vec2 tc;varying vec4 ink;"
        "void main(){tc=gl_MultiTexCoord0.xy;ink=gl_Color;gl_Position=gl_Vertex;}");
    GLuint f=load_shader(GL_FRAGMENT_SHADER,skySource);
    if(!v||!f){
        if(v)glDeleteShader(v);
        if(f)glDeleteShader(f);
        return;
    }
    GLuint p=glCreateProgram();
    glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
    glDeleteShader(v);glDeleteShader(f);
    int ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){
        char error[1024]={0};glGetProgramInfoLog(p,sizeof error,NULL,error);
        fprintf(stderr,"[Aurora] Sky effects unavailable %s\n",error);
        glDeleteProgram(p);return;
    }
    skyProgram=p;
}
static unsigned skyInt(unsigned *s){
    *s=*s*1664525u+1013904223u;
    return *s;
}
static float skyRand(unsigned *s){return (skyInt(s)>>8)/16777216.f;}
static void skySampler(GLint wrap){
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
}
static int skyStorage(int w,int h){
    if(!skyNoise){
        // Pack adjacent Z slices together for a filtered 3D noise lookup.
        unsigned seed=47985;
        uint8_t *tex=malloc(256*256*4);
        if(!tex)return 0;
        for(int i=0;i<65536;i++){
            tex[4*i]=skyInt(&seed)>>24;
            tex[4*i+2]=skyInt(&seed)>>24;tex[4*i+3]=255;
        }
        for(int y=0;y<256;y++)for(int x=0;x<256;x++)
            tex[4*(y*256+x)+1]=tex[4*(((y+37)&255)*256+((x+17)&255))];
        GLint row;glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glGenTextures(1,&skyNoise);glBindTexture(GL_TEXTURE_2D,skyNoise);
        skySampler(GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,tex);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,row);free(tex);
        glGenFramebuffers(1,&skyFbo);glGenTextures(1,&skyTexture);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,skyFbo);
    if(w!=skyWidth||h!=skyHeight){
        glBindTexture(GL_TEXTURE_2D,skyTexture);skySampler(GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,skyTexture,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 0;
        skyWidth=w;skyHeight=h;
    }
    return 1;
}
static void skyQuad(void){
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);
    glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);
    glEnd();
}
static float skyAge(const SuperFx *e){return (frameStamp-e->when)*.001f;}
static float boltPulse(float age){
    float echo=fabsf(age-.168f);
    return limit(.89f*expf(-age*5.9f)+.43f*expf(-echo*19.f),0,1);
}
static WorldPoint skyTop(const SuperFx *e){
    unsigned seed=e->seed;
    WorldPoint p=e->p;
    p.x+=.21f*(stormCenter.x-p.x)+113.f*(skyRand(&seed)-.5f);
    p.y+=.21f*(stormCenter.y-p.y)+113.f*(skyRand(&seed)-.5f);
    p.z=stormCenter.z+221.f;
    return p;
}
typedef struct {float w,h;} SkyView;
static void skyEdge(SkyView v,WorldPoint a,WorldPoint b,float width,float power,int style){
    WorldPoint p=project3(a),q=project3(b);
    float dx=q.x-p.x,dy=q.y-p.y,len=hypotf(dx,dy);
    if(len<.001f||1-invDistance*fmaxf(p.z,q.z)<.08f)return;
    float r=width*mag/fmaxf(.2f,1-invDistance*(p.z+q.z)*.5f);
    float rx=-dy*r/len,ry=dx*r/len;
    // Texture coordinates give distance across the ribbon and camera depth.
    glColor4f(limit(power,0,1),style?1.f:0.f,0.f,1.f);
    for(int j=0;j<4;j++){
        float s=j==0||j==3?-1.f:1.f;
        WorldPoint z=j<2?p:q;
        float cap=(j<2?-1.f:1.f)*fminf(r*.21f,1.f)/len;
        glTexCoord2f(s,z.z);
        glVertex2f(2*(z.x+s*rx+dx*cap)/v.w-1,1-2*(z.y+s*ry+dy*cap)/v.h);
    }
}
static void skyArc(SkyView v,WorldPoint a,WorldPoint b,unsigned *seed,int level,float width,float power){
    if(level==0){skyEdge(v,a,b,width,power,0);return;}
    float scatter=fminf(82.f,.46f*hypotf(hypotf(a.x-b.x,a.y-b.y),a.z-b.z));
    WorldPoint mid={(a.x+b.x)*.5f+scatter*(skyRand(seed)-.5f),
                    (a.y+b.y)*.5f+scatter*(skyRand(seed)-.5f),
                    (a.z+b.z)*.5f+scatter*(skyRand(seed)-.5f)*.39f};
    skyArc(v,a,mid,seed,level-1,width,power);
    skyArc(v,mid,b,seed,level-1,width,power);
    if(level>=3&&level<=5&&skyRand(seed)<.76f){
        float angle=skyRand(seed)*6.2831853f;
        float r=(level+1)*(6.f+skyRand(seed)*11.f);
        WorldPoint twig={mid.x+cosf(angle)*r,mid.y+sinf(angle)*r,
                         fmaxf(mid.z-74.f,mid.z-r*(.41f+.56f*skyRand(seed)))};
        skyArc(v,mid,twig,seed,2,width*.46f,power*.75f);
        if(level>=4){
            WorldPoint split=twig;
            split.x+=r*.61f*cosf(angle+.61f);
            split.y+=r*.61f*sinf(angle+.61f);
            split.z-=r*.27f;
            skyArc(v,twig,split,seed,2,width*.23f,power*.44f);
        }
    }
}
static void skySparks(SkyView v,const SuperFx *e){
    unsigned seed=e->seed;
    int hot=e->kind==SW_NUKE;
    float t=skyAge(e);
    if(hot&&t>4.1f)return;
    for(int j=0;j<(hot?152:23);j++){
        float a=skyRand(&seed)*6.2831853f;
        float r=(hot?190:57)*(.38f+skyRand(&seed)*.85f);
        float life=hot?1.1f+skyRand(&seed)*2.25f:.31f+skyRand(&seed)*.39f;
        float f=(t-skyRand(&seed)*(hot?.69f:.11f))/life;
        float height=(hot?160:36)*(.24f+.76f*skyRand(&seed));
        if(f<=0||f>=1)continue;
        WorldPoint line[2];
        for(int n=0;n<2;n++){
            float u=fmaxf(0,f-(n?.016f:0.f));
            float reach=r*(1-expf(-u*2.25f))+(hot?27.f:1.f);
            line[n]=(WorldPoint){e->p.x+cosf(a)*reach,e->p.y+sinf(a)*reach,
                                 e->p.z+4+4*height*u*(1-u)};
        }
        skyEdge(v,line[0],line[1],hot?2.1f:1.44f,limit(1.36f-1.39f*f,0,1),hot);
    }
}
// Stable cell seeds keep the drifting specks in the same place as the
// camera moves. Their colour and lifetime never outlast the lit cells.
static void falloutMotes(SkyView v){
    float time=frameStamp*.001f;
    for(int i=0;i<SIDE*SIDE;i++){
        int light=visibleLand.radiation[i];
        if(!light||visibleLand.data[i].visibility!=255)continue;
        int u=i%SIDE+visibleLand.x,b=i/SIDE+visibleLand.y;
        unsigned seed=u*7919u+b*90597u;
        float x=(u-b)*30.f,y=(u+b+1)*30.f;
        int count=1+(light>55)+(light>148);
        for(int j=0;j<count;j++){
            float t=time*(.27f+.24f*skyRand(&seed))+skyRand(&seed);
            t-=floorf(t);
            float dx=skyRand(&seed)-.5f,dy=skyRand(&seed)-.5f;
            WorldPoint p=project3((WorldPoint){x+36*dx+6*t+2*sinf(t*6.28f+dy),
                y+36*dy,cellZ(visibleLand.data[i])+2+t*(12+skyRand(&seed)*23)});
            float d=1-p.z*invDistance;
            if(d<.1f||p.x<0||p.x>v.w||p.y<0||p.y>v.h)continue;
            float r=(1.8f+skyRand(&seed)*1.7f)*mag/d;
            float power=.92f*sqrtf(light/255.f)*sinf(t*3.14159f);
            for(int k=0;k<4;k++){
                float a=k==0||k==3?-1.f:1.f,s=k<2?-1.f:1.f;
                glColor4f(power,.5f+.5f*s,1.f,1.f);glTexCoord2f(.5f*a,p.z);
                glVertex2f(2*(p.x+a*r)/v.w-1,1-2*(p.y+s*r*1.23f)/v.h);
            }
        }
    }
}
static void drawSky(SDL_Rect dst,int w,int h,int wh,int fb){
    if(!skyProgram||!meshDepth)return;
    SuperFx *clouds[3]={0},*bolts[6]={0};
    SuperFx *drops[6]={0};
    int nb=0,nc=0,nd=0;
    for(unsigned i=1;i<=48;i++){
        SuperFx *s=supers+((superHead+48-i)%48);
        if(s->kind==SW_DESCENT&&nd<6)drops[nd++]=s;
        if(s->kind==SW_NUKE&&nc<3)clouds[nc++]=s;
        if(s->kind==SW_BOLT&&nb<6)bolts[nb++]=s;
    }
    if(!nc&&!nd&&!stormLive&&!radiating)return;
    int tw=dst.w,th=dst.h;
    int budget=quality?1440:850;
    if(tw>budget){th=(int)((double)th*budget/tw+.5);tw=budget;}
    glActiveTexture(GL_TEXTURE0);
    if(tw<1||th<1||!skyStorage(tw,th)){glBindFramebuffer(GL_FRAMEBUFFER,fb);return;}
    glViewport(0,0,tw,th);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    if(nc||stormLive){glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);}
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(skyProgram);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,meshDepth);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,skyNoise);
    #define SKY(name) glGetUniformLocation(skyProgram,name)
    glUniform1i(SKY("depthField"),1);glUniform1i(SKY("noiseMap"),0);
    glUniform4f(SKY("view"),w,h,centerX,centerY);
    glUniform4f(SKY("basis"),ca,sa,si,co);
    glUniform4f(SKY("lens"),mag,invDistance,quality,0);
    glUniform4f(SKY("window"),dst.x,wh-dst.y-dst.h,dst.w,dst.h);
    float points[6][4]={{0}};
    for(int j=0;j<nb;j++){
        WorldPoint p=bolts[j]->p;
        points[j][0]=p.x-stormCenter.x;
        points[j][1]=p.y-stormCenter.y;
        points[j][2]=p.z-stormCenter.z;
        points[j][3]=boltPulse(skyAge(bolts[j]));
    }
    glUniform4fv(SKY("strikes[0]"),6,points[0]);
    if(stormLive){
        float t=(frameStamp-firstStorm)*.001f;
        float fade=limit((3600.f-(frameStamp-lastStorm))/2000.f,0,1);
        glUniform1i(SKY("mode"),2);
        glUniform4f(SKY("origin"),stormCenter.x-focus.x,stormCenter.y-focus.y,stormCenter.z-focus.z,t);
        glUniform1f(SKY("strength"),fade*limit(t*1.6f+(nb?.61f:0),0,1));
        skyQuad();
    }
    glUniform1i(SKY("mode"),1);
    for(int j=nc-1;j>=0;j--){
        WorldPoint p=clouds[j]->p;
        glUniform4f(SKY("origin"),p.x-focus.x,p.y-focus.y,p.z-focus.z,skyAge(clouds[j]));
        glUniform1f(SKY("strength"),1);
        skyQuad();
    }
    glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glViewport(dst.x,wh-dst.y-dst.h,dst.w,dst.h);
    if(!cinematic){
        glEnable(GL_SCISSOR_TEST);
        int bh=(int)((double)camH*dst.h/h);
        glScissor(dst.x,wh-dst.y-bh,(int)((double)camW*dst.w/w),bh);
    }
    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D,skyTexture);
    glColor4f(1,1,1,1);
    if(nc||stormLive)skyQuad();
    // Thin arcs and sparks are rendered at the full output resolution.
    glUseProgram(skyProgram);
    // Draw the small silhouette at the output resolution, against world depth.
    if(nd){
        glBindTexture(GL_TEXTURE_2D,skyNoise);
        glUniform1i(SKY("mode"),4);
        for(int j=0;j<nd;j++){
            WorldPoint p=drops[j]->p;
            glUniform4f(SKY("origin"),p.x-focus.x,p.y-focus.y,p.z-focus.z,(frameStamp%256000)*.001f);
            skyQuad();
        }
    }
    glUniform1i(SKY("mode"),3);
    glBlendFunc(GL_ONE,GL_ONE);
    glBegin(GL_QUADS);
    SkyView view={(float)w,(float)h};
    if(radiating)falloutMotes(view);
    for(int j=0;j<nb;j++){
        SuperFx *e=bolts[j];
        unsigned seed=e->seed;
        float age=skyAge(e);
        float power=limit(1.85f*points[j][3],0,1)*limit((.69f-age)*5,0,1);
        if(power>.014f)skyArc(view,skyTop(e),e->p,&seed,6,12.65f*sqrtf(power)+.68f,power);
        if(power>.045f){
            WorldPoint a=skyTop(e),b=a;
            b.x+=141.f*(skyRand(&seed)>.5f?1.f:-1.f);
            b.y+=119.f*(skyRand(&seed)-.5f);b.z+=28.f;
            skyArc(view,a,b,&seed,4,4.7f,power*.48f);
        }
        skySparks(view,e);
    }
    for(int j=0;j<nc;j++)skySparks(view,clouds[j]);
    glEnd();
    glColor4f(1,1,1,1);
    glDisable(GL_SCISSOR_TEST);
    skyDrawn=nc||nd||stormLive;
    #undef SKY
}
