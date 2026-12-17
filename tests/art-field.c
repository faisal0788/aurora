// Deterministic art-review scene. Uses the playable meshes, transforms, lighting
// and renderer. No recorded game pixels or simulation objects are involved.
#include "battle.c"
#include "model-fit.h"
#include "roster.inc"
Actor live[DRAW_LIST];
int live_count, enabled=1, motion=1;
SDL_Renderer *renderer;

static Actor *place(const char *name,int role,int color,float x,float y,float yaw){
    int id=live_count++;
    Actor *a=&live[id];
    *a=(Actor){.id=8300+17*id,.role=role,.color=color,.scale=1,.vertical=1,
        .health=1,.build=1,.sx=x+556,.sy=y+344,.x=x+556,.y=y+344,.a=yaw,.b=yaw,
        .poseIndex=id+1,.historySlot=id+1,.workRate=role==2?.93f:0};
    SDL_strlcpy(a->name,name,sizeof a->name);
    routeActor(a);
    if(role==0)fitVehicle(a);
    if(role==1)fitPerson(a);
    if(role==2){
        Footprint p=footprintFor(a->mesh);
        float u=72+(x+2*y)/60.f,v=72+(2*y-x)/60.f;
        a->anchorU=lroundf((u-.5f*(p.width-1))*256);
        a->anchorV=lroundf((v-.5f*(p.depth-1))*256);
        if(!fitBuilding(a,1280,720,0,2160))exit(8);
        a->sx=a->x;a->sy=a->y;a->ownStructure=1;
    }
    if(role==4)a->scale=a->vertical=.73f+.051f*(id%7);
    return a;
}

static void field(void){
    sceneX=0;sceneY=2160;visibleLand.ready=1;received=1;
    for(int i=0;i<SIDE*SIDE;i++){
        int u=i%SIDE-72,v=i/SIDE-72;
        int coast=v+13+(u>1?1:0)-(u< -4?2:0);
        int street=u+v>=2&&u+v<=5;
        int court=u+v>=-10&&u+v<=1&&abs(u-v)<19;
        int mat=coast<0?2:coast<2?6:street?1:court?3:0;
        visibleLand.data[i]=(LandCell){.visibility=255,.exists=1,.material=mat};
        if(court&&mat==3)for(int r=0;r<4;r++)for(int k=0;k<4;k++)
            groundColor[(i/SIDE*4+r)*GROUND_SIDE+(i%SIDE*4+k)]=0xff8ca5b9;
    }
    const char *names[][6]={{"GACNST","GAPOWR","MTNK","FV","E1","GGI"},
        {"NACNST","NAPOWR","APOC","HTNK","E2","SHK"},
        {"YACNST","YAPOWR","LTNK","MIND","INIT","BRUTE"}};
    int palette[]={21,11,7};
    for(int s=0;s<3;s++){
        int c=palette[s];float x=(s-1)*330.f;
        const char **b=names[s];
        place(b[0],2,c,x-42,-39,.785398f);
        place(b[1],2,c,x+92,-4,.785398f);
        place(b[2],0,c,x-77,65,2.92);
        place(b[3],0,c,x+21,57,2.92);
        for(int j=0;j<5;j++)
            place(b[4+(j==4)],1,c,x-43+26*j,117+j%2*17,2.43+.17f*(j%3));
        for(int j=0;j<8;j++)
            place("TREE01",4,0,x-156+39*j+12*sin(j*4.6),-162-11*((j*j+2*s)%6),.71*j);
        place("TREE01",4,0,x+149,121,.47f);
        for(int j=0;j<5;j++)
            place("TREE01",4,0,x-169+61*j,216+16*((j*7+s)%4),1.04*j);
    }
}

