// Optional observer for long-running QA sessions. No host writes or orders.
// Names and counts here are for the test log and never feed the renderer.
static void matchTrace(void){
    static unsigned prior;
    static int defeated=-1;
    if(!getenv("AURORA_MATCH_TRACE"))return;
    unsigned me=MEM32(CURRENT_PLAYER);
    if(!me)return;
    int lost=!!MEM8(me+HOUSE_DEFEATED);
    if(lost==defeated&&tick>=prior&&tick-prior<240)return;
    prior=tick;defeated=lost;
    unsigned houses=MEM32(HOUSE_ARRAY+DVC_ITEMS),hn=MEM32(HOUSE_ARRAY+DVC_COUNT);
    unsigned units=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
    if(!houses||hn>512||!units||n>65536)return;
    for(unsigned i=0;i<hn;i++){
        unsigned h=MEM32(houses+i*4);
        if(!h)continue;
        int count=0,buildings=0;
        const char *first="-";
        for(unsigned j=0;j<n;j++){
            unsigned o=MEM32(units+j*4);
            if(!o||MEM32(o+TECHNO_OWNER)!=h||!MEM8(o+OBJ_IS_ALIVE)||MEM8(o+OBJ_IN_LIMBO))continue;
            count++;
            if(MEM32(o)==VT_BUILDING){
                unsigned type=MEM32(o+BUILDING_TYPE);
                if(!buildings&&type)first=(const char*)hle_ptr(type+TYPE_ID);
                buildings++;
            }
        }
        fprintf(stderr,"[match] %u house %u local %d defeated %d count %d buildings %d first %.24s\n",
                tick,MEM32(h+HOUSE_INDEX),h==me,!!MEM8(h+HOUSE_DEFEATED),count,buildings,first);
    }
}
