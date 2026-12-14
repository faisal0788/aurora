#include "../library.hpp"
#include <set>
#include <iostream>
static unsigned paint(const Asset& s){
    switch(s.slot){
#include "../fleet_tints.inc"
#include "../civil_tints.inc"
    default:break;
    }
    struct {int role; const char *name;} actor={0,s.id};
    auto *a=&actor;
#include "../soviet-colors.inc"
    if(s.slot>=300 && s.slot<=376)return 0x6a6e78;
    return 0x7d856e;
}
static unsigned team(const Asset& s){
    if(s.slot>=90&&s.slot<100)return 0xf02b21;
    if(s.slot>=300 && s.slot<=376){
        constexpr unsigned tint[]={0x0858f6,0xf02b21,0xb945f8,0x26658a};
        for(auto e:structures::list)if(s.slot==unsigned(e.slot))return tint[e.family];
    }
    switch(s.slot){
        case 110:case 147:case 148:case 149:case 150:case 153:case 156:case 157:
        case 164:case 166:case 167:case 171:
        case AU_P_E2:case AU_P_SHK:case AU_P_BORIS:case AU_P_FLAKT:case AU_P_SENGINEER:
        case AU_P_DESO:case AU_P_IVAN:case AU_P_TERROR:case AU_P_LUNR:case AU_P_DOG:
        case AU_P_SQD:case AU_P_CIVAN:case AU_P_RMNV:case AU_P_VLADIMIR:return 0xf02b21;
        case AU_P_INIT:case AU_P_VIRUS:case AU_P_BRUTE:case AU_P_YURI:case AU_P_YURIPR:
        case AU_P_YENGINEER:case AU_P_PTROOP:case AU_P_SLAV:case AU_P_YDOG:case AU_P_YADOG:
        case 151:case 162:case 163:case 101:case 103:case 105:case 106:case 111:case 112:case 113:case 115:return 0xb945f8;
        default:return 0x0858f6;
    }
}
static void summary(const auasset::Header &h){
    std::set<int> groups;
    for(const auto& v:m.v)groups.insert(int(v.part));
    std::cout<<h.name<<"\t"<<h.slot<<"\t"<<h.vertices/3<<"\t"<<h.solids<<"\t"<<groups.size()<<"\n";
}
static void poses(const Asset& s,const char *out){
    auasset::require(s.slot>=AU_P_E1 && s.slot<AU_P_END,"No personnel pose for this asset");
    std::ofstream f(out,std::ios::binary);
    auasset::require(bool(f),"Could not create pose file");
    static_assert(sizeof(AUPalette)==20*16*sizeof(float));
    for(int frame=0;frame<=145;frame++){
        AUPalette p;
        if(frame==0){
            for(auto& j:p.joint)j=auIdent();
        }else{
            float t=(frame-1)/24.f;
            float motion=auSmooth((t-.65f)*2.f)*auSmooth((5.35f-t)*2.f);
            float travel=std::clamp(t-.9f,0.f,4.2f)*20.f;
            int seq=motion>.12f?3:0;
            auPersonPose(&p,s.slot,seq,t,t,travel,motion,.33f);
        }
        f.write((const char*)&p,sizeof p);
    }
    f.close();
    auasset::require(bool(f),"Incomplete pose data");
}
int main(int argc,char **argv){
    try {
        std::string command=argc>1?argv[1]:"";
        if(command=="all" || command=="list"){
            std::set<unsigned> slots;
            std::set<std::string> ids;
            for(const auto &s:roster){
                auasset::require(slots.insert(s.slot).second&&ids.insert(s.id).second,"Duplicated staged ID or slot");
                if(command=="all"){
                    m=Mesh{};buildAsset(s);
                    auto h=auasset::header(s.id,s.slot,paint(s),team(s));
                    auasset::validate(h,m);
                    summary(h);
                }else std::cout<<s.id<<" "<<s.slot<<"\n";
            }
            return 0;
        }
        if(argc<4 || argc>5 || (command!="dump"&&command!="check"&&command!="poses"))
            throw std::runtime_error("Usage: austudio list | all | poses ID file.pose | dump ID file.aumesh | check ID file.aumesh [rewrite.aumesh]");
        for(auto &s:roster)if(!std::strcmp(s.id,argv[2])){
            if(command=="poses"){poses(s,argv[3]);return 0;}
            if(command=="dump"){
                m=Mesh{};buildAsset(s);
                auto h=auasset::header(s.id,s.slot,paint(s),team(s));
                auasset::write(argv[3],h,m);summary(h);
            }else{
                auto h=auasset::load(argv[3],s.id,s.slot);
                if(argc==5)auasset::write(argv[4],h,m);
                summary(h);
            }
            return 0;
        }
        throw std::runtime_error("Unknown roster ID");
    }catch(const std::exception &e){std::cerr<<"austudio: "<<e.what()<<"\n";return 1;}
}
