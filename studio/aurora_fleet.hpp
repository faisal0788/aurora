// Include after studio/world.hpp. Requires the shared geometry builder.
#pragma once
#include <cstring>
#include <stdexcept>
namespace fleet {
#include "fleet_common.hpp"
#include "fleet_ground.hpp"
#include "fleet_leads.hpp"
#include "fleet_civil.hpp"
#include "fleet_sky.hpp"
#include "fleet_navy.hpp"
inline void build(const char* id) {
    m=Mesh{};
    #include "fleet_dispatch.hpp"
    else throw std::invalid_argument(id);

    // Reject bevel slivers which collapse on the indexed renderer's
    // 1/128-unit lattice. Keep triangle boundaries and any solid-end offsets.
    auto snapped=[](const Vertex &v){
        return V{round(v.x*128),round(v.y*128),round(v.z*128)};
    };
    size_t written=0,solid=0;
    for(size_t j=0;j<m.v.size();j+=3) {
        V a=snapped(m.v[j]),b=snapped(m.v[j+1]),c=snapped(m.v[j+2]);
        if((b-a).cross(c-a).len()>.01) {
            for(int k=0;k<3;++k)m.v[written++]=m.v[j+k];
        }
        while(solid<m.solids.size()&&m.solids[solid]<=int(j+3))
            m.solids[solid++]=int(written);
    }
    m.v.resize(written);
}
}
