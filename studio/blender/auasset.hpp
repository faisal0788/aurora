// Include after studio/world.hpp. Independent of Blender, GL and the game runtime.
// AUMESH1 stores full authoring floats, before the indexed GPU buffer is packed.
#pragma once
#include <fstream>
#include <stdexcept>
#include <cstring>
#include <cctype>
#include <limits>
namespace auasset {
struct Header {
    char magic[8],name[32];
    uint32_t slot,vertices,solids,paint,team,millimetres;
};
static_assert(sizeof(Header)==64 && sizeof(Vertex)==48 && sizeof(int)==4);
static_assert(std::numeric_limits<float>::is_iec559);
static void require(bool condition,const char *why){
    if(!condition)throw std::runtime_error(why);
}
static Header header(const char *name,unsigned slot,unsigned paint,unsigned team){
    Header h={{'A','U','M','E','S','H','1',0},{},slot,uint32_t(m.v.size()),uint32_t(m.solids.size()),paint,team,100};
    require(name && *name && std::strlen(name)<sizeof h.name,"Invalid mesh type name");
    std::strcpy(h.name,name);
    return h;
}
static void validate(const Header& h,const Mesh& mesh){
    const uint32_t little=1;
    require(*(const unsigned char*)&little==1,"AUMESH1 requires a little-endian host");
    require(!std::memcmp(h.magic,"AUMESH1",8),"Bad mesh signature");
    require(h.name[0] && std::memchr(h.name,0,sizeof h.name),"Invalid type name");
    for(const unsigned char *p=(const unsigned char*)h.name;*p;++p)
        require(std::isalnum(*p)||*p=='_', "Unsupported ID character");
    require(h.slot<65536 && h.millimetres>0 && h.millimetres<100000,"Bad slot or scene scale");
    require(h.vertices==mesh.v.size() && h.solids==mesh.solids.size(),"Unexpected array length");
    require(h.vertices>0 && h.vertices<=3000000 && h.vertices%3==0,"Invalid triangle list");
    require(h.solids<=1000000,"Invalid solid count");
    int prev=0;
    for(int last:mesh.solids){
        require(last>=prev && last%3==0 && last<=int(h.vertices),"Out-of-order solid boundaries");
        prev=last;
    }
    for(size_t i=0;i<mesh.v.size();i++){
        const Vertex &p=mesh.v[i];
        for(float v:{p.x,p.y,p.z})require(v>=-256.f && v<=255.99f,"Position outside GPU range");
        for(float v:{p.px,p.py,p.pz})require(v>=-128.f && v<=127.995f,"Pivot outside GPU range");
        require(p.material>=1 && p.material<=255 && p.material==std::floor(p.material),"Bad paint ID");
        require(p.part>=0 && p.part<=255 && p.part==std::floor(p.part),"Bad pose group");
        require(p.edge>=0 && p.edge<=1,"Edge mask outside [0,1]");
        require(p.part==mesh.v[i-i%3].part && p.material==mesh.v[i-i%3].material,"Triangle spans multiple materials or joints");
        V n{p.nx,p.ny,p.nz};
        require(std::abs(n.len()-1.)<.008,"Bad split normal");
        if(p.part==11||p.part==12)require(p.pz>.0001f,"Zero wheel radius or tread pitch");
        if(i%3==2){
            auto snap=[&](size_t k){
                const auto &a=mesh.v[i-k];
                return V{round(a.x*128),round(a.y*128),round(a.z*128)};
            };
            require((snap(2)-snap(0)).cross(snap(1)-snap(0)).len()>.001,"Collapsed triangle on packed grid");
        }
    }
}
static void write(const std::string& path,const Header& h,const Mesh& mesh){
    validate(h,mesh);
    std::ofstream f(path,std::ios::binary);
    require(bool(f),"Could not create AUMESH1");
    f.write((const char*)&h,sizeof h);
    f.write((const char*)mesh.solids.data(),4*h.solids);
    f.write((const char*)mesh.v.data(),sizeof(Vertex)*h.vertices);
    f.close();
    require(bool(f),"Incomplete AUMESH1 write");
}
// A failed import leaves the current studio mesh intact.
static Header load(const std::string& path,const char *expected,unsigned slot){
    Header h{};
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    require(bool(f),"Could not open AUMESH1");
    auto size=f.tellg();f.seekg(0);
    f.read((char*)&h,sizeof h);
    require(bool(f)&&!std::memcmp(h.magic,"AUMESH1",8),"Unsupported AUMESH1 header");
    require(expected && std::strlen(expected)<sizeof h.name &&
        !std::strncmp(h.name,expected,sizeof h.name) && h.slot==slot,"Type or mesh slot mismatch");
    require(h.vertices>0 && h.vertices<=3000000 && h.solids<=1000000,"Mesh length exceeds limit");
    require(uint64_t(size)==sizeof h+uint64_t(h.solids)*4+uint64_t(h.vertices)*sizeof(Vertex),"Wrong AUMESH1 file length");
    Mesh temp;
    temp.solids.resize(h.solids);temp.v.resize(h.vertices);
    f.read((char*)temp.solids.data(),4*h.solids);
    f.read((char*)temp.v.data(),sizeof(Vertex)*h.vertices);
    require(bool(f),"Truncated mesh");
    validate(h,temp);
    m=std::move(temp);
    return h;
}
} // namespace auasset
