// Recover lights from the actual body geometry, including artist overrides.
// Material 13 is the headlamp lens, 14 the red lens and 19 the cool lens.
// A hull without a painted lens gets a lamp at the closest fender corner.
// Ignore independent turrets, gun barrels, tracks, landing gear and rotors.
static void findLamps(ModelInfo &m,int slot,const std::vector<Packed> &vertices,
                      const std::vector<unsigned> &indices) {
    int role=fieldRole(slot);
    if(role<Miner || role==Scout || role==Ranger || role==Tech)
        return;
    bool navigation=role==Boat || role==Jet;
    float score[4]{-1.e6f,-1.e6f,-1.e6f,-1.e6f};
    for(unsigned i=m.full.first;i<m.full.first+m.full.count;++i) {
        const auto &v=vertices[indices[i]];
        if(v.part!=0)
            continue;
        Point p{v.p[0]/128.f,v.p[1]/128.f,v.p[2]/128.f};
        int side = p.y<0;
        float offset=fabsf(p.y);
        if(offset<.5f)
            continue;
        int socket=side;
        float rank;
        if(navigation) {
            // Prefer wingtip/navigation lights. Exclude a warning light at
            // the top of a mast or a beacon on the tail of a helicopter.
            bool lens=v.mat==(side?19:14) && offset>2.f;
            rank=offset*(role==Boat?1.f:3.f)-fabsf(p.z-9.f)+.16f*p.x+(lens?120.f:0.f);
        }else{
            bool tail=p.x<0;
            socket+=tail?2:0;
            bool lens=v.mat==(tail?14:13) && offset>3.f;
            rank=.94f*fabsf(p.x)+.73f*offset-1.05f*fabsf(p.z-8.3f)+(lens?120.f:0.f);
        }
        if(rank>score[socket]) {
            score[socket]=rank;
            m.lamps[socket]=p;
        }
    }
}