// Fixed mixed formations for paired renderer measurements. No simulation,
// screenshot readbacks or swaps in a timed frame. Keep the movement identical.
static void crowdField(void){
    const char *vehicles[]={"MTNK","HTNK","APOC","LTNK","FV","BFRT","SREF","HTK","YTNK","HARV"};
    const char *people[]={"E1","E2","INIT","SHK","GGI","ENGINEER","SNIPE","BORIS","YURI","DOG"};
    const int team[]={21,11,7};
    live_count=0;
    int n=atoi(getenv("AURORA_CROWD"));
    if(n<2)n=240;
    if(n>DRAW_LIST){fprintf(stderr,"Crowd exceeds draw capacity\n");exit(9);}
    int cols=n<=240?20:n<=500?25:40,rows=(n+cols-1)/cols;
    for(int i=0;i<n;i++){
        int x=i%cols,y=i/cols;
        int role=(x+2*y)%3!=0,k=(x+7*y)%10;
        place(role?people[k]:vehicles[k],role,team[x*3/cols],(x-.5f*(cols-1))*(1000.f/cols),
              (y-.5f*(rows-1))*(n<=240?21.f:432.f/rows),(x<cols/2?.18f:3.32f)+.02f*(i%7));
    }
}
// Validate the actual GPU index ranges, including a change in logical
// resolution. Exercise vehicles, rigged infantry and architecture.
static void checkDetail(void){
    unsigned full=0,mid=0,farCount=0,slots=0;
    for(int slot=0;slot<AU_SLOT_COUNT;slot++){
        unsigned n=counts[3+2*slot];
        if(!fieldMesh(slot)||!n)continue;
        ModelDetail a=fieldDetail(slot,.75f,1),b=fieldDetail(slot,1.f,1),c=fieldDetail(slot,3.f,1);
        if(a.distant!=1||b.distant>=.5f||b.close!=0||c.close!=1||
           !a.stream.amount||a.stream.amount>n||!b.stream.amount||b.stream.amount>n||
           a.stream.amount%3||b.stream.amount%3||c.stream.amount!=n||c.stream.first!=counts[2+2*slot]||
           a.stream.first!=fieldDetail(slot,.75f,1.5f).stream.first){
            fprintf(stderr,"Invalid model detail at slot %d\n",slot);exit(9);
        }
        if((slot==artSlot("MTNK")||slot==artSlot("E1")||slot==artSlot("GACNST"))&&
           !(a.stream.amount<b.stream.amount&&b.stream.amount<n)){
            fprintf(stderr,"Missing detail tiers at slot %d\n",slot);exit(9);
        }
        full+=n;mid+=b.stream.amount;farCount+=a.stream.amount;slots++;
    }
    if(!slots||!(farCount<mid&&mid<full))exit(9);
    fprintf(stderr,"[lod] %u models, %u/%u/%u triangles at distant/normal/close\n",
            slots,farCount/3,mid/3,full/3);
}

