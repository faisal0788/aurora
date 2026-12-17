// A physical click can precede the host redraw after panning. Keep just
// one short press/release pair. The normal input path still owns the order.
typedef struct {
    unsigned player,tactical,at,serial,button,mods,owner;
    int x,y,rx,ry,up,id,mesh,worldX,worldY;
    float fx,fy,turn,pitch,zoom;
    Interaction context;
} PendingClick;
static PendingClick waiting;
static unsigned rejectedButtons;

static void cancelGesture(const SDL_Event *e){
    if(!waiting.button)return;
    if(e->type==SDL_MOUSEMOTION){
        if(abs(e->motion.x-waiting.x)+abs(e->motion.y-waiting.y)<=6)return;
    }else if(e->type==SDL_MOUSEBUTTONUP&&e->button.button==waiting.button){
        waiting.up=1;
        if(abs(e->button.x-waiting.x)+abs(e->button.y-waiting.y)<=6)return;
    }else if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEWHEEL&&
             e->type!=SDL_WINDOWEVENT&&e->type!=SDL_KEYDOWN&&e->type!=SDL_KEYUP&&e->type!=SDL_QUIT)return;
    waiting.button=0;
}
static void beginClick(const SDL_Event *e,Hit h,float x,float y){
    if((e->button.button!=SDL_BUTTON_LEFT&&e->button.button!=SDL_BUTTON_RIGHT)||
       pan||follow||mouseUI.n||mouseUI.members>=128||!requestedAt||
       SDL_GetTicks()-requestedAt>360||!pickReady)return;
    WorldPoint p;
    if(h.kind==MODEL_HIT&&live[h.index].role<4)p=actorPos(live+h.index);
    else if(h.kind==GROUND_HIT)p=nativePoint(h.x,h.y);
    else return;
    LandCell c=atXY(p.x,p.y);
    if(!c.exists||c.visibility!=255)return;
    waiting=(PendingClick){.player=livePlayer,.tactical=liveTactical,.at=SDL_GetTicks(),
        .serial=pickSerial,.button=e->button.button,.mods=SDL_GetModState(),.context=mouseUI,
        .x=e->button.x,.y=e->button.y,.fx=x,.fy=y,.turn=yaw,.pitch=tilt,.zoom=mag,
        .rx=sceneX,.ry=sceneY};
    if(h.kind==MODEL_HIT){
        Actor *a=live+h.index;
        waiting.id=a->id;waiting.owner=a->owner;waiting.mesh=a->mesh;
    }else{
        waiting.worldX=h.x+sceneX;waiting.worldY=h.y+sceneY;
    }
}
// Called after the host drains physical input, before the next present.
// Never resolve to a different unit, cell, player or command context.
int fieldClick(int allow,int *x,int *y){
    PendingClick *p=&waiting;
    if(!p->button)return 0;
    Interaction *s=&p->context;
    if(!allow||!enabled||referenceView||!flight||!mesh_ready||!playing()||pan||follow||cinematic||
       SDL_GetTicks()-p->at>430||p->player!=livePlayer||p->tactical!=liveTactical||
       p->mods!=(unsigned)SDL_GetModState()||mouseUI.n||s->sell!=mouseUI.sell||s->repair!=mouseUI.repair||
       mouseUI.members!=s->members||memcmp(mouseUI.group,s->group,s->members*sizeof(int))||
       fabsf(yaw-p->turn)>.5f||fabsf(tilt-p->pitch)>.5f||fabsf(mag-p->zoom)>.02f){
        p->button=0;return 0;
    }
    if(!p->up||!pickReady||pickSerial==p->serial||(sceneX==p->rx&&sceneY==p->ry))return 0;
    Hit h=readPick(p->fx,p->fy);
    WorldPoint point;
    if(p->id){
        if(h.kind!=MODEL_HIT){p->button=0;return 0;}
        const Actor *a=live+h.index;
        if(a->id!=p->id||a->mesh!=p->mesh||(unsigned)a->owner!=p->owner||a->health<=0||
           !a->submitted){p->button=0;return 0;}
        if(!a->hasPick)return 0;
        point=actorPos(a);
    }else{
        if(h.kind!=GROUND_HIT||abs(h.x+sceneX-p->worldX)>1||abs(h.y+sceneY-p->worldY)>1){p->button=0;return 0;}
        point=nativePoint(h.x,h.y);
    }
    LandCell c=atXY(point.x,point.y);
    if(!c.exists||c.visibility!=255||!toNative(p->fx,p->fy,x,y))return 0;
    int button=p->button;
    p->button=0;beyondUntil=0;
#ifdef AU_TEST
    fprintf(stderr,"[field-click] %x %d,%d after %u ms\n",p->id,*x,*y,SDL_GetTicks()-p->at);
#endif
    return button;
}
