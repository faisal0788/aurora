// Primary range is a reference, not an attack prediction. Limit every
// segment to live terrain and do not interpolate across the shroud.
static void rangeGuide(SDL_Rect dst,float k){
    if(!showRange||mouseUI.n||mouseUI.members!=1||mouseUI.reach<=0||mouseUI.reach>256*64)return;
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(!a->submitted||a->id!=mouseUI.group[0]||!a->localSelection||a->health<=0)continue;
        WorldPoint center=actorPos(a);
        for(int ring=0;ring<2;ring++){
            int distance=ring?mouseUI.minimum:mouseUI.reach;
            if(distance<=0||distance>mouseUI.reach)continue;
            float radius=distance*(42.426407f/256.f);
            int n=8*(int)limit(ceilf(radius/21),12,136);
            WorldPoint prior={0};int ready=0;
            for(int i=0;i<=n;i++){
                float angle=6.2831853f*i/n;
                WorldPoint p={center.x+radius*cosf(angle),center.y+radius*sinf(angle),0};
                LandCell d=atXY(p.x,p.y);
                if(!d.exists||d.visibility!=255){ready=0;continue;}
                p.z=cellZ(d)+.7f;
                WorldPoint q=project3(p);
                if(q.z*invDistance>.92f){ready=0;continue;}
                if(ready&&i%4){
                    float x=dst.x+k*prior.x,y=dst.y+k*prior.y,u=dst.x+k*q.x,v=dst.y+k*q.y;
                    segment(x,y,u,v,2.8f*k,0x07161e,145);
                    segment(x,y,u,v,1.3f*k,ring?0xffb474:0x92edff,208);
                }
                prior=q;ready=1;
            }
#ifdef AU_TEST
            if(!ring&&getenv("AURORA_UI_TRACE"))fprintf(stderr,"[guide] %s %d %d\n",a->name,mouseUI.reach,mouseUI.minimum);
#endif
        }
        return;
    }
}
// Own troops only. Check the frontmost rendered object over the torso.
// Bound readbacks, even for a large formation behind a row of buildings.
static void coveredTroops(SDL_Rect dst,float k){
    int budget=4;
    if(!mouseUI.members||mouseUI.n||!pickReady)return;
    for(int j=0;j<live_count&&budget;j++){
        Actor *a=live+j;
        if(!a->localSelection||!a->submitted||a->role>1||a->air||a->health<=0)continue;
        WorldPoint p=actorPos(a);
        if(atXY(p.x,p.y).visibility!=255)continue;
        p.z+=a->vertical*(a->role?9:6);
        WorldPoint t=project3(p);
        if(t.x<0||t.x>=camW||t.y<0||t.y>=camH)continue;
        for(int i=0;i<live_count;i++){
            Actor *b=live+i;
            if(!b->submitted||b->role!=2)continue;
            int slot=meshSlot(b);
            if((unsigned)slot>=AU_SLOT_COUNT)continue;
            WorldPoint v=project3(actorPos(b));
            float s=mag/fmaxf(.24f,1-invDistance*v.z);
            float radius=s*bounds[slot][0]*b->scale;
            if(fabsf(t.x-v.x)>radius||t.y>v.y+radius*si||v.y-t.y>radius*si+s*co*bounds[slot][2]*b->vertical)continue;
            budget--;
            Hit h=readPick(t.x,t.y);
            if(h.kind!=MODEL_HIT||live[h.index].role!=2)break;
            float x=dst.x+k*t.x,y=dst.y+k*t.y;
            for(int side=-1;side<=1;side+=2){
                segment(x,y-3*k,x+side*5*k,y+2*k,4*k,0x051523,232);
                segment(x,y-3*k,x+side*5*k,y+2*k,2*k,0x85ffcf,255);
            }
            break;
        }
    }
}
static void dragPreview(SDL_Rect dst,float k,int x0,int y0,int x1,int y1,unsigned accent){
    for(int j=0;j<live_count;j++){
        const Actor *a=live+j;
        if(!a->submitted||a->role==2||a->role>3||!a->hasPick||a->health<=0||
           (unsigned)a->owner!=mouseUI.player||a->x<SDL_min(x0,x1)||a->x>SDL_max(x0,x1)||
           a->y<SDL_min(y0,y1)||a->y>SDL_max(y0,y1))continue;
        WorldPoint q=project3(actorPos(a));
        float x=dst.x+k*q.x,y=dst.y+k*q.y;
        for(int i=-1;i<=1;i+=2){
            segment(x+i*5*k,y,x+i*9*k,y,3*k,0x061624,225);
            segment(x+i*5*k,y,x+i*9*k,y,1.5f*k,accent,255);
        }
    }
}
