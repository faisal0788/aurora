// All detail levels reference the same global vertex buffer. Most
// individual ranges fit a local 16-bit index, even though the library
// doesn't. No vertex moves, no change in triangle order or precision.
typedef void (APIENTRY *DrawBased)(GLenum,GLsizei,GLenum,const void *,GLint);
static DrawBased drawBased;
typedef struct {unsigned first,count,offset;int base,slot;} PackedRun;
static PackedRun runs[4*AU_SLOT_COUNT];
static int runCount;
static int compareRun(const void *x,const void *y){
    const PackedRun *a=x,*b=y;
    return a->first==b->first?a->slot-b->slot:a->first<b->first?-1:1;
}
static size_t packIndices(unsigned *data,size_t bytes){
    runCount=0;
    if(getenv("AURORA_WIDE_INDICES")||
       (!SDL_GL_ExtensionSupported("GL_ARB_draw_elements_base_vertex")&&
        !SDL_GL_ExtensionSupported("GL_EXT_draw_elements_base_vertex")))return bytes;
    drawBased=(DrawBased)SDL_GL_GetProcAddress("glDrawElementsBaseVertex");
    if(!drawBased)return bytes;
    for(int i=0;i<AU_SLOT_COUNT;i++){
        ShadowRange levels[]={{counts[2+2*i],counts[3+2*i]},shadowRange[i],normalRange[i],distantRange[i]};
        for(int j=0;j<4;j++)if(levels[j].amount)
            runs[runCount++]=(PackedRun){levels[j].first,levels[j].amount,0,-1,i};
    }
    qsort(runs,runCount,sizeof runs[0],compareRun);
    int unique=0;
    // Reject unsupported overlaps before modifying a single byte.
    for(int i=0;i<runCount;i++){
        PackedRun r=runs[i];
        if(r.first>bytes/4||r.count>bytes/4-r.first){runCount=0;return bytes;}
        if(unique){
            PackedRun *prev=runs+unique-1;
            if(prev->first==r.first&&prev->count==r.count){
                if(r.slot>=80&&r.slot<84)prev->slot=r.slot;
                continue;
            }
            if(r.first<prev->first+prev->count){runCount=0;return bytes;}
        }
        runs[unique++]=r;
    }
    runCount=unique;
    unsigned out=0;
    for(int i=0;i<unique;i++){
        PackedRun *r=runs+i;
        unsigned *source=data+r->first;
        unsigned low=source[0],high=source[0];
        for(unsigned j=1;j<r->count;j++){
            low=SDL_min(low,source[j]);high=SDL_max(high,source[j]);
        }
        // Trees also use glDrawElementsInstanced on older GL drivers.
        r->offset=out;
        if(high<counts[0]&&high-low<=65535&&(r->slot<80||r->slot>=84)){
            r->base=(int)low;
            for(unsigned j=0;j<r->count;j+=2){
                uint16_t pair[2]={(uint16_t)(source[j]-low),0};
                if(j+1<r->count)pair[1]=source[j+1]-low;
                memcpy(data+out++,pair,sizeof pair);
            }
        }else{
            memmove(data+out,source,4*r->count);
            out+=r->count;
        }
    }
    fprintf(stderr,"[Aurora] Mesh indices %zu -> %u bytes (%d unique ranges)\n",bytes,4*out,unique);
    return 4*out;
}
static const PackedRun *findRun(unsigned first){
    int lo=0,hi=runCount;
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(runs[mid].first<first)lo=mid+1;else hi=mid;
    }
    return lo<runCount&&runs[lo].first==first?runs+lo:NULL;
}
static void drawRange(ShadowRange stream){
    const PackedRun *r=findRun(stream.first);
    if(!r){
        if(!runCount)glDrawElements(GL_TRIANGLES,stream.amount,GL_UNSIGNED_INT,(void*)(uintptr_t)(4*stream.first));
        return;
    }
    const void *offset=(void*)(uintptr_t)(4*r->offset);
    if(r->base>=0)drawBased(GL_TRIANGLES,stream.amount,GL_UNSIGNED_SHORT,offset,r->base);
    else glDrawElements(GL_TRIANGLES,stream.amount,GL_UNSIGNED_INT,offset);
}
