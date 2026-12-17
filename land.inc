#define visibleLand (*landSource)
// Shared world coordinates, depth buffer and orthographic camera for the
// cell mesh and all animated objects. Only changing patches are uploaded.
typedef struct {
    float x,y,z,kind;
    float sand,sea,stone,road;
    float seen,axis;
} SoilVertex;
static SoilVertex *soil;
static int vertices,capacity,overflow;
static GLuint landProgram,landVAO,landBuffer;
static unsigned uploaded;

static void triangle(SoilVertex a,SoilVertex b,SoilVertex c){
    if(overflow)return;
    if(vertices+3>capacity){
        int next=capacity?capacity*2:65536;
        SoilVertex *v=realloc(soil,sizeof(*soil)*next);
        if(!v){overflow=1;return;}
        capacity=next;soil=v;
    }
    soil[vertices++]=a;soil[vertices++]=b;soil[vertices++]=c;
}
static void face(SoilVertex a,SoilVertex b,SoilVertex c,SoilVertex d,float type){
    a.kind=b.kind=c.kind=d.kind=type;
    triangle(a,b,c);triangle(a,c,d);
}
static void material(SoilVertex *p,LandCell d,float w){
    // The shroud is applied from the veil texture alone, so the mesh does
    // not change (and is not rebuilt) as cells are revealed.
    p->seen+=w*(d.exists?1.f:0.f);
    p->sand+=w*(d.material==6||d.material==2);
    p->sea+=w*(d.material==2);
    p->stone+=w*(d.material==3?1:d.material==7?.56f:d.material==5?.43f:0);
    p->road+=w*(d.material==1);
}
// Distance from shore in cells. Store the negative value in the ground
// vertex's cliff channel, which is otherwise zero over open water.
static float coast[SIDE*SIDE];
static void surveyCoast(void){
    for(int j=0;j<SIDE*SIDE;j++){
        LandCell d=visibleLand.data[j];
        coast[j]=d.exists&&d.material!=2?0:6.f;
    }
    for(int pass=0;pass<2;pass++){
        int step=pass?-1:1;
        for(int y=1;y<SIDE-1;y++)for(int x=1;x<SIDE-1;x++){
            int q=y*SIDE+x,k=pass?SIDE*SIDE-1-q:q;
            if(!coast[k])continue;
            int row=k-step*SIDE;
            float axis=fminf(coast[k-step],coast[row]);
            float diag=fminf(coast[row-1],coast[row+1]);
            coast[k]=fminf(coast[k],fminf(axis+1.f,diag+1.4142f));
        }
    }
}
static float seaDepth(int x,int y){
    x-=visibleLand.x;y-=visibleLand.y;
    if((unsigned)x>=SIDE||(unsigned)y>=SIDE)return 0;
    return -coast[x+y*SIDE];
}
static SoilVertex corner(int x,int y,LandCell d){
    SoilVertex p={.x=(x-y)*30,.y=(x+y)*30,.z=d.level*RISE};
    for(int j=-1;j<=0;j++)for(int i=-1;i<=0;i++){
        LandCell n=cellAt(x+i,y+j);
        if(!n.exists)continue;
        if(abs(n.level-d.level)>1)n=d;
        if(d.slope&&n.level>d.level)p.z=n.level*RISE;
        material(&p,n,.25f);
        if(n.material==2)p.axis+=.25f*seaDepth(x+i,y+j);
    }
    return p;
}
// Cliffs. Cells beside a height break are rebuilt as a fine grid whose height
// blends between cell centres, so a cliff follows a smooth line through the
// stepped cell outline and its face is a steep slope, not a vertical wall.
enum { FINE=6 };
static unsigned char cliffZone[SIDE*SIDE];
static float zoneAt(int x,int y){
    x-=visibleLand.x;y-=visibleLand.y;
    return (unsigned)x<SIDE&&(unsigned)y<SIDE?cliffZone[y*SIDE+x]:0;
}
static float cellHeight(LandCell d){return d.level+(d.slope?.5f:0);}
static int sharpPair(LandCell a,LandCell b){
    float d=fabsf(cellHeight(a)-cellHeight(b));
    return d>=1.5f||(d>=1&&!a.slope&&!b.slope);
}
static float steep(float f){f=(f-.3f)/.4f;f=f<0?0:f>1?1:f;return f*f*(3-2*f);}
static float band(float f){f=1-fabsf(f-.5f)/.3f;return f<0?0:f>1?1:f;}
static float grain(int x,int y){
    unsigned n=(unsigned)x*374761393u+(unsigned)y*668265263u;
    n=(n^(n>>13))*1274126177u;return ((n^(n>>16))&0xffff)/65535.f;
}
static float valueNoise(float x,float y){
    int i=floorf(x),j=floorf(y);float u=x-i,v=y-j;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    float a=grain(i,j)+(grain(i+1,j)-grain(i,j))*u,b=grain(i,j+1)+(grain(i+1,j+1)-grain(i,j+1))*u;
    return a+(b-a)*v;
}
static void cliffSample(float u,float v,float *z,float *rock,float *weight){
    float a=u-.5f,b=v-.5f;
    int i=floorf(a),j=floorf(b);float fx=a-i,fy=b-j;
    LandCell c[4]={cellAt(i,j),cellAt(i+1,j),cellAt(i,j+1),cellAt(i+1,j+1)};
    int seen=-1;
    for(int k=0;k<4;k++)if(c[k].exists){seen=k;break;}
    if(seen<0){*z=0;*rock=0;*weight=0;return;}
    for(int k=0;k<4;k++)if(!c[k].exists)c[k]=c[seen];
    float h[4];for(int k=0;k<4;k++)h[k]=cellHeight(c[k]);
    float jx=fx+1.3f*(valueNoise(u*2.3f,v*2.3f)-.5f)*fx*(1-fx);
    float jy=fy+1.3f*(valueNoise(u*2.3f+31,v*2.3f+17)-.5f)*fy*(1-fy);
    int sx0=sharpPair(c[0],c[1]),sx1=sharpPair(c[2],c[3]),sy0=sharpPair(c[0],c[2]),sy1=sharpPair(c[1],c[3]);
    float x0=h[0]+(h[1]-h[0])*(sx0?steep(jx):fx),x1=h[2]+(h[3]-h[2])*(sx1?steep(jx):fx);
    float g0=sy0?steep(jy):fy,g1=sy1?steep(jy):fy,g=g0+(g1-g0)*fx;
    *z=(x0+(x1-x0)*g)*RISE;
    // Stagger the exposed beds without moving the top and bottom cells.
    // Centre and edge samples use the same continuous world coordinates.
    if(sx0||sx1||sy0||sy1){
        float cut=valueNoise(3.8f*u+.1f,3.8f*v-9.7f);
        float slope=fmaxf((sx0*(1-fy)+sx1*fy)*band(jx),(sy0*(1-fx)+sy1*fx)*band(jy));
        *z+=slope*(2.9f*(cut-.5f)+1.25f*sinf(*z*.43f+cut*2));
    }
    float rx=sx0*band(jx)*(1-fy)+sx1*band(jx)*fy,ry=sy0*band(jy)*(1-fx)+sy1*band(jy)*fx;
    *rock=rx>ry?rx:ry;
    float w0=zoneAt(i,j)+(zoneAt(i+1,j)-zoneAt(i,j))*fx,w1=zoneAt(i,j+1)+(zoneAt(i+1,j+1)-zoneAt(i,j+1))*fx;
    *weight=w0+(w1-w0)*fy;
}
static SoilVertex blend(SoilVertex a,SoilVertex b,float t){
    float *p=(float*)&a,*q=(float*)&b;
    for(unsigned k=0;k<sizeof a/sizeof(float);k++)p[k]+=(q[k]-p[k])*t;
    return a;
}
// The same four-triangle fan as an ordinary cell, sampled at any point.
static SoilVertex fanSample(const SoilVertex *v,SoilVertex p,float fu,float fv){
    float dx=fu-.5f,dy=fv-.5f,s=2*fmaxf(fabsf(dx),fabsf(dy));
    if(s<1e-5f)return p;
    float ex=.5f+dx/s,ey=.5f+dy/s;
    SoilVertex e=fabsf(dy)>=fabsf(dx)?(dy<0?blend(v[0],v[1],ex):blend(v[3],v[2],ex)):
                 (dx>0?blend(v[1],v[2],ey):blend(v[0],v[3],ey));
    return blend(p,e,s);
}
static void fineCell(int x,int y,const SoilVertex *v,SoilVertex p){
    static SoilVertex grid[(FINE+1)*(FINE+1)];
    for(int j=0;j<=FINE;j++)for(int i=0;i<=FINE;i++){
        float fu=i/(float)FINE,fv=j/(float)FINE,z,rock,w;
        SoilVertex q=fanSample(v,p,fu,fv);
        cliffSample(x+fu,y+fv,&z,&rock,&w);
        q.z+=(z-q.z)*w;q.axis=q.axis*(1-w)+rock*w;q.kind=0;
        grid[j*(FINE+1)+i]=q;
    }
    for(int j=0;j<FINE;j++)for(int i=0;i<FINE;i++){
        SoilVertex *g=grid+j*(FINE+1)+i;
        if((i+j)&1){triangle(g[0],g[1],g[FINE+2]);triangle(g[0],g[FINE+2],g[FINE+1]);}
        else{triangle(g[0],g[1],g[FINE+1]);triangle(g[1],g[FINE+2],g[FINE+1]);}
    }
}
static SoilVertex offsetPoint(SoilVertex a,float x,float y,float z){
    a.x+=x;a.y+=y;a.z+=z;return a;
}
static void pier(SoilVertex a,float w,float low,float high){
    SoilVertex p=offsetPoint(a,-w,0,high),q=offsetPoint(a,0,-w,high);
    for(int j=0;j<4;j++){
        face(p,q,offsetPoint(q,0,0,low-high),offsetPoint(p,0,0,low-high),3);
        p=q;q=offsetPoint(a,a.y-p.y,p.x-a.x,high);
    }
}
// Bridge edge pieces are shared with the next cell along the span.
static void bridgeTile(int x,int y,SoilVertex p,SoilVertex *v){
    SoilVertex deck[4];
    for(int j=0;j<4;j++)deck[j]=offsetPoint(v[j],0,0,4*RISE);
    face(deck[0],deck[1],deck[2],deck[3],2);
    int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(int j=0;j<4;j++){
        LandCell n=cellAt(x+dx[j],y+dy[j]);
        if(n.span||n.level*RISE>=p.z+3*RISE)continue;
        SoilVertex a=deck[j],b=deck[(j+1)&3];
        face(a,b,offsetPoint(b,0,0,-5),offsetPoint(a,0,0,-5),3);
        face(offsetPoint(a,0,0,4),offsetPoint(b,0,0,4),offsetPoint(b,0,0,3),offsetPoint(a,0,0,3),4);
        pier(a,1.7f,-1,4);
        if((x+y)%3==0)pier(offsetPoint(p,0,0,0),10,-1,4*RISE);
    }
}
// A box standing on the cell: half extents in cells along the two cell axes.
static void prism(SoilVertex c,float ox,float oy,float hx,float hy,float z0,float z1,float kind,float trim){
    SoilVertex v[4];
    for(int j=0;j<4;j++){
        float u=ox+((j==1||j==2)?hx:-hx),w=oy+(j>=2?hy:-hy);
        v[j]=offsetPoint(c,(u-w)*30,(u+w)*30,0);
        v[j].axis=0;
    }
    // "road" carries the height above the cell, so a new section can rise.
    for(int j=0;j<4;j++){
        SoilVertex a=v[j],b=v[(j+1)&3];
        SoilVertex a1=offsetPoint(a,0,0,z1),b1=offsetPoint(b,0,0,z1),b0=offsetPoint(b,0,0,z0),a0=offsetPoint(a,0,0,z0);
        a1.road=b1.road=z1;a0.road=b0.road=z0;
        face(a1,b1,b0,a0,kind);
    }
    SoilVertex t[4];
    for(int j=0;j<4;j++){t[j]=offsetPoint(v[j],0,0,z1);t[j].axis=trim;t[j].road=z1;}
    face(t[0],t[1],t[2],t[3],kind);
}
static void barrierCell(SoilVertex p,int x,int y,int type){
    if(type>=6){
        // A supply crate: boarded box with a darker frame and lid battens.
        prism(p,0,0,.26f,.26f,0,13,7,.35f);
        for(int j=0;j<4;j++)prism(p,(j&1?.26f:-.26f),(j&2?.26f:-.26f),.035f,.035f,0,13.6f,12,.2f);
        prism(p,0,0,.29f,.045f,13,14.2f,12,.2f);prism(p,0,0,.045f,.29f,13,14.2f,12,.2f);
        if(type==7)prism(p,0,0,.36f,.36f,-1,2.2f,12,.6f);
        return;
    }
    float kind=type==1?8:type==2?9:type==3?10:type==4?11:12;
    float high=type==4?7.5f:type==5?11:type==3?18:15.5f;
    float half=type==5?.045f:type==4?.2f:.17f;
    int dx[]={1,0,-1,0},dy[]={0,1,0,-1},links=0;
    for(int j=0;j<4;j++){
        int near=cellAt(x+dx[j],y+dy[j]).wall;
        if(!near||near>=6)continue;
        links++;
        prism(p,dx[j]*.27f,dy[j]*.27f,dx[j]?.25f:half,dy[j]?.25f:half,0,high,kind,.55f);
        if(type<4)prism(p,dx[j]*.27f,dy[j]*.27f,dx[j]?.25f:half+.03f,dy[j]?.25f:half+.03f,high,high+1.6f,kind,1);
    }
    // The post where sections meet; a lone section is a short block.
    float post=type==5?.07f:type==4?.24f:.23f;
    prism(p,0,0,links?post:.3f,links?post:.2f,0,high+(type==4?0:3),kind,.55f);
    if(type<4)prism(p,0,0,post+.04f,post+.04f,high+3,high+5,kind,1);
    if(type==5&&links)for(int j=0;j<4;j++){
        int near=cellAt(x+dx[j],y+dy[j]).wall;
        if(near&&near<6)prism(p,dx[j]*.27f,dy[j]*.27f,dx[j]?.25f:.07f,dy[j]?.25f:.07f,high-1.5f,high,12,1);
    }
}
static float sampleSeed(unsigned *s){
    *s=*s*1664525u+1013904223u;return (*s>>8)/16777216.f;
}
// One stone built from rings of points around a centre: flat-shaded facets.
static SoilVertex ringPoint(SoilVertex q,float angle,float turn,float r,float stretch,float z,float lx,float ly){
    float u=cosf(angle)*r*stretch,v=sinf(angle)*r;
    float c=cosf(turn),s=sinf(turn);
    return offsetPoint(q,c*u-s*v+lx*z,s*u+c*v+ly*z,z);
}
static void stone(SoilVertex q,int sides,const float *radius,const float *height,int rings,
                  float turn,float stretch,float lx,float ly,float jitter,unsigned *seed){
    SoilVertex ring[2][8];
    float step=6.2831853f/sides;
    for(int r=0;r<rings;r++){
        for(int j=0;j<sides;j++){
            float wobble=1+jitter*(sampleSeed(seed)-.5f);
            ring[r&1][j]=ringPoint(q,j*step+r*step*.5f,turn,radius[r]*wobble,stretch,height[r],lx,ly);
        }
        if(r)for(int j=0;j<sides;j++){
            SoilVertex *lo=ring[(r-1)&1],*hi=ring[r&1];
            triangle(lo[j],lo[(j+1)%sides],hi[j]);
            triangle(lo[(j+1)%sides],hi[(j+1)%sides],hi[j]);
        }
    }
    // Close the top: a flat table when the last ring is wide, else a point.
    SoilVertex *last=ring[(rings-1)&1];
    for(int j=1;j<sides-1;j++)triangle(last[0],last[j],last[j+1]);
}
static void seam(SoilVertex p,int x,int y,int tint,int fill){
    unsigned seed=(unsigned)x*675223u+(unsigned)y*14713u;
    int gem=tint==2,count=gem?4+fill:6+fill*2;
    for(int i=0;i<count;i++){
        float a=6.2831853f*sampleSeed(&seed),r=22*sqrtf(sampleSeed(&seed));
        SoilVertex q=offsetPoint(p,cosf(a)*r,sinf(a)*r,-.25f);
        q.kind=gem?6:5;q.axis=sampleSeed(&seed);
        float turn=6.2831853f*sampleSeed(&seed),size=sampleSeed(&seed);
        float lx=(sampleSeed(&seed)-.5f)*.5f,ly=(sampleSeed(&seed)-.5f)*.5f;
        if(gem){
            float w=1.9f+2.9f*size*size;
            if(sampleSeed(&seed)<.3f){
                // A crystal column with a pointed tip, leaning a little.
                float tall=w*(1.8f+1.4f*sampleSeed(&seed));
                float rad[]={w*.55f,w*.6f,w*.5f,w*.04f},high[]={0,tall*.12f,tall*.78f,tall};
                stone(q,6,rad,high,4,turn,1,lx,ly,0,&seed);
            }else{
                // A cut stone: pavilion, girdle, crown and a flat table.
                float rad[]={w*.45f,w,w*.58f},high[]={0,w*.42f,w*.78f};
                stone(q,8,rad,high,3,turn,1+.5f*sampleSeed(&seed),lx*.3f,ly*.3f,0,&seed);
            }
        }else{
            // A nugget: a low, uneven lump.
            float w=1.7f+3.0f*size*size;
            float rad[]={w,w*.86f,w*.42f},high[]={0,w*.36f,w*.66f};
            stone(q,6,rad,high,3,turn,1+.6f*sampleSeed(&seed),lx*.2f,ly*.2f,.42f,&seed);
        }
    }
}
// Interpolate a visibility mask in map space. Only the geometry of cells
// already supplied by the game is drawn. Disappearing cells never fade out.
static GLuint veil;
// Two low-frequency terms in map space. Red stores ground elevation,
// green stores the highest sunward obstruction projected onto this cell,
// blue stores sky occlusion from nearby banks. No hidden terrain samples.
static void updateRelief(void){
    static unsigned char rgb[SIDE*SIDE][4];
    for(int j=0;j<SIDE;j++)for(int i=0;i<SIDE;i++){
        int k=j*SIDE+i;
        LandCell d=visibleLand.data[k];
        float h=(d.exists&&d.visibility==255)?cellHeight(d):0,horizon=h,sky=0;
        if(d.exists&&d.visibility==255){
            for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
                if(!(x||y)||(unsigned)(i+x)>=SIDE||(unsigned)(j+y)>=SIDE)continue;
                LandCell b=visibleLand.data[k+y*SIDE+x];
                if(b.exists&&b.visibility==255)
                    sky+=limit((cellHeight(b)-h)*.32f,0,1)*(x&&y?.077f:.127f);
            }
            // The sun vector (1.30,-1.652,1) projects almost along -v.
            for(int t=1;t<=6&&t<=j;t++){
                int x=i-(t>=5);
                if(x<0)break;
                LandCell b=visibleLand.data[(j-t)*SIDE+x];
                if(!b.exists||b.visibility!=255)break;
                horizon=fmaxf(horizon,cellHeight(b)-t*1.17f);
            }
        }
        rgb[k][0]=(unsigned char)limit(h*6,0,255);
        rgb[k][1]=(unsigned char)limit((horizon-h)*24,0,255);
        rgb[k][2]=(unsigned char)limit(sky*255,0,255);
        rgb[k][3]=d.visibility;
    }
    int allocate=!reliefTexture;
    glActiveTexture(GL_TEXTURE0+7);
    if(allocate)glGenTextures(1,&reliefTexture);
    glBindTexture(GL_TEXTURE_2D,reliefTexture);
    if(allocate){
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SIDE,SIDE,0,GL_RGBA,GL_UNSIGNED_BYTE,rgb);
    }else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,rgb);
}
static unsigned lastReveal;
static void updateVeil(void){
    static float pixels[SIDE*SIDE][4];
    // The presenter may redraw several times between two cell snapshots.
    // Easing runs in the shader. The texture only holds change times.
    static unsigned lastRevision,lastScene;
    static int lastMotion;
    int reset=lastScene!=sceneEpoch;
    lastScene=sceneEpoch;
    if(reset){lastRevision=lastReveal=0;}
    if(veil && received && received==lastRevision && motion==lastMotion)return;
    // Many revisions only move actors. Reuse absolute reveal timestamps
    // and GPU textures while visibility, radiation and heights are unchanged.
    // Compare complete keys, including the map origin when the camera scrolls.
    static unsigned cached[SIDE*SIDE];
    static int lastX,lastY;
    int dirty=!veil||!reliefTexture||!lastRevision||motion!=lastMotion||
              visibleLand.x!=lastX||visibleLand.y!=lastY;
    for(int j=0;j<SIDE*SIDE;j++){
        LandCell d=visibleLand.data[j];
        unsigned key=d.visibility;
        if(d.visibility==255){
            key|=(unsigned)visibleLand.radiation[j]<<8;
            if(d.exists)key|=(1u<<25)|((unsigned)d.level<<17)|((unsigned)!!d.slope<<16);
        }
        if(cached[j]!=key){cached[j]=key;dirty=1;}
    }
    lastX=visibleLand.x;lastY=visibleLand.y;
    lastRevision=received;lastMotion=motion;
    if(!dirty)return;
    static unsigned stamp[SIDE*SIDE];
    static int oldX,oldY;
    static unsigned char known[SIDE*SIDE];
    static unsigned next[SIDE*SIDE];
    // One cell of support retains the native scallops on diagonal edges.
    // A second ring rounds off the bays and expands narrow peninsulas.
    static const int weights[]={1,6,1};
    radiating=0;
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        int i=x+y*SIDE,u=x+visibleLand.x,v=y+visibleLand.y;
        int a=u-oldX,b=v-oldY;
        int inside=(unsigned)a<SIDE&&(unsigned)b<SIDE;
        int open=visibleLand.data[i].visibility==255;
        float sum=0;
        for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
            int visible=cellAt(u+k,v+j).visibility;
            // Boundary sprites cover only a fraction of a cell. Giving them
            // full weight pushes the lightable surface out by a tile.
            sum+=weights[k+1]*weights[j+1]*(visible==255?1.f:visible?.63f:0.f);
        }
        pixels[i][0]=sum/64.f;
        int glow=open?visibleLand.radiation[i]:0;
        pixels[i][2]=glow/255.f;
        pixels[i][3]=glow>0;
        if(glow)radiating++;
        unsigned from=0;
        if(open&&inside&&uploaded&&motion&&!reset){
            if(known[a+b*SIDE])from=stamp[a+b*SIDE];
            else lastReveal=from=frameStamp;
        }
        next[i]=from;
        pixels[i][1]=from?from*.001f:-1.f;
    }
    memcpy(stamp,next,sizeof stamp);
    oldX=visibleLand.x;oldY=visibleLand.y;
    for(int j=0;j<SIDE*SIDE;j++)known[j]=visibleLand.data[j].visibility==255;
    glActiveTexture(GL_TEXTURE4);
    int allocate=!veil;
    if(allocate)glGenTextures(1,&veil);
    glBindTexture(GL_TEXTURE_2D,veil);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    GLint previous;
    glGetIntegerv(GL_UNPACK_ROW_LENGTH,&previous);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    if(allocate)glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,SIDE,SIDE,0,GL_RGBA,GL_FLOAT,pixels);
    else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,SIDE,SIDE,GL_RGBA,GL_FLOAT,pixels);
    updateRelief();
    glPixelStorei(GL_UNPACK_ROW_LENGTH,previous);