static int frameOrder(const void *a,const void *b){
    Uint64 x=*(const Uint64*)a,y=*(const Uint64*)b;
    return (x>y)-(x<y);
}
int main(int argc,char **argv){
    if(argc!=6&&argc!=7)return 1; // output width, zoom, target X, target Y, pitch
    int w=atoi(argv[1]),h=w*9/16;
    int frames=argc>6?atoi(argv[6]):1;
    if((w!=1280&&w!=1920&&w!=2560&&w!=3840)||frames<1||frames>720)return 1;
    if(SDL_Init(SDL_INIT_VIDEO))return 2;
    SDL_Window *win=SDL_CreateWindow("Art check",0,0,w,h,SDL_WINDOW_OPENGL);
    renderer=win?SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED):NULL;
    if(!renderer)return 3;
    SDL_Texture *tx=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,1280,720);
    SDL_Surface *base=SDL_CreateRGBSurfaceWithFormat(0,1280,720,32,SDL_PIXELFORMAT_ARGB8888);
    SDL_FillRect(base,NULL,0xff655549);
    SDL_UpdateTexture(tx,NULL,base->pixels,base->pitch);SDL_FreeSurface(base);
    camW=1112;camH=688;centerX=640;centerY=360;
    prepare_world(w,h);
    flight=cinematic=1;
    field();
    int crowd=getenv("AURORA_CROWD")!=NULL;
    int panTest=getenv("AURORA_TEST_PAN")!=NULL;
    int fieldW=1280,fieldH=720;
    if(panTest){
        checkDetail();
        // Place the same field in a 1080p logical viewport. Keep its map
        // coordinates fixed as the viewport centre moves.
        fieldW=1920;fieldH=1080;
        camW=fieldW-168;camH=fieldH-32;centerX=fieldW/2;centerY=fieldH/2;
        for(int j=0;j<live_count;j++){
            live[j].sx+=320;live[j].x+=320;
            live[j].sy+=180;live[j].y+=180;
        }
    }
    Uint64 start=0,previous=0,dt[720];
    if(crowd){
        crowdField();
        if(getenv("AURORA_COUNTS")){
            unsigned sum[4]={0};
            for(int j=0;j<live_count;j++){
                unsigned slot=meshSlot(live+j);
                sum[0]+=counts[3+slot*2];sum[1]+=normalRange[slot].amount;
                sum[2]+=distantRange[slot].amount;sum[3]+=shadowRange[slot].amount;
            }
            fprintf(stderr,"[triangles] source %u mid %u far %u sun %u\n",sum[0]/3,sum[1]/3,sum[2]/3,sum[3]/3);
        }
    }
    if(!mesh_ready||!worldProgram||!cavityProgram)return 4;
    float startX=atof(argv[3]);
    mag=atof(argv[2]);focus=(WorldPoint){startX,4320+2*atof(argv[4]),0};
    ca=1;sa=0;si=sinf(atof(argv[5])*M_PI/180.);co=cosf(atof(argv[5])*M_PI/180.);
    static AURide ride[DRAW_LIST];
    static Actor bind[DRAW_LIST];
    memcpy(bind,live,sizeof live);
    SDL_Surface *out=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
    if(!out)return 5;
    for(int i=-7;i<frames;i++){
        if(crowd&&i==0){glFinish();previous=start=SDL_GetPerformanceCounter();}
        float t=(i+7)/30.f,span=fmaxf(0,i)/(float)SDL_max(1,frames-1);
        frameStamp=5700+lroundf(1000*t);poseFrame++;orbitDt=1.f/30.f;
        float angle=frames==1?0:.24f*(span*span*(3-2*span)-.5f);
        if(panTest){
            // Only the camera moves, by a quarter of a display pixel.
            focus.x=startX+fmaxf(0,i)*.25f*fieldW/(w*mag);
            angle=0;t=7.f/30;frameStamp=5933;
        }
        ca=cosf(angle);sa=sinf(angle);
        for(int j=0;j<live_count;j++){
            Actor *a=live+j;
            a->sample=100+i;a->animTime=.73f+.047f*j+t;
            a->rotorPhase=2.95f*a->animTime;
            if(!panTest&&frames>1&&(a->role==0||a->role==1)){
                float begin=.6f+.085f*(j%5),end=3.15f+.062f*(j%3);
                float step=auSmooth((t-begin)*2.f)*auSmooth((end-t)*1.9f);
                a->velocity=step*.74f;
                a->travel+=(a->role?21.f:33.f)*step*orbitDt;
                float dir=a->a-.78539816f;
                a->sx=bind[j].sx+cosf(dir)*a->travel;
                a->sy=bind[j].sy+.5f*sinf(dir)*a->travel;
                a->anim=a->role==1&&step>.02f?3:0;
                if(!a->role){
                    auRide(ride+j,a->model,orbitDt,a->velocity,0,0,0,a->travel,t,j);
                    a->pitch=ride[j].pitch;a->bank=ride[j].bank;a->bounce=ride[j].spring;
                }
            }
        }
        SDL_RenderClear(renderer);SDL_RenderCopy(renderer,tx,NULL,NULL);SDL_RenderFlush(renderer);
        castLight(fieldW,fieldH,h);
        render_world(fieldW,fieldH,1,w,h,(SDL_Rect){0,0,w,h},tx);
        if(!flight||!landProgram||drawCount<=0){
            fprintf(stderr,"Missing 3D terrain at frame %d\n",i);
            return 12;
        }
        if(i<0)continue;
        if(crowd){
            glFinish();
            Uint64 now=SDL_GetPerformanceCounter();
            dt[i]=now-previous; previous=now;
            int visible=0;
            for(int j=0;j<live_count;j++)visible+=live[j].submitted!=0;
            if(visible!=live_count){
                fprintf(stderr,"Incomplete crowd at frame %d (%d/%d)\n",i,visible,live_count);
                return 7;
            }
            if(i<frames-1)continue;
            qsort(dt,frames,sizeof dt[0],frameOrder);
            double freq=(double)SDL_GetPerformanceFrequency();
            fprintf(stderr,"[pacing] p50 %.2f p99 %.2f max %.2f ms\n",
                1000*dt[(frames-1)/2]/freq,1000*dt[(99*frames-1)/100]/freq,1000*dt[frames-1]/freq);
            fprintf(stderr,"[crowd] %dx%d %d/%d submitted, %d frames, %.2f FPS, p95 %.2f ms\n",
                w,h,visible,live_count,frames,frames*freq/(now-start),1000*dt[(95*frames-1)/100]/freq);
        }
        if(SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_ARGB8888,out->pixels,out->pitch)
            ||glGetError()!=GL_NO_ERROR)return 5;
        if(fwrite(out->pixels,out->pitch,h,stdout)!=(size_t)h)return 6;
    }
    SDL_FreeSurface(out);SDL_DestroyTexture(tx);SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);SDL_Quit();
    return 0;
}
