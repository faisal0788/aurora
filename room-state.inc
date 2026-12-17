// Read-only diagnostic on the simulation thread. A commutative aggregate
// ignores local allocation order. Do not include selection, camera or time.
static uint64_t mixState(uint64_t h,uint32_t value){
    return (h^value)*1099511628211ULL;
}
static void roomSample(uint32_t frame){
    if(!roomEnabled() || frame%90)return;
    unsigned houses=MEM32(HOUSE_ARRAY+DVC_ITEMS),hn=MEM32(HOUSE_ARRAY+DVC_COUNT);
    unsigned units=MEM32(TECHNO_ARRAY+DVC_ITEMS),n=MEM32(TECHNO_ARRAY+DVC_COUNT);
    if(!houses||hn>512||!units||n>65536)return;
    uint64_t sum=mixState(frame,hn);
    for(unsigned i=0;i<hn;i++){
        unsigned h=MEM32(houses+4*i);
        if(!h)continue;
        uint64_t v=mixState(MEM32(h+HOUSE_INDEX),MEM32(h+HOUSE_BALANCE));
        v=mixState(v,MEM32(h+HOUSE_POWER_OUT));
        v=mixState(v,MEM32(h+HOUSE_POWER_DRAIN));
        sum+=mixState(v,MEM8(h+HOUSE_DEFEATED));
    }
    for(unsigned i=0;i<n;i++){
        unsigned o=MEM32(units+4*i),type;
        if(!o)continue;
        switch(MEM32(o)){
            case VT_UNIT:type=MEM32(o+UNIT_TYPE);break;
            case VT_INFANTRY:type=MEM32(o+INFANTRY_TYPE);break;
            case VT_AIRCRAFT:type=MEM32(o+AIRCRAFT_TYPE);break;
            case VT_BUILDING:type=MEM32(o+BUILDING_TYPE);break;
            default:continue;
        }
        if(!type)continue;
        unsigned owner=MEM32(o+TECHNO_OWNER);
        uint64_t v=owner?MEM32(owner+HOUSE_INDEX):~0u;
        for(int j=0;j<24 && MEM8(type+TYPE_ID+j);j++)v=mixState(v,MEM8(type+TYPE_ID+j));
        for(int j=0;j<12;j+=4)v=mixState(v,MEM32(o+OBJ_LOCATION+j));
        v=mixState(v,MEM32(o+OBJ_HEALTH));
        v=mixState(v,MEM32(o+MISSION_CURRENT));
        v=mixState(v,MEM8(o+OBJ_IS_ALIVE)+2*MEM8(o+OBJ_IS_ON_MAP)+4*MEM8(o+OBJ_IN_LIMBO));
        sum+=v^(v>>29);
    }
    roomCheck(frame,sum);
}
