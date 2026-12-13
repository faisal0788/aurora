// Enumerate the current rules once in QA. Grouping is based on the same
// routeActor function as rendering, including its default and exclusion cases.
#include "roster.inc"
static void listModels(void){
    static int done;
    if(done||!getenv("AURORA_CHECK"))return;
    done=1;
    // AircraftTypeClass constructor in this host registers at 0xA8B218.
    const unsigned collections[]={UNIT_TYPE_ARRAY,INFANTRY_TYPE_ARRAY,BUILDING_TYPE_ARRAY,0xA8B218u};
    for(int role=0;role<4;role++){
        unsigned a=collections[role],n=MEM32(a+DVC_COUNT),list=MEM32(a+DVC_ITEMS);
        if(!list||n>8192)continue;
        for(unsigned i=0;i<n;i++){
            unsigned type=MEM32(list+i*4);
            if(!type)continue;
            Actor unit={.role=role};
            memcpy(unit.name,hle_ptr(type+TYPE_ID),24);
            routeActor(&unit);
            fprintf(stderr,"[model] %d %d %.24s\n",role,unit.mesh,unit.name);
        }
    }
}
