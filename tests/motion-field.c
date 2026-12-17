// Offscreen renderer checks. No game objects or live session required.
// Compile against the same generated shader bundle as the playable build.
#define AU_WATER_TEST
#include "battle.c"
#ifndef AU_TEST
#include "roster.inc"
#endif
#undef NDEBUG
#include <assert.h>

Actor live[DRAW_LIST];
int live_count,enabled=1,motion=1;
SDL_Renderer *renderer;
enum { W=1280,H=720 };
static SDL_Texture *source;
static unsigned char ids[2][H][W][4];

static void frame(void){
    frameStamp+=16;
    orbitDt=.016f;
    poseFrame++;
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer,source,NULL,NULL);
    SDL_RenderFlush(renderer);
    castLight(W,H,H);
    render_world(W,H,1,W,H,(SDL_Rect){0,0,W,H},source);
    assert(glGetError()==GL_NO_ERROR);
}
static void picks(int n){
    int previous;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&previous);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,meshFbo);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,ids[n]);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,previous);
    assert(glGetError()==GL_NO_ERROR);
}
static void canopy(void){
    // More than one batch. Store independent heights, scales and headings.
    live_count=11;
    for(int i=0;i<live_count;i++){
        float z=i%3*3.f;
        live[i]=(Actor){.id=8300+17*i,.role=4,.model=80,.mesh=80,.health=1,.build=1,
            .scale=.83f+.04f*(i%5),.vertical=.94f+.03f*(i%4),.elevation=z,
            .sx=377+(i-5)*45,.sy=403-.8660254f*z};
    }
    AuInstanceDraw saved=instanceDraw;
    frame();picks(0);
    assert(!past.valid);
    instanceDraw=NULL;
    frameStamp-=16; // Compare the same instant of canopy movement.
    frame();picks(1);
    assert(past.valid);
    instanceDraw=saved;
    unsigned pixels[11]={0};
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        unsigned char *a=ids[0][y][x],*b=ids[1][y][x];
        if(a[3]!=64&&b[3]!=64)continue;
        assert(a[3]==b[3]&&a[0]==b[0]&&a[1]==b[1]);
        int i=a[0]+256*a[1]-1;
        assert(i>=0&&i<live_count);
        pixels[i]++;
    }
    for(int j=0;j<live_count;j++)assert(pixels[j]>64);
    printf("Tree picking matched for 11 trees, instancing %s.\n",saved?"available":"unavailable");
    focus.x+=4;frame();assert(!past.valid);
    frame();assert(past.valid);
    ca=0;sa=1;frame();assert(!past.valid);
    mag=1.22f;frame();assert(!past.valid);
    frameStamp+=200;frame();assert(!past.valid);
    motion=0;frame();assert(!past.ready);
    motion=1;frame();assert(!past.valid);
    frame();assert(past.valid);
    sceneEpoch++;frame();assert(!past.valid);
    puts("History rejected after camera change, stall, reduced motion and scene change.");
}
static void fall(void){
    Actor a=live[5];
    unsigned key=((unsigned)a.id*2654435761u)>>(32-11);
    history[key]=(Track){.id=a.id,.role=4,.model=80,.mesh=80,.x=a.sx+sceneX,.y=a.sy+sceneY,
                         .elevation=a.elevation,.scale=a.scale,.vertical=a.vertical,.seen=frameStamp,.valid=1};
    tick=42;
    live_count=0;
    takeDeaths(frameStamp);
    assert(!ruinHead&&!blastHead);
    deaths[0]=(LastHit){a.id,tick,4};deathCount=1;
    takeDeaths(frameStamp);
    assert(ruinHead==1&&ruins[0].actor.role==4&&!blastHead&&!scarHead);
    frameStamp+=860;
    frame();picks(0);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(ids[0][y][x][3]!=64);
    puts("A missing tree was ignored. A confirmed fall left no target, blast or crater.");
}
static int lightCount(void){
    int n=-1;
    glGetUniformiv(worldProgram,glGetUniformLocation(worldProgram,"sourceCount"),&n);
    return n;
}
static void foundationReuse(void){
    Actor a={.id=512,.role=2,.owner=74,.anchorU=123,.anchorV=234,.anchorZ=12,.name="GAPOWR"};
    assert(sameFoundation(&a,512,74,123,234,12,"GAPOWR"));
    assert(!sameFoundation(&a,512,74,123,234,12,"GAREFN"));
    assert(!sameFoundation(&a,512,75,123,234,12,"GAPOWR"));
    assert(!sameFoundation(&a,512,74,379,234,12,"GAPOWR"));
    assert(!sameFoundation(&a,512,74,123,490,12,"GAPOWR"));
    assert(!sameFoundation(&a,512,74,123,234,0,"GAPOWR"));
    puts("Recycled building addresses require matching ownership, type and foundation.");
}
static void street(void){
    live_count=1;
    Actor *lot=live;
    *lot=(Actor){.id=25,.role=2,.model=70,.mesh=artSlot("CATEXS01"),.scale=1,.vertical=1,
                  .health=1,.build=1,.sx=377,.sy=403,.name="CATEXS01"};
    assert(civicLot(lot));
    Actor hand={0};
    float yaw;
    WorldPoint a,b;
    assert(civicWalk(lot,&hand,1,0,&a,&yaw));
    assert(civicWalk(lot,&hand,3,0,&b,&yaw));
    assert(hypotf(a.x-b.x,a.y-b.y)>16);
    night=.9f;
    frame();picks(0);
    assert(lightCount()==1);
    // Disable street activity and window spill at the same instant.
    lot->powerLoss=1;
    frameStamp-=16;
    frame();picks(1);
    assert(lightCount()==0&&!memcmp(ids[0],ids[1],sizeof ids[0]));
    lot->powerLoss=0;
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=0;
    assert(!civicWalk(lot,&hand,1,0,&a,&yaw));
    frame();assert(lightCount()==0);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=255;
    night=0;
    lot->health=.21f;
    frame();assert(lightCount()==1);
    motion=0;frame();assert(lightCount()==0);motion=1;
    puts("Civilians, lighting, fog, reduced motion and unchanged pick pixels passed.");
    // The host may reuse an ID. Only the rebuilt site should be cleared.
    Track t={.role=2,.id=lot->id,.mesh=lot->mesh,.model=70,.scale=1,.vertical=1,
             .x=lot->sx+sceneX,.y=lot->sy+sceneY};
    leaveRuin(&t,frameStamp);
    t.x+=140;
    leaveRuin(&t,frameStamp);
    live_count=0;
    frameStamp+=1200;
    frame();assert(lightCount()>0);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=0;
    frame();assert(lightCount()==0);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=255;
    frameStamp+=600000;
    frame();picks(0);
    assert(ruins[1].born&&ruins[2].born&&scars[0].scorch&&scars[1].scorch);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(ids[0][y][x][3]!=64);
    clearFoundation(lot,lot->sx+sceneX,lot->sy+sceneY);
    assert(!ruins[1].born&&ruins[2].born&&!scars[0].scorch&&scars[1].scorch);
    // An effect with no mesh must not leave a permanent mark beneath a rebuild.
    ruinHead=scarHead=0;
    memset(scars,0,sizeof scars);memset(ruins,0,sizeof ruins);
    t.mesh=0;
    leaveRuin(&t,frameStamp);
    assert(!ruinHead&&scarHead==1&&scars[0].scorch);
    clearFoundation(lot,t.x,t.y);
    assert(!scars[0].scorch);
    puts("Debris stayed non-interactive at ten minutes and cleared on site reuse.");
}
// Freeze the shadow atlas, then change only the visible geometry. The
// background must not acquire a second silhouette from screen-space light.
static void checkSilhouette(int placement){
    static unsigned char color[2][H][W][4];
    int count=live_count;
    frame();picks(0);
    glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,color[0]);
    SDL_Rect dst={0,0,W,H};
    // Placement keeps the underlying land selectable, with identical lighting.
    if(placement){
        mouseUI.n=1;
        render_world(W,H,1,W,H,dst,source);
        picks(1);
        glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,color[1]);
        assert(!memcmp(color[0],color[1],sizeof color[0]));
        mouseUI.n=0;
    }
    live_count=0;
    render_world(W,H,1,W,H,dst,source);
    glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,color[1]);
    assert(glGetError()==GL_NO_ERROR);
    unsigned model[2]={0},ground=0,leaks=0;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        unsigned char *hit=ids[0][y][x];
        if(hit[3]==64){
            assert(hit[0]>=1&&hit[0]<=count);
            model[hit[0]-1]++;
            if(placement)assert(ids[1][y][x][3]>=128);
        }else if(hit[3]>=128){
            ground++;
            for(int k=0;k<3;k++)
                if(abs(color[0][y][x][k]-color[1][y][x][k])>1){leaks++;break;}
        }
    }
    if(leaks||ground<W*H/8||model[0]<32)
        fprintf(stderr,"%s: %u visible pixels, %u of %u ground pixels changed.\n",
                live[0].name,model[0],leaks,ground);
    assert(ground>W*H/8&&!leaks);
    for(int i=0;i<count;i++)assert(model[i]>=32);
}
static void silhouettes(void){
    motion=0;night=wetness=0;
    ruinHead=scarHead=0;
    mag=13;ca=1;sa=0;si=sinf(.28f);co=cosf(.28f);
    focus.z=11;
    live_count=2;
    live[0]=(Actor){.id=15,.role=1,.model=30,.mesh=artSlot("E2"),.name="E2",
        .scale=1,.vertical=1,.health=1,.build=1,.sx=362,.sy=403,.a=2.56f,.color=11};
    live[1]=(Actor){.id=16,.role=1,.model=43,.mesh=artSlot("ADOG"),.name="ADOG",
        .scale=1,.vertical=1,.health=1,.build=1,.sx=392,.sy=403,.a=2.56f,.color=21};
    checkSilhouette(1);
    puts("No silhouette on the terrain. Placement preserved colour and ground picking.");

    if(!getenv("AURORA_ALL_SILHOUETTES"))return;
    static const struct {const char *name;int slot;} art[]={
#define AU_MESH(type,slot,builder) {#type,slot},
#include "studio/catalog.inc"
#undef AU_MESH
    };
    unsigned total=sizeof art/sizeof *art;
    for(unsigned i=0;i<total;i++){
        int s=art[i].slot;
        Actor a={.id=777,.health=1,.build=1,.color=21,.animTime=.1f,.a=2.56f,.sx=377,.sy=403,
                 .anchorU=72*256,.anchorV=72*256,.scale=1,.vertical=1,.ownStructure=1};
        strcpy(a.name,art[i].name);
        a.role=s>=300?2:s>=200&&s<265?1:0;
        routeActor(&a);
        assert(a.mesh==s&&a.model>=0&&counts[2*s+3]);
        if(!a.role)fitVehicle(&a);
        float height=bounds[s][2]*a.vertical,r=bounds[s][0]*a.scale;
        focus.z=height*.46f;
        for(int view=0;view<2;view++){
            float angle=i*.381f+view,tilt=view?.716f:.287f;
            ca=cosf(angle);sa=sinf(angle);si=sinf(tilt);co=cosf(tilt);
            mag=fminf(H*.83f/fmaxf(14.f,height+2*r*si),W*.43f/fmaxf(1.f,r));
            live[0]=a;live_count=1;
            checkSilhouette(0);
        }
    }
    printf("Ground unchanged outside all %u registered models at two camera angles.\n",total);
}
static void wakesAtSea(void){
    motion=1;
    assert(fxKind("WAKE1")==-1&&fxKind("WAKE2")==-1);
    Actor *ship=live;
    unsigned now=frameStamp;
    resetTrails();
    sampleShipWakes(now);
    assert(!foamHead);
    ship->sx+=7;
    sampleShipWakes(now+100);
    assert(foamHead==5&&foam[0].side==-foam[1].side&&foam[0].power>.9f);
    WorldPoint q=foam[0].p;
    ship->sy+=1;
    sampleShipWakes(now+200);
    assert(foamHead==10&&foam[5].power<foam[0].power);
    assert(foam[5].dy>.99f&&foam[0].dx>.99f);
    float oldMag=mag;
    mag=1.4f;ca=1;sa=0;
    sampleShipWakes(now+300);
    assert(foamHead==10&&foam[0].p.x==q.x&&foam[0].p.y==q.y);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=0;
    ship->sx+=7;
    drawShipWakes(W,H,now+400);
    assert(foamHead==10);
    for(int i=0;i<FOAM_COUNT;i++)assert(!foam[i].start);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=255;
    motion=0;ship->sx+=7;
    sampleShipWakes(now+500);assert(foamHead==10);
    motion=1;mag=oldMag;
    SDL_RenderFlush(renderer);
    assert(glGetError()==GL_NO_ERROR);
    puts("Wake pressure, turn, camera, shroud and reduced motion passed.");
}
// Change only the mirror pass at a frozen camera. It must shade the sea
// without touching the host's selection IDs, even across a camera turn.
static void sea(void){
    motion=1; // The preceding silhouette test freezes all effects.
    static unsigned char rgb[2][H][W][4];
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i]=(LandCell){.visibility=255,.exists=1,.material=2};
    received++;
    focus=(WorldPoint){377-.5f*camW,4320+2*403-camH,10};
    live_count=1;
    live[0]=(Actor){.id=17,.model=26,.mesh=artSlot("DEST"),.name="DEST",
          .scale=1,.vertical=1,.build=1,.health=1,.sx=377,.sy=403,.a=1.5f,.color=21};
    si=sinf(.39f);co=cosf(.39f);
    for(int side=0;side<2;side++){
        ca=side?0:1;sa=side?1:0;mag=side?3.2f:4.5f;
        // Wait for the worker and sliced GPU upload before freezing time.
        for(int n=0;n<120&&uploaded!=received;n++)frame();
        assert(uploaded==received);
        assert(reflectedActors()==1);
        for(int n=0;n<2;n++){
            if(n)setenv("AURORA_NO_MIRROR","1",1);
            else unsetenv("AURORA_NO_MIRROR");
            past.ready=0;frame();picks(n);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,meshFbo);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,rgb[n]);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
            assert(glGetError()==GL_NO_ERROR);
            if(!n)frameStamp-=16;
        }
        assert(mirrorWidth==(W+2)/3&&mirrorHeight==(H+2)/3);
        assert(!memcmp(ids[0],ids[1],sizeof ids[0]));
        int changed=0;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int delta=0;
            for(int c=0;c<3;c++)delta+=abs(rgb[0][y][x][c]-rgb[1][y][x][c]);
            if(delta>6)changed++;
        }
        fprintf(stderr,"Water reflection changed %d pixels with identical picks at angle %d.\n",changed,90*side);
        assert(changed>150);
        // A broad crest crosses the boat at two angles. It must be visible
        // on water, without tinting a single hull or changing a pick.
        resetTrails();
        frameStamp-=16;
        foam[foamHead++]=(Foam){.p=actorPos(live),.dx=1,.r=58,.power=1,.start=frameStamp-410};
        past.ready=0;frame();picks(0);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,meshFbo);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,rgb[0]);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
        assert(!memcmp(ids[0],ids[1],sizeof ids[0]));
        int hull=0,seaChanged=0,overHull=0;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int diff=memcmp(rgb[0][y][x],rgb[1][y][x],3)!=0;
            if(ids[0][y][x][3]==64){hull++;overHull+=diff;}
            else seaChanged+=diff;
        }
        fprintf(stderr,"Foam at %d degrees: %d water changes, %d/%d hull pixels changed.\n",
                side*90,seaChanged,overHull,hull);
        assert(seaChanged>150&&hull>100&&!overHull);
        resetTrails();
    }
    unsetenv("AURORA_NO_MIRROR");
    wakesAtSea();
    live[0].air=22;assert(!reflectedActors());live[0].air=0;
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=0;
    assert(!reflectedActors());
    for(int i=0;i<SIDE*SIDE;i++){
        visibleLand.data[i].visibility=255;
        visibleLand.data[i].span=1;
    }
    assert(!reflectedActors());
    quality=0;assert(!drawMirror(W,H));
    puts("No aircraft, hidden or bridge reflections. Economy bypassed the pass.");
}
// Reproduce a presentation where the pointer state is already the arrow
// but the actual frame still contains the last rotating order marker.
static void pointerTransition(void){
    unsigned short px[48][48]={0};
    Stamp stamp;
    cursors=(Stamp){.frame=tick,.x=24,.y=24,.n=1,.ink={{0,0,0xffff}}};
    px[24][24]=0xffff;
    assert(pointerStamp(&stamp,(uint8_t*)px,sizeof px[0],48,48)==POINTER_STAMP);
    int count=0;
    for(int j=-10;j<=10;j++)for(int i=-10;i<=10;i++){
        int r=i*i+j*j;
        if(r>=64&&r<=97){
            px[j+24][i+24]=(32+(count++%32))<<5;
        }
    }
    assert(pointerStamp(&stamp,(uint8_t*)px,sizeof px[0],48,48)==POINTER_RING);
    assert(stamp.n==count+1);
    // An unrelated solid green selection bar must not be treated as a ring.
    memset(px,0,sizeof px);
    for(int i=0;i<32;i++)for(int j=0;j<4;j++)px[22+j][8+i]=0x7e0;
    assert(pointerStamp(&stamp,(uint8_t*)px,sizeof px[0],48,48)==POINTER_STAMP);
    memset(&cursors,0,sizeof cursors);
    puts("Delayed command-ring presentation and selection bar passed.");
}
// Keep a vehicle at one world point. Moving the native viewport must not
// clip its shadow or move the contact patch, even far off the sprite surface.
static void flankShadows(void){
    static unsigned char shadow[2][160][192][4];
    static const float zoom[]={.75f,1.f,1.7f,3.f};
    quality=flight=motion=1;live_count=1;
    ca=0;sa=1;si=.342f;co=.9397f;
    focus=(WorldPoint){0,4320,0};
    memset(&visibleLand,0,sizeof visibleLand);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i]=(LandCell){.exists=1,.visibility=255};
    *live=(Actor){.role=0,.id=23,.health=1,.build=1,.name="MTNK",.a=.82f,.b=.83f,.color=21};
    routeActor(live);fitVehicle(live);
    for(int j=0;j<4;j++){
        mag=zoom[j];perspective=j==1;
        for(int moved=0;moved<2;moved++){
            sceneX=moved?875:0;sceneY=moved?1736:2160;
            live->sx=camW*.5f-sceneX;live->sy=camH*.5f+2160-sceneY;
            castLight(W,H,H);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,sunFbo);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glPixelStorei(GL_PACK_ROW_LENGTH,0);
            glReadPixels(1536-96,1024-80,192,160,GL_RGBA,GL_UNSIGNED_BYTE,shadow[moved]);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
            assert(glGetError()==GL_NO_ERROR);
        }
        int lit[2]={0},changed=0;
        for(int y=0;y<160;y++)for(int x=0;x<192;x++)for(int c=0;c<2;c++){
            lit[c]+=shadow[0][y][x][c]>0;
            changed+=abs(shadow[0][y][x][c]-shadow[1][y][x][c])>2;
        }
        printf("Ground shadow at %.2fx, %d caster and %d contact pixels, %d changed after pan.\n",mag,lit[0],lit[1],changed);
        assert(lit[0]>24&&lit[1]>24&&changed<6);
    }
}
// Check timestamp continuity when the surveyed patch moves. A re-hidden
// cell must have zero light immediately, including with motion disabled.
static void veilTiming(void){
    static float pixels[SIDE*SIDE][4];
    int k=72*SIDE+72;
    visibleLand.data[k].visibility=0;
    motion=1;uploaded=1;frameStamp=16000;received++;
    updateVeil();
    visibleLand.data[k].visibility=255;
    frameStamp+=30;received++;updateVeil();
    unsigned opened=frameStamp;
    visibleLand.x+=8;frameStamp+=60;received++;updateVeil();
    glBindTexture(GL_TEXTURE_2D,veil);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_FLOAT,pixels);
    assert(fabsf(1000*pixels[k-8][1]-opened)<.01f);
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i].visibility=0;
    frameStamp+=16;received++;updateVeil();
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_FLOAT,pixels);
    assert(pixels[k-8][0]==0&&pixels[k-8][1]<0);
    motion=0;visibleLand.data[k-8].visibility=255;received++;updateVeil();
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_FLOAT,pixels);
    assert(pixels[k-8][1]<0&&glGetError()==GL_NO_ERROR);
    puts("Reveal timing, immediate re-shroud and reduced motion passed.");
}
// Motion checks observe the submitted trail segments without a UI renderer.
static int trailStrokes;
void segment(float x,float y,float a,float b,float weight,unsigned color,int alpha){
    assert(isfinite(x)&&isfinite(y)&&isfinite(a)&&isfinite(b)&&weight>0&&alpha>=0&&color);
    trailStrokes++;
}
static void muzzleCheck(void){
    static FxStamp cue;
    flight=motion=1;sceneX=0;sceneY=2160;
    live_count=2;
    live[0]=(Actor){.id=111,.model=0,.historySlot=1,.submitted=1,.sx=360,.sy=410,.b=-.78539816f};
    live[1]=live[0];live[1].id=112;live[1].historySlot=2;live[1].sx+=34;
    history[0].fired=history[1].fired=0;
    cue=(FxStamp){.id=99,.kind=SHOT,.frame=43,.x=360,.y=383,.mapY=2160,.name="GUNFIRE"};
    WorldPoint ground=actorPos(live);
    LandCell *cell=visibleLand.data+((int)((ground.y+ground.x)/60)-visibleLand.x)+
        SIDE*((int)((ground.y-ground.x)/60)-visibleLand.y);
    assert(cell>=visibleLand.data&&cell<visibleLand.data+SIDE*SIDE);
    cell->visibility=0;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7000);
    assert(!history[0].fired&&!history[1].fired);
    cell->visibility=255;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7030);
    assert(history[0].fired==7030&&!history[1].fired);
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7160);
    cue.frame++;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7640);
    assert(history[0].fired==7030&&!history[1].fired);
    quality=1;
    cue.kind=PROJECTILE;cue.id=101;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7700);
    assert(!trailStrokes);
    cue.frame++;ground.x+=3;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7730);
    assert(trailStrokes==10);
    cue.frame++;ground.x+=200;
    shotPath(&cue,ground,(SDL_Rect){0},1,0,7760);
    assert(trailStrokes==10);
    puts("One visible muzzle cue triggered just its aligned turret, once. No trails across jumps.");
}
static void lensChecks(void){
    // Project a raised surface under an off-centre cursor. Both zoom
    // directions must retain that point, including on a perspective lens.
    flight=motion=1;follow=0;
    for(int hz=60;hz<=144;hz+=(hz==60?60:24))for(int lens=0;lens<=1;lens++){
        invDistance=lens/2000.f;
        ca=.6f;sa=.8f;co=.8f;si=.6f;
        mag=.75f;goal=2.2f;zoomSpeed=0;shiftX=shiftY=0;
        focus=(WorldPoint){0,4320,0};
        WorldPoint p={-68,4413,42};
        WorldPoint anchor=project3(p);
        pivotX=anchor.x;pivotY=anchor.y;pivotZ=p.z;
        unsigned base=frameStamp;
        for(int i=1;i<=hz;i++){
            if(i==hz/2)goal=.75f;
            advanceLens(W,H,base+(1000*i)/hz);
            focus=(WorldPoint){shiftX,4320+shiftY,0};
            WorldPoint q=project3(p);
            assert(fabsf(anchor.x-q.x)<.005f&&fabsf(anchor.y-q.y)<.005f);
        }
    }
    Actor a={.id=77,.role=0,.historySlot=21};
    int slot=100;
    packedFormation=0;
    assert(steadyDetail(slot,.90f,1,&a).stream.first==distantRange[slot].first);
    for(int n=0;n<15;n++)assert(steadyDetail(slot,n%2?.94f:.98f,1,&a).stream.first==distantRange[slot].first);
    assert(steadyDetail(slot,1.02f,1,&a).stream.first==normalRange[slot].first);
    for(int n=0;n<15;n++)assert(steadyDetail(slot,n%2?.94f:.98f,1,&a).stream.first==normalRange[slot].first);
    a.id++;
    assert(steadyDetail(slot,.94f,1,&a).stream.first==distantRange[slot].first);
    puts("Raised zoom anchor and both directions of the detail band passed.");
}
int main(void){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Window *window=SDL_CreateWindow("Motion QA",0,0,W,H,SDL_WINDOW_OPENGL);
    assert(window);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    assert(renderer);
    source=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
    assert(source);
    SDL_SetTextureBlendMode(source,SDL_BLENDMODE_NONE);
    static Uint32 blank[W*H];
    SDL_UpdateTexture(source,NULL,blank,4*W);
    camW=W-168;camH=H-32;centerX=W/2;centerY=H/2;
    prepare_world(W,H);
    flight=cinematic=1;
    sceneY=2160;
    received=visibleLand.ready=1;
    for(int i=0;i<SIDE*SIDE;i++)visibleLand.data[i]=(LandCell){.visibility=255,.exists=1};
    focus=(WorldPoint){377-.5f*camW,4320+2*403-camH,15};
    mag=1.7f;frameStamp=5000;
    assert(mesh_ready&&worldProgram&&cavityProgram&&targetW==W&&targetH==H);
    foundationReuse();pointerTransition();canopy();fall();street();silhouettes();sea();
    flankShadows();veilTiming();lensChecks();muzzleCheck();
    SDL_Quit();
}
