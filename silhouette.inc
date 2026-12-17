// Build a silhouette index stream once at load time. A sub-pixel position cell
// can share a vertex in the depth atlas even across material/UV seams, but
// never across bones. The lit streams preserve material, joint and hard-edge
// boundaries. Colour and picking always use the same index buffer.
typedef struct { unsigned first,amount; } ShadowRange;
static ShadowRange shadowRange[AU_SLOT_COUNT],normalRange[AU_SLOT_COUNT],distantRange[AU_SLOT_COUNT];
typedef struct { int16_t x,y,z; unsigned bone,vertex; } ShadowCell;

static unsigned shadowMesh(FILE *f,long base,unsigned *idx,unsigned n,unsigned *dst,int cellSize,int lit,int creases){
    unsigned low=counts[0],high=0;
    for(unsigned i=0;i<n;i++){
        if(idx[i]<low)low=idx[i];
        if(idx[i]>high)high=idx[i];
    }
    // Custom imports may have sparse spans. Fall back to the regular mesh.
    if(!n||high>=counts[0]||high-low>262143)return 0;
    unsigned len=high-low+1,size=2,out=0;
    while(size<len*2)size*=2;
    ShadowCell *table=calloc(size,sizeof(*table));
    unsigned *remap=malloc(len*sizeof(*remap));
    unsigned char *verts=malloc(len*20);
    if(!verts||!table||!remap||fseek(f,base+low*20,SEEK_SET)||fread(verts,20,len,f)!=len)goto done;
    for(unsigned i=0;i<len;i++){
        const unsigned char *v=verts+i*20;
        int16_t xyz[3];memcpy(xyz,v,sizeof xyz);
        int x=(xyz[0]+32768)/cellSize,y=(xyz[1]+32768)/cellSize,z=(xyz[2]+32768)/cellSize;
        unsigned bone=v[11]+(lit?256*v[9]:0);
        // Keep bevels and sheet metal on opposite sides of a crease apart.
        if(creases&&lit){
            const int8_t *normal=(const int8_t *)(v+6);
            int axis=abs(normal[1])>abs(normal[0]);
            if(abs(normal[2])>abs(normal[axis]))axis=2;
            bone=bone*6+axis*2+(normal[axis]<0);
        }
        unsigned k=(x*73856093u^y*19349663u^z*83492791u^bone*2654435761u)&(size-1);
        if(v[11]){
            uint16_t hinge[3];memcpy(hinge,v+12,sizeof hinge);
            k=(k^(hinge[0]*2654435761u)^(hinge[1]*19349663u)^(hinge[2]*83492791u))&(size-1);
        }
        ShadowCell *cell=table+k;
        while(cell->vertex&&(cell->x!=x||cell->y!=y||cell->z!=z||cell->bone!=bone||
              (v[11]&&memcmp(v+12,verts+(cell->vertex-1-low)*20+12,6)))){
            k=(k+1)&(size-1);cell=table+k;
        }
        if(!cell->vertex)*cell=(ShadowCell){x,y,z,bone,low+i+1};
        remap[i]=cell->vertex-1;
    }
    for(unsigned i=0;i<n;i+=3){
        unsigned a=remap[idx[i]-low],b=remap[idx[i+1]-low],c=remap[idx[i+2]-low];
        if(a==b||b==c||c==a)continue;
        dst[out++]=a;dst[out++]=b;dst[out++]=c;
    }
done:
    free(verts);free(remap);free(table);
    return out;
}

static int mobileMesh(int slot){return slot>=90&&slot<=176;}
static int fieldMesh(int slot){
    return mobileMesh(slot)||(slot>=AU_P_E1&&slot<AU_P_END)||(slot>=300&&slot<AU_SLOT_COUNT);
}
// Shape and material decisions use projected size before supersampling.
// Selection, animation and AA never change the visible index stream.
// High-DPI screens can show finer geometry. Preserve the tactical tier
// even when a 720p logical field is displayed at 1080p.
typedef struct {float distant,close; ShadowRange stream;} ModelDetail;
static ModelDetail fieldDetail(int slot,float projected,float density){
    float size=projected*(1.f+.2f*(density-1.f));
    ModelDetail d={1.f-auSmooth((size-.81f)/.31f),auSmooth((size-1.42f)/.93f),
                   {counts[2+2*slot],counts[3+2*slot]}};
    if(d.distant>.5f&&distantRange[slot].amount)d.stream=distantRange[slot];
    else if(d.close<.5f&&normalRange[slot].amount)d.stream=normalRange[slot];
    return d;
}

