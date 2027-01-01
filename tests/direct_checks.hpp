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

// The direct meshes may discard a triangle only if two vertices coincide.
static int checkCapsule(const mesh::Buffer& expanded,const mesh::Buffer& packed,
                        const std::vector<quint16>& ids) {
    auto same=[](const mesh::Vertex& a,const mesh::Vertex& b) {
        return !std::memcmp(&a,&b,sizeof(a));
    };
    require(ids.size()%3==0,"whole triangles");
    int skipped=0;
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
    require(k==ids.size(),"preserve exact capsule triangle order");
    return skipped;
}

static void testSwitchMesh() {
    mesh::Buffer expanded,packed;
    std::vector<quint16> ids;
    for(double scale:{1.,1.5,2.,3.}) for(double h:{1.,9.,12.,18.,49.25}) {
        Op bar{1,0xff394956,643.25,558.,68.,h,h*.5};
        require(direct::buildCapsule(bar,scale,packed,ids),"fan capsule eligible");
        expanded.clear();
        mesh::build(expanded,&bar,1,scale);
        require(checkCapsule(expanded,packed,ids)==6,"both coincident fan joins removed");
        // Exercise the same in-place color change as Shape::recolor.
        bar.ink=0xff91e5ff;
        const mesh::Color ink(bar.ink);
        for(auto& v:packed) if(v.a) { v.r=ink.r; v.g=ink.g; v.b=ink.b; }
        expanded.clear();
        mesh::build(expanded,&bar,1,scale);
        checkCapsule(expanded,packed,ids);
        bar.ink=0x8f334455;
        bar.a=h; // Clamped radius
        require(direct::buildCapsule(bar,scale,packed,ids),"translucent capsule eligible");
        expanded.clear();
        mesh::build(expanded,&bar,1,scale);
        checkCapsule(expanded,packed,ids);
    }
    for(Op op:{Op{1,0xff000000,0,0,68,.75,.375},Op{1,0xff000000,0,0,68,12,5.99},
               Op{1,0xff000000,0,0,12,12,6},Op{1,0xff000000,0,0,8,12,6},
               Op{1,0xff000000,0,0,8192,4097,4097},Op{2,0xff000000,0,0,68,12,6}})
        require(!direct::buildCapsule(op,1.,packed,ids),"unsupported capsule falls back");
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
            skipped+=checkCapsule(expanded,packed,ids);
            dot.y-=6;
            require(!direct::switchPair(rail,dot,scale),"outside circle stays separate");
            dot.y+=6; rail.a=3;
            require(!direct::switchPair(rail,dot,scale),"shallow radius stays separate");
        }
    }
    require(skipped>0,"fused switch discarded redundant joins");
}