#ifdef AU_TEST
    fprintf(stderr,"[veil] map %d,%d center %.3f stride %d\n",oldX,oldY,pixels[(SIDE+1)*(SIDE/2)][0],previous);
#endif
    glActiveTexture(GL_TEXTURE0);
}
// Small, non-interactive ground cover. Positions and density depend only on
// the absolute map cell. Never use the game RNG, the camera or shroud state.
static int coverStart,coverDrawStart;
static void groundCover(int x,int y,LandCell d){
    if(!d.exists||d.slope||d.ore||d.wall||d.span||(d.material!=0&&d.material!=6))return;
    unsigned seed=(unsigned)x*0x89d9e673u^(unsigned)y*0xa3d14679u;
    float scatter=grain(x,y),patch=valueNoise(x*.39f,y*.39f);
    int beach=d.material==6;
    // Dune grass grows in lee pockets. Leave an unbroken tideline.
    int dune=beach&&patch>.46f&&scatter>.36f;
    if(dune)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
        if(cellAt(x+i,y+j).material==2)dune=0;
    if(scatter>(beach?(dune?.96f:.54f):.26f+patch*patch*1.23f))return;
    float u=(sampleSeed(&seed)-.5f)*.68f,v=(sampleSeed(&seed)-.5f)*.68f;
    SoilVertex q={.x=(x-y+u-v)*30,.y=(x+y+1+u+v)*30,.z=d.level*RISE,
                  .seen=1,.axis=sampleSeed(&seed)};
    if(beach&&!dune){
        q.kind=16;
        for(int i=0;i<2;i++){
            float size=(1.22f+sampleSeed(&seed)*2.1f)*(i?.53f:1.f);
            float radius[]={size,.7f*size,.26f*size};
            float height[]={-.23f,size*.42f,size*.71f};
            float turn=6.28f*sampleSeed(&seed);
            stone(q,5,radius,height,3,turn,1.29f,.21f,.04f,.4f,&seed);
            q=offsetPoint(q,size*1.56f,-size*.68f,0);
        }
        return;
    }
    // Blade vertices carry the root and bend weight in unused material slots.
    q.kind=14;q.sand=q.x;q.sea=q.y;q.stone=sampleSeed(&seed)*6.28f;
    float size=dune?2.17f+patch*3.31f:1.72f+patch*3.17f,start=6.28f*sampleSeed(&seed);
    if(dune)q.axis=1.12f;
    // Spread clusters of folded leaves into gaps between the original
    // tufts. They are colour-pass only, just like the smaller blades.
    if(!beach&&patch>.45f&&scatter<.53f){
        SoilVertex root=offsetPoint(q,-u*43.f,-v*43.f,-.06f);
        root.sand=root.x;root.sea=root.y;root.axis=-.08f-.91f*sampleSeed(&seed);
        for(int j=0;j<9;j++){
            float angle=start+2.4f*j,c=cosf(angle),s=sinf(angle);
            float reach=size*(.71f+1.28f*sampleSeed(&seed));
            float lift=size*(.49f+1.18f*sampleSeed(&seed));
            float width=.75f+.61f*sampleSeed(&seed);
            SoilVertex mid=offsetPoint(root,c*reach*.57f,s*reach*.57f,lift);
            SoilVertex tip=offsetPoint(root,c*reach,s*reach,lift*.72f);
            mid.road=.53f;tip.road=1;
            for(int side=-1;side<=1;side+=2){
                SoilVertex lip=offsetPoint(mid,s*width*side,-c*width*side,-.63f);
                triangle(root,mid,lip);triangle(lip,mid,tip);
            }
        }
    }
    // Thin secondary tufts fill in the open ground between landmark
    // bushes. They use the same per-root wind and tread displacement.
    if(!beach&&patch>.37f&&scatter<.64f){
        SoilVertex root=offsetPoint(q,(.5f-u)*13.f,(v-.5f)*12.f,-.04f);
        root.sand=root.x;root.sea=root.y;
        for(int j=0;j<6;j++){
            float a=start+j*2.4f,c=cosf(a),s=sinf(a);
            float reach=size*(.61f+sampleSeed(&seed));
            SoilVertex tip=offsetPoint(root,c*reach,s*reach,size*(.54f+sampleSeed(&seed)));
            tip.road=.76f;
            triangle(offsetPoint(root,c*2+s*.69f,s*2-c*.69f,0),
                     offsetPoint(root,c*2-s*.69f,s*2+c*.69f,0),tip);
        }
    }
    for(int i=0;i<(dune?15:9);i++){
        float angle=start+2.4f*i,c=cosf(angle),s=sinf(angle);
        float reach=size*(.36f+sampleSeed(&seed)*.78f);
        float height=size*(1.41f+sampleSeed(&seed)*.88f)-reach*.87f;
        float w=.37f+sampleSeed(&seed)*.5f;
        SoilVertex base=offsetPoint(q,c*reach*.59f,s*reach*.59f,-.13f);
        SoilVertex tip=offsetPoint(base,c*reach,s*reach,height);
        tip.road=1;
        triangle(offsetPoint(base,s*w,-c*w,0),offsetPoint(base,-s*w,c*w,0),tip);
        if(!dune&&i<3&&q.axis>.78f){
            tip.kind=15;
            face(offsetPoint(tip,-.93f,0,-.41f),offsetPoint(tip,0,-.94f,.26f),
                 offsetPoint(tip,.93f,0,.4f),offsetPoint(tip,0,.91f,.22f),15);
        }
    }
}
static void buildMesh(void){
    vertices=overflow=0;
    surveyCoast();
    int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    static unsigned char walled[SIDE*SIDE];
    memset(walled,0,sizeof walled);
    for(int y=visibleLand.y+1;y<visibleLand.y+SIDE-1;y++)
    for(int x=visibleLand.x+1;x<visibleLand.x+SIDE-1;x++){
        LandCell d=cellAt(x,y);
        if(!d.exists)continue;
        SoilVertex v[4]={corner(x,y,d),corner(x+1,y,d),corner(x+1,y+1,d),corner(x,y+1,d)};
        for(int j=0;j<4;j++){
            LandCell n=cellAt(x+dx[j],y+dy[j]);
            if(!n.exists)continue;
            SoilVertex a=v[j],b=v[(j+1)&3];
            SoilVertex c=corner(x+(j==0||j==1),y+(j==1||j==2),n);
            SoilVertex e=corner(x+(j==1||j==2),y+(j==2||j==3),n);
            if(a.z!=e.z||b.z!=c.z){
                walled[(y-visibleLand.y)*SIDE+x-visibleLand.x]=1;
                walled[(y+dy[j]-visibleLand.y)*SIDE+x+dx[j]-visibleLand.x]=1;
            }
        }
    }
    static unsigned char fine[SIDE*SIDE];
    for(int pass=0;pass<2;pass++){
        const unsigned char *from=pass?cliffZone:walled;
        unsigned char *to=pass?fine:cliffZone;
        memset(to,0,SIDE*SIDE);
        for(int y=1;y<SIDE-1;y++)for(int x=1;x<SIDE-1;x++)
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
                if(from[(y+j)*SIDE+x+i])to[y*SIDE+x]=1;
    }
    for(int y=visibleLand.y+1;y<visibleLand.y+SIDE-1;y++)
    for(int x=visibleLand.x+1;x<visibleLand.x+SIDE-1;x++){
        LandCell d=cellAt(x,y);
        if(!d.exists)continue;
        SoilVertex v[4]={corner(x,y,d),corner(x+1,y,d),corner(x+1,y+1,d),corner(x,y+1,d)};
        SoilVertex p={.x=(x-y)*30,.y=(x+y+1)*30,.z=(v[0].z+v[1].z+v[2].z+v[3].z)*.25f};
        material(&p,d,1);
        if(d.material==2)p.axis=seaDepth(x,y);
        if(fine[(y-visibleLand.y)*SIDE+x-visibleLand.x])fineCell(x,y,v,p);
        else for(int j=0;j<4;j++){
            SoilVertex a=v[j],b=v[(j+1)&3];
            triangle(p,a,b);
            LandCell n=cellAt(x+dx[j],y+dy[j]);
            if(!n.exists||d.level<=n.level)continue;
            SoilVertex c=corner(x+(j==0||j==1),y+(j==1||j==2),n);
            SoilVertex e=corner(x+(j==1||j==2),y+(j==2||j==3),n);
            if(a.z!=e.z||b.z!=c.z)face(a,b,c,e,1);
        }
        if(d.span)bridgeTile(x,y,p,v);
        if(d.wall)barrierCell(p,x,y,d.wall);
        // Partially exposed cells also have ore in the native view.
        // Apply the same world-space visibility to the deposit and soil.
        // Fully hidden cells were skipped before any geometry was built.
        if(d.ore){
            seam(p,x,y,d.ore,d.fill);
#ifdef AU_TEST
            fprintf(stderr,"[deposit] %d %d class %d fill %d coverage %d screen %d %d\n",
                x,y,d.ore,d.fill,d.visibility,(int)lroundf(p.x+camW*.5f-sceneX),
                (int)lroundf(.5f*p.y-.8660254f*p.z+camH*.5f-sceneY));
#endif
        }
    }
    coverStart=vertices;
    for(int j=1;j<SIDE-1;j++)for(int i=1;i<SIDE-1;i++){
        int k=j*SIDE+i;
        if(!fine[k])groundCover(i+visibleLand.x,j+visibleLand.y,visibleLand.data[k]);
    }
#ifdef AU_TEST
    {int n=0;for(int j=0;j<SIDE*SIDE;j++)n+=walled[j];
    fprintf(stderr,"[land] triangles %d cliff cells %d\n",vertices/3,n);}
#endif
}
static LandPatch meshInput;
static SDL_atomic_t meshState; // 0 idle, 1 building, 2 finished
static uint64_t meshBuilding,meshShape;
static int meshShaped,drawCount;
static int meshWorker(void *unused){
    (void)unused;
    landSource=&meshInput;
    buildMesh();
    SDL_AtomicSet(&meshState,2);
    return 0;
}
// Wall sections and crates that appeared since the last survey rise into place.
typedef struct {float x,y;unsigned start,noted;int armed;} Rising;
static unsigned meshBegan;
static Rising rising[8];
static unsigned risingHead;
static void noteNewWalls(void){
    static unsigned char before[SIDE*SIDE];
    static int oldX,oldY,primed;
    static unsigned char now[SIDE*SIDE];
    int changed=0;
    for(int i=0;i<SIDE*SIDE;i++){now[i]=visibleLand.data[i].wall;}
    if(primed&&oldX==visibleLand.x&&oldY==visibleLand.y&&!memcmp(now,before,sizeof now))return;
    if(primed)for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        if(!now[x+y*SIDE])continue;
        int a=x+visibleLand.x-oldX,b=y+visibleLand.y-oldY;
        if((unsigned)a>=SIDE||(unsigned)b>=SIDE||before[a+b*SIDE])continue;
        if(changed++>=8)break;
        int u=x+visibleLand.x,v=y+visibleLand.y;
        rising[risingHead++%8]=(Rising){(u-v)*30,(u+v+1)*30,0,SDL_GetTicks(),0};
#ifdef AU_TEST
        fprintf(stderr,"[rising] cell %d %d\n",u,v);
#endif
    }
    memcpy(before,now,sizeof now);oldX=visibleLand.x;oldY=visibleLand.y;primed=1;
}
static void rebuildPatch(void){
    updateVeil();
    noteNewWalls();
    uint64_t h=1469598103934665603ull^(uint32_t)visibleLand.x;
    h=h*1099511628211ull^(uint32_t)visibleLand.y;
    for(int i=0;i<SIDE*SIDE;i++){
        const LandCell *d=visibleLand.data+i;
        uint64_t v=d->level|(d->slope<<8)|(d->material<<16)|((uint64_t)d->span<<24)|((uint64_t)d->ore<<32)|
            ((uint64_t)d->fill<<40)|((uint64_t)d->exists<<48)|((uint64_t)d->wall<<52);
        h=(h^v)*1099511628211ull;
    }
    int state=SDL_AtomicGet(&meshState);
    if(state==1)return;
    if(state==2){
        // A finished build is shown even if the land moved on meanwhile:
        // world coordinates keep it valid, and the next build follows.
        static GLuint landSpare;static long sent=-1;
        long bytes=(long)vertices*sizeof(*soil);
        if(!meshShaped||overflow){
            if(!overflow){
                glBufferData(GL_ARRAY_BUFFER,bytes,soil,GL_DYNAMIC_DRAW);
                GLint got=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&got);
                if(got!=(GLint)bytes)overflow=1;
            }
        }else{
            // Later meshes go to a spare buffer a slice per frame, then the
            // two buffers trade places, so no frame waits on a large upload.
            if(!landSpare)glGenBuffers(1,&landSpare);
            glBindBuffer(GL_ARRAY_BUFFER,landSpare);
            static long room[2];static int which;
            if(sent<0){
                // Allocate with headroom once; reallocating 20 MB costs a frame.
                if(room[which]<bytes){room[which]=bytes+bytes/4;glBufferData(GL_ARRAY_BUFFER,room[which],NULL,GL_DYNAMIC_DRAW);}
                sent=0;
            }
            long slice=bytes-sent<2500000?bytes-sent:2500000;
            if(slice>0)glBufferSubData(GL_ARRAY_BUFFER,sent,slice,(const char*)soil+sent);
            sent+=slice;
            if(sent<bytes){glBindBuffer(GL_ARRAY_BUFFER,landBuffer);return;}
            sent=-1;
            GLuint t=landBuffer;landBuffer=landSpare;landSpare=t;which^=1;
            for(int i=0;i<3;i++)
                glVertexAttribPointer(i,i==2?2:4,GL_FLOAT,0,sizeof(SoilVertex),(void*)(uintptr_t)(16*i));
        }
        drawCount=vertices;coverDrawStart=coverStart;meshShape=meshBuilding;meshShaped=1;
        // The mesh holding a new section is on screen from now: let it rise.
        for(int i=0;i<8;i++)if(rising[i].noted&&!rising[i].armed&&rising[i].noted<=meshBegan){
            rising[i].armed=1;rising[i].start=SDL_GetTicks();
        }
        SDL_AtomicSet(&meshState,0);
    }
    if(meshShaped&&h==meshShape){uploaded=received;return;}
    meshInput=visibleLand;meshBuilding=h;meshBegan=SDL_GetTicks();
    if(!meshShaped){
        // The first mesh of a match is built at once so the ground is never absent.
        landSource=&meshInput;buildMesh();landSource=landLive;
        SDL_AtomicSet(&meshState,2);rebuildPatch();return;
    }
    SDL_AtomicSet(&meshState,1);
    SDL_Thread *t=SDL_CreateThread(meshWorker,"land",NULL);
    if(t)SDL_DetachThread(t);
    else{landSource=&meshInput;buildMesh();landSource=landLive;SDL_AtomicSet(&meshState,2);}
}
static int initLand(void){
    GLuint v=load_shader(GL_VERTEX_SHADER,land_vert),f=load_shader(GL_FRAGMENT_SHADER,land_frag);
    if(!v||!f)return 0;
    landProgram=glCreateProgram();
    glAttachShader(landProgram,v);glAttachShader(landProgram,f);
    glBindAttribLocation(landProgram,0,"point");glBindAttribLocation(landProgram,1,"mixes");glBindAttribLocation(landProgram,2,"detail");
    glLinkProgram(landProgram);glDeleteShader(v);glDeleteShader(f);
    GLint linked;glGetProgramiv(landProgram,GL_LINK_STATUS,&linked);
    if(!linked){
        char msg[1024]={0};glGetProgramInfoLog(landProgram,sizeof msg,NULL,msg);
        fprintf(stderr,"[Aurora] ground link failed %s\n",msg);
        glDeleteProgram(landProgram);landProgram=0;return 0;
    }
    glGenVertexArrays(1,&landVAO);glGenBuffers(1,&landBuffer);
    glBindVertexArray(landVAO);glBindBuffer(GL_ARRAY_BUFFER,landBuffer);
    for(int i=0;i<3;i++){
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,i==2?2:4,GL_FLOAT,0,sizeof(SoilVertex),(void*)(uintptr_t)(16*i));
    }
    return 1;
}
static void projection(GLuint prog){
    airProjection(prog);
    glUniform4fv(glGetUniformLocation(prog,"sunWindow"),1,sunWindow);
    glUniform1f(glGetUniformLocation(prog,"invDistance"),invDistance);
    glUniform4f(glGetUniformLocation(prog,"basis"),ca,sa,si,co);
    glUniform4f(glGetUniformLocation(prog,"pivot3"),focus.x,focus.y,focus.z,flight?mag:0);
    glUniform2f(glGetUniformLocation(prog,"window3"),centerX,centerY);
}
// No simulation RNG or per-frame uploads for terrain grain. This lattice
// serves the procedural rock, grass, water and reveal effects.
static void bindGrain(void){
    static GLuint grain;
    glActiveTexture(GL_TEXTURE0+8);
    if(!grain){
        static unsigned char texels[1024*1024];
        unsigned seed=0x67e9d17bu;
        for(unsigned i=0;i<sizeof texels;i++){
            seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
            texels[i]=seed>>24;
        }
        glGenTextures(1,&grain);glBindTexture(GL_TEXTURE_2D,grain);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D,0,GL_LUMINANCE8,1024,1024,0,GL_LUMINANCE,GL_UNSIGNED_BYTE,texels);
    }else glBindTexture(GL_TEXTURE_2D,grain);
}
static void drawLand(int w,int h){
    GLint old;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&old);
    if(!landProgram&&!initLand()){setFlight(0);centerCamera();return;}
    glBindVertexArray(landVAO);glBindBuffer(GL_ARRAY_BUFFER,landBuffer);
{
#ifdef AU_TEST
Uint64 t0=SDL_GetPerformanceCounter();
#endif
    if(received!=uploaded)rebuildPatch();
#ifdef AU_TEST
double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();if(ms>2.)fprintf(stderr,"[slow] rebuild %.1f ms\n",ms);
#endif
}
    glBindBuffer(GL_ARRAY_BUFFER,old);
    if(overflow){setFlight(0);centerCamera();return;}
    int reflected=drawMirror(w,h);
    if(reflected)glBindVertexArray(landVAO);
    glEnable(GL_SCISSOR_TEST);
    int width=cinematic?targetW:targetW*camW/w,height=cinematic?targetH:targetH*camH/h;
    glScissor(0,targetH-height,width,height);
    glClearColor(.008f,.014f,.019f,1);glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(landProgram);projection(landProgram);
    bindFieldLighting(landProgram);
    #define LU(s) glGetUniformLocation(landProgram,s)
    glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,veil);glUniform1i(LU("veil"),4);
    glUniform3f(LU("veilRect"),visibleLand.x,visibleLand.y,1.f/SIDE);
    glUniform2f(LU("view"),w,h);glUniform2f(LU("scroll"),sceneX,sceneY);
    {
        float grow[32];unsigned t=SDL_GetTicks();
        for(int i=0;i<8;i++){
            // Until its mesh arrives a noted section stays in the ground.
            float u=rising[i].armed?(int)(t-rising[i].start)/520.f:rising[i].noted&&t-rising[i].noted<4000?0:2;
            // Rise with a small overshoot, then settle.
            float g=u<=0?0:u>=1?1:1-powf(1-u,3)*(1-1.6f*u);
            grow[4*i]=rising[i].x;grow[4*i+1]=rising[i].y;grow[4*i+2]=motion?g:1;grow[4*i+3]=u<1.4f;
            if(u>=1.4f)rising[i].noted=0;
        }
        glUniform4fv(LU("rising[0]"),8,grow);
    }
    glUniform4f(LU("climate"),night,wetness,weather==2,quality&&sunReady);
    glUniform1i(LU("surfaceFrame"),0);
    glActiveTexture(GL_TEXTURE0+9);glBindTexture(GL_TEXTURE_2D,reflected?mirrorRGB:0);
    glUniform1i(LU("mirror"),9);
    glUniform2f(LU("mirrorScale"),reflected?1.f/targetW:0.f,reflected?1.f/targetH:0.f);
    glActiveTexture(GL_TEXTURE0);
{
#ifdef AU_TEST
Uint64 t0=SDL_GetPerformanceCounter();
#endif
    bindGroundColors();
#ifdef AU_TEST
double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();if(ms>2.)fprintf(stderr,"[slow] ground %.1f ms\n",ms);
#endif
}glUniform1i(LU("groundColor"),5);
    glUniform1i(LU("groundPlan"),6);
    bindGrain();glUniform1i(LU("grain"),8);
    glUniform1f(LU("clockTime"),motion?frameStamp*.001f:0);
    glUniform1f(LU("revealUntil"),motion&&lastReveal&&frameStamp-lastReveal<680?lastReveal*.001f+.68f:0);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,surfaceTex);glUniform1i(LU("earth"),1);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,factoryTex);glUniform1i(LU("concrete"),2);
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,sunColor);glUniform1i(LU("sun"),3);
    glActiveTexture(GL_TEXTURE0);
    glDrawArrays(GL_TRIANGLES,0,coverDrawStart);
    if(quality&&drawCount>coverDrawStart){
        // Only the terrain underneath can be picked or block a placement.
        const GLenum targets[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES,coverDrawStart,drawCount-coverDrawStart);
        glDepthMask(GL_TRUE);
        glDrawBuffers(2,targets);
    }
    #undef LU
}

#undef visibleLand
