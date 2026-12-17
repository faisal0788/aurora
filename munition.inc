// Two consecutive observed positions, never a predicted target or a forged
// trajectory. Reproject both ends each frame and clip at fresh fog.
typedef struct {
    unsigned id,epoch,frame,when;
    WorldPoint tail,head;
} ShotPath;
static ShotPath paths[256];
static void shotPath(const FxStamp *f,WorldPoint p,SDL_Rect dst,float k,float density,unsigned now){
    if(!f->id||atXY(p.x,p.y).visibility!=255)return;
    // FX slots can survive more than one presentation. A long GPU
    // frame must not retrigger a muzzle impulse for that same animation.
    unsigned bucket=(f->id*2654435761u)>>24;
    ShotPath *path=paths+bucket;
    for(int probe=0;probe<8;probe++){
        ShotPath *entry=paths+((bucket+probe)&255);
        if(entry->epoch==sceneEpoch&&entry->id==f->id){path=entry;break;}
        if(!entry->id||entry->epoch!=sceneEpoch||now-entry->when>now-path->when)path=entry;
    }
    int fresh=path->epoch!=sceneEpoch||path->id!=f->id;
    if(!fresh&&(int)(f->frame-path->frame)<0)return;
    int first=fresh||f->frame-path->frame>3||(f->kind==PROJECTILE&&now-path->when>150);
    if(first){
        *path=(ShotPath){f->id,sceneEpoch,f->frame,now,p,p};
        // Restrict kickback to a visible muzzle report matching an actual
        // turret front. A flash between two barrels must not move both.
        if(f->kind==SHOT&&(!strncmp(f->name,"GUNFIRE",7)||!strncmp(f->name,"MUZZ",4))){
            float closest=23*23;
            Track *gun=NULL;
            for(int j=0;j<live_count;j++){
                const Actor *a=live+j;
                if(a->role||a->model>3||a->air>0||!a->submitted||!a->historySlot)continue;
                // A muzzle AnimClass can have a ground elevation even
                // when its sprite was displaced to the end of a gun.
                // Compare both anchors in the host's original projection.
                float dx=f->x+f->mapX-sceneX-a->sx,dy=(f->y+f->mapY-sceneY-a->sy)*2;
                float heading=a->b-.78539816f;
                float along=dx*cosf(heading)+dy*sinf(heading),side=dy*cosf(heading)-dx*sinf(heading);
                if(along<12||along>75||fabsf(side)>16)continue;
                float miss=(along-48)*(along-48)+side*side*1.7f;
                if(miss<closest){gun=history+a->historySlot-1;closest=miss;}
            }
            if(gun&&(!gun->fired||now-gun->fired>115)){
                gun->fired=now;
#ifdef AU_TEST
                if(getenv("AURORA_FX_TRACE"))fprintf(stderr,"[recoil] %x %.1f\n",gun->id,sqrtf(closest));
#endif
            }
        }
        return;
    }
    if(path->frame!=f->frame){
        path->tail=path->head;path->head=p;path->when=now;path->frame=f->frame;
    }
    if(f->kind!=PROJECTILE||!quality)return;
    WorldPoint a=path->tail;
    float length=hypotf(a.x-p.x,a.y-p.y);
    if(length<1||length>112||fabsf(a.z-p.z)>55)return;
    float fraction=fminf(1,32/length);
    WorldPoint prev=project3(p);
    if(prev.z*invDistance>.88f)return;
    for(int n=1;n<=5;n++){
        float u=fraction*.2f*n;
        WorldPoint point={p.x+u*(a.x-p.x),p.y+u*(a.y-p.y),p.z+u*(a.z-p.z)};
        if(atXY(point.x,point.y).visibility!=255)break;
        WorldPoint cur=project3(point);
        if(cur.z*invDistance>.88f)break;
        float alpha=(1-.16f*n)*(1-.72f*density),w=limit(mag,.85f,2.1f)*k;
        float x=dst.x+k*prev.x,y=dst.y+k*prev.y,tx=dst.x+k*cur.x,ty=dst.y+k*cur.y;
        segment(x,y,tx,ty,w*2.6f,0xe88748,76*alpha);
        segment(x,y,tx,ty,w,0xffe6a7,225*alpha);
        prev=cur;
    }
}
