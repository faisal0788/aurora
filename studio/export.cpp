// Native 64-bit asset compiler. The game loads a compact, indexed GPU buffer.
#include "library.hpp"
#include <filesystem>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include <set>
#include <unordered_map>
#include <cstring>
struct Packed {
    int16_t p[3];int8_t n[3];uint8_t mat,edge,part;int16_t pivot[3];int16_t pad;
    bool operator==(const Packed& p) const{return !memcmp(this,&p,sizeof p);}
};
struct Hash {
    size_t operator()(const Packed& p)const{
        uint32_t a[3];memcpy(a,&p,12);
        return (a[0]*0x85ebca6bu)^(a[1]*0xc2b2ae35u)^(a[2]*0x9e3779b1u);
    }
};
static_assert(sizeof(Packed)==20);
#include "cargo.hpp"
#include "workshops.hpp"
#include "fixtures.hpp"
int main(int argc,char **argv){
    const Asset *bySlot[AU_SLOT_COUNT]={};
    std::set<std::string> ids;
    for(const auto& a:roster){
        auasset::require(a.slot>=84&&a.slot<AU_SLOT_COUNT&&!bySlot[a.slot],"Bad or duplicate slot");
        auasset::require(ids.insert(a.id).second,"Duplicate ID");
        bySlot[a.slot]=&a;
    }
    unsigned edits=0;
    vector<Packed> points;vector<uint32_t> indexes;
    uint32_t header[AU_TABLE_WORDS]={};
    float bounds[AU_SLOT_COUNT][3]={};
    for(int i=0;i<AU_SLOT_COUNT;i++){
        m=Mesh();
        if(i<8)build(i);
        else if(i<20)transport(i);
        else if(i<26)sky(i);
        else if(i<30)ship(i);
        else if(i<43)person(i);
        else if(i<46)animal(i);
        else if(i<50)continue;
        else if(i<80)site(i);
        else if(i<84)tree(i);
        else if(const auto *a=bySlot[i]){
            auto path=std::filesystem::path(argc>1?argv[1]:"")/(std::string(a->id)+".aumesh");
            if(argc>1&&std::filesystem::exists(path)){
                auasset::load(path.string(),a->id,i);
                edits++;
            }else buildAsset(*a);
            auasset::require(!m.v.empty()&&m.v.size()%3==0,"Incomplete model");
        }else continue;
        // A temporary load rides in the bed, separate from editable bodywork.
        if(i==107||i==93)appendCargo(i==107);
        if(i==92||i==102||i==103)appendStands();
        if(i==301||i==324||i==342)appendWorkshop(i);
        if(i==170||i==171||i==172||i==173)appendGear(i);
        if(i==302||i==325)appendHoist(i==302);
        header[2+2*i]=indexes.size();
        unordered_map<Packed,unsigned,Hash> used;
        auto& extent=bounds[i];
        for(Vertex v:m.v){
            extent[0]=std::max<float>(extent[0],std::hypot(v.x,v.y));
            extent[1]=std::min<float>(extent[1],v.z);
            extent[2]=std::max<float>(extent[2],v.z);
            Packed p={{int16_t(round(v.x*128)),int16_t(round(v.y*128)),int16_t(round(v.z*128))},
             {int8_t(round(v.nx*127)),int8_t(round(v.ny*127)),int8_t(round(v.nz*127))},
             uint8_t(v.material),uint8_t(v.edge*255),uint8_t(v.part),{int16_t(round(v.px*256)),int16_t(round(v.py*256)),int16_t(round(v.pz*256))},0};
            auto it=used.emplace(p,points.size());
            if(it.second)points.push_back(p);
            indexes.push_back(it.first->second);
        }
        header[3+2*i]=m.v.size();
    }
    auasset::require(points.size()<=16000000&&indexes.size()<=32000000,"Renderer buffer capacity exceeded");
    fprintf(stderr,"[Aurora] %zu named slots, %u Blender imports\n",ids.size(),edits);
    header[0]=points.size();header[1]=indexes.size();
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    fwrite("AURORA04",1,8,stdout);
    fwrite(header,1,sizeof header,stdout);
    fwrite(bounds,1,sizeof bounds,stdout);
    fwrite(points.data(),sizeof(Packed),points.size(),stdout);
    fwrite(indexes.data(),sizeof(uint32_t),indexes.size(),stdout);
    fprintf(stderr,"[Aurora] %u packed vertices / %u triangles\n",header[0],header[1]/3);
}
