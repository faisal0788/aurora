// Build a silhouette index stream once at load time. A sub-pixel position cell
// can share a vertex in the depth atlas even across material/UV seams, but
// never across bones. Keep the full mesh for lit pixels, picks and portraits.
typedef struct { unsigned first,amount; } ShadowRange;
static ShadowRange shadowRange[AU_P_END];
typedef struct { int16_t x,y,z,bone; unsigned vertex; } ShadowCell;

static unsigned shadowMesh(FILE *f,long base,unsigned *idx,unsigned n,unsigned *dst){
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
        int x=(xyz[0]+32768)/64,y=(xyz[1]+32768)/64,z=(xyz[2]+32768)/64,bone=v[11];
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
    memset(shadowRange,0,sizeof shadowRange);
    if(base<0)return data;
    for(int s=AU_P_E1;s<AU_P_END;s++){
        unsigned n=counts[3+s*2];
        if(n>counts[1]-extra)return data;
        extra+=n;
    }
    unsigned *grown=realloc(data,*bytes+4*extra);
    if(!grown)return data;
    unsigned end=counts[1];
    for(int s=AU_P_E1;s<AU_P_END;s++){
        unsigned n=shadowMesh(f,base,grown+counts[2+s*2],counts[3+s*2],grown+end);
        shadowRange[s]=(ShadowRange){end,n};
        end+=n;
    }
    *bytes=end*4;
    return grown;
}
