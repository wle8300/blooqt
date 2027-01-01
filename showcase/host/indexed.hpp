#pragma once
#include "mesh.hpp"
#include <cstring>
#include <limits>

namespace indexed {

// Adjacent triangles in a stroke, fill or halo repeatedly share their corners.
// A direct-mapped cache costs 256 bytes. A collision can duplicate a vertex,
// but never changes the triangle order, position, color or winding.
inline bool pack(const std::vector<mesh::Vertex>& expanded,
                 std::vector<mesh::Vertex>& vertices, std::vector<quint16>& indices) {
    using V=mesh::Vertex;
    static_assert(sizeof(V)==3*sizeof(uint32_t),"Expected xy and packed RGBA");
    const size_t count=expanded.size();
    if(count<24 || count>std::numeric_limits<quint16>::max() || count%3) {
        vertices.clear();
        indices.clear();
        return false;
    }

    // Zero means unused. Store index+1 so all real entries are distinguishable.
    quint16 cache[128]={};
    vertices.resize(count);
    indices.resize(count);
    auto* dst=vertices.data();
    auto* ids=indices.data();
    size_t used=0;
    for(size_t i=0;i<count;++i) {
        const V& v=expanded[i];
        uint32_t words[3];
        std::memcpy(words,&v,sizeof(v));
        const uint32_t key=words[0]*0x9e3779b1u + words[1]*0x85ebca77u + words[2]*0xc2b2ae3du;
        auto& entry=cache[key>>25];
        if(entry && std::memcmp(&dst[entry-1],&v,sizeof(v))==0) {
            ids[i]=quint16(entry-1);
        } else {
            dst[used]=v;
            ids[i]=quint16(used);
            entry=quint16(++used);
        }
    }
    // Fall back whenever the index stream would cancel the savings.
    if(used*sizeof(V)+count*sizeof(quint16)>=count*sizeof(V)) {
        vertices.clear();
        indices.clear();
        return false;
    }
    vertices.resize(used);
    return true;
}

} // namespace indexed