// Use a narrow hysteresis band for triangle count. Lighting weights
// remain continuous. Track by actor and mesh, never submission order.
static int packedFormation;
static unsigned formationEpoch;
static void countFormation(void){
    int n=0;
    if(formationEpoch!=sceneEpoch){formationEpoch=sceneEpoch;packedFormation=0;}
    if(flight&&mag<1.6f)for(int i=0;i<live_count;i++){
        const Actor *a=live+i;
        if(a->role>1||a->health<=0)continue;
        WorldPoint p=project3(actorPos(a));
        if(p.z*invDistance<.95f&&p.x>=-25&&p.x<camW+25&&p.y>=-25&&p.y<camH+25)n++;
    }
    // The count and size bands both have hysteresis. Never reduce
    // geometry when inspecting one of these units at close range.
    packedFormation=n>=(packedFormation?184:240);
}
static ModelDetail steadyDetail(int slot,float projected,float density,const Actor *a){
    ModelDetail d=fieldDetail(slot,projected,density);
    static struct DetailState {int id,slot,tier;unsigned epoch,at;} states[HISTORY];
    if((unsigned)(a->historySlot-1)>=HISTORY)return d;
    struct DetailState *s=states+a->historySlot-1;
    float size=projected*(1.f+.2f*(density-1.f));
    int tier=d.distant>.5f?0:d.close<.5f?1:2;
    if(s->id==a->id&&s->slot==slot&&s->epoch==sceneEpoch&&frameStamp-s->at<190){
        if(s->tier==0&&size<.998f)tier=0;
        if(s->tier>0&&size>.932f&&tier==0)tier=1;
        if(s->tier==2&&size>1.80f)tier=2;
        if(s->tier<2&&size<1.97f&&tier==2)tier=1;
    }
    if(packedFormation&&a->role<=1&&size<1.56f&&distantRange[slot].amount){
        float start=1.38f+((unsigned)a->id%31)*.004f;
        if(size<start||(s->tier==0&&s->id==a->id&&size<start+.05f))tier=0;
    }
    *s=(struct DetailState){a->id,slot,tier,sceneEpoch,frameStamp};
    if(tier==0&&distantRange[slot].amount)d.stream=distantRange[slot];
    else if(tier<=1&&normalRange[slot].amount)d.stream=normalRange[slot];
    else d.stream=(ShadowRange){counts[2+2*slot],counts[3+2*slot]};
    return d;
}
static unsigned *appendShadows(FILE *f,long base,unsigned *data,size_t *bytes){
    memset(shadowRange,0,sizeof shadowRange);
    memset(normalRange,0,sizeof normalRange);
    memset(distantRange,0,sizeof distantRange);
    if(base<0)return data;
    // Reserve only for eligible slots. Imports can alias the same index span.
    size_t extra=0;
    for(int s=80;s<AU_SLOT_COUNT;s++){
        if(s>=84&&!fieldMesh(s))continue;
        extra+=(s>=84&&s<300?3ull:2ull)*counts[3+s*2];
        if(extra>3ull*counts[1])return data;
    }
    unsigned *grown=realloc(data,*bytes+sizeof(*data)*extra);
    if(!grown)return data;
    unsigned end=counts[1];
    for(int s=80;s<AU_SLOT_COUNT;s++){
        if(s>=84&&!fieldMesh(s))continue;
        unsigned *src=grown+counts[2+s*2],n=counts[3+s*2];
        if(!n)continue;
        int mobile=mobileMesh(s),person=s>=AU_P_E1&&s<AU_P_END;
        if(s<300){
            unsigned depth=shadowMesh(f,base,src,n,grown+end,mobile?174:person?136:64,0,0);
            shadowRange[s]=(ShadowRange){end,depth};
            end+=depth;
        }
        // Positions are in 1/128 model units. Keep the middle mesh close
        // to the original at 1x. Trees retain their separate batch policy.
        if(s>=84){
            unsigned mid=shadowMesh(f,base,src,n,grown+end,person?46:56,1,!person);
            normalRange[s]=(ShadowRange){end,mid};
            end+=mid;
        }
        int cell=s<84?136:person?82:mobile?104:92;
        unsigned farCount=shadowMesh(f,base,src,n,grown+end,cell,1,s>=84&&!person);
        distantRange[s]=(ShadowRange){end,farCount};
        end+=farCount;
    }
    *bytes=end*sizeof(*data);
    return grown;
}
