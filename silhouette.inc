// Build a silhouette index stream once at load time. A sub-pixel position cell
// can share a vertex in the depth atlas even across material/UV seams, but
// never across bones. The distant lit stream also preserves each material
// boundary. Use it for colour and picking together. Portraits stay full detail.
typedef struct { unsigned first,amount; } ShadowRange;
static ShadowRange shadowRange[AU_P_END],distantRange[AU_P_END];
typedef struct { int16_t x,y,z;uint16_t bone; unsigned vertex; } ShadowCell;

static unsigned shadowMesh(FILE *f,long base,unsigned *idx,unsigned n,unsigned *dst,int lit){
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
        int cellSize=lit==2?136:lit?77:64;
        int x=(xyz[0]+32768)/cellSize,y=(xyz[1]+32768)/cellSize,z=(xyz[2]+32768)/cellSize;
        int bone=v[11]+(lit?256*v[9]:0);
        unsigned k=(x*73856093u^y*19349663u^z*83492791u^bone*2654435761u)&(size-1);
        ShadowCell *cell=table+k;
        while(cell->vertex&&(cell->x!=x||cell->y!=y||cell->z!=z||cell->bone!=bone)){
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

static unsigned *appendShadows(FILE *f,long base,unsigned *data,size_t *bytes){
    unsigned extra=0;
    const int first=80;
    memset(shadowRange,0,sizeof shadowRange);
    memset(distantRange,0,sizeof distantRange);
    if(base<0)return data;
    for(int s=first;s<AU_P_END;s++){
        if(s>=84&&s<AU_P_E1)continue;
        unsigned n=counts[3+s*2];
        if(n>counts[1]-extra)return data;
        extra+=n;
    }
    unsigned *grown=realloc(data,*bytes+8ull*extra);
    if(!grown)return data;
    unsigned end=counts[1];
    for(int s=first;s<AU_P_END;s++){
        if(s>=84&&s<AU_P_E1)continue;
        unsigned n=shadowMesh(f,base,grown+counts[2+s*2],counts[3+s*2],grown+end,0);
        shadowRange[s]=(ShadowRange){end,n};
        end+=n;
        n=shadowMesh(f,base,grown+counts[2+s*2],counts[3+s*2],grown+end,s<84?2:1);
        distantRange[s]=(ShadowRange){end,n};
        end+=n;
    }
    *bytes=end*4;
    return grown;
}
