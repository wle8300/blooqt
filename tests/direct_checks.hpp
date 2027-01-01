#pragma once
#include <cstring>

static void testDirect() {
    mesh::Buffer expanded,packed;
    std::vector<quint16> ids;
    auto check=[&](Op op,double scale) {
        expanded.clear();
        mesh::build(expanded,&op,1,scale);
        require(direct::build(op,scale,packed,ids),"direct mesh accepted");
        require(ids.size()==expanded.size(),"same number of triangles");
        require(packed.size()*sizeof(mesh::Vertex)+ids.size()*sizeof(quint16) <
                expanded.size()*sizeof(mesh::Vertex),"direct mesh reduces vertex payload");
        for(size_t i=0;i<ids.size();++i) {
            require(ids[i]<packed.size() &&
                    std::memcmp(&packed[ids[i]],&expanded[i],sizeof(mesh::Vertex))==0,
                    "direct indexed vertex matches reference byte for byte");
        }
    };
    for(double scale:{1.,1.5,2.}) {
        for(double w:{.25,1.,11.75,23.,320.}) {
            for(double h:{w,w*1.6}) {
                check({2,0x29ff6600,-13.75,19.125,w,h},scale);
                for(double width:{0.,.25,1.,5.5})
                    for(double sweep:{-360.,-251.5,-.0001,.125,89.,252.,359.9,360.,430.})
                        check({4,0xbf259eff,-5.25,3.5,w,h,width,144.,sweep},scale);
            }
        }
    }
    for(Op op:{Op{1,0xff000000,0,0,1,1},Op{2,0xff000000,0,0,-1,1},
               Op{4,0xff000000,0,0,10,10,1.,144.,0.},
               Op{4,0xff000000,0,0,1e7,1e7,5.,144.,360.}})
        require(!direct::build(op,1.,packed,ids),"unsupported or excessive mesh falls back");
}

// Expand the fused indices and compare both painted shapes in draw order.
// A triangle can disappear only if two vertices actually coincide.
static void testSwitchMesh() {
    auto same=[](const mesh::Vertex& a,const mesh::Vertex& b) {
        return !std::memcmp(&a,&b,sizeof(a));
    };
    mesh::Buffer expanded,packed;
    std::vector<quint16> ids;
    int skipped=0;
    for(double scale:{1.,1.5,2.,3.}) for(double h:{26.,32.,49.25}) {
        for(double t:{0.,.15,.5,.85,1.}) {
            Op rail{1,0xff91e5ff,880.25,33.,h*1.85,h,h*.5};
            Op dot{2,0xff122331,rail.x+4.+t*(rail.w-h),rail.y+4.,h-8,h-8};
            require(direct::switchPair(rail,dot,scale),"fused switch eligible");
            direct::buildSwitch(rail,dot,scale,packed,ids);
            expanded.clear();
            mesh::build(expanded,&rail,1,scale);
            mesh::build(expanded,&dot,1,scale);
            size_t k=0;
            for(size_t j=0;j<expanded.size();j+=3) {
                if(k<ids.size() && same(expanded[j],packed.at(ids[k])) &&
                   same(expanded[j+1],packed.at(ids[k+1])) &&
                   same(expanded[j+2],packed.at(ids[k+2]))) {
                    k+=3;
                } else {
                    require(same(expanded[j],expanded[j+1]) || same(expanded[j],expanded[j+2]) ||
                            same(expanded[j+1],expanded[j+2]),"only zero-area joins removed");
                    ++skipped;
                }
            }
            require(k==ids.size(),"preserve exact switch triangle order");
            dot.y-=6;
            require(!direct::switchPair(rail,dot,scale),"outside circle stays separate");
            dot.y+=6; rail.a=3;
            require(!direct::switchPair(rail,dot,scale),"shallow radius stays separate");
        }
    }
    require(skipped>0,"fused switch discarded redundant joins");
}
