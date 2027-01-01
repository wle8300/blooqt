#pragma once
#include "mesh.hpp"
#include <limits>
#include <cstring>

// Emit shared cross-sections directly for the two moving dial primitives.
// The index stream follows mesh::solid and mesh::Stroke triangle order,
// including the transparent antialiasing fringe and the two rounded caps.
namespace direct {
struct Stream {
    quint16* dest;
    void tri(int a,int b,int c) {
        *dest++=quint16(a); *dest++=quint16(b); *dest++=quint16(c);
    }
    void quad(int a,int b,int c,int d) {
        tri(a,b,c); tri(c,d,a);
    }
    // Each pair stores the colored inner vertex then the clear outer one.
    void band(int a,int b) { quad(a,a+1,b+1,b); }
};

inline bool build(const Op& op,double dpr,mesh::Buffer& packed,std::vector<quint16>& indices) {
    using mesh::Point; using mesh::Color; using mesh::Edge; using mesh::Stroke;
    using mesh::pi; using mesh::direction; using mesh::samples; using mesh::clear;
    const auto w=op.w, h=op.h;
    if((op.kind!=2 && op.kind!=4) || !(w>0 && h>0 && dpr>0) ||
       !std::isfinite(w) || !std::isfinite(h) || !std::isfinite(dpr)) return false;
    const double px=1./dpr;
    const Point center{op.x+w*.5,op.y+h*.5};

    if(op.kind==2) {
        const int n=std::max(8,samples(.5*std::max(w,h)/px,2*pi));
        // samples() caps n at 4096, comfortably within 16-bit indexing.
        packed.resize(1+2*n);
        indices.resize(9*n);
        auto* v=packed.data();
        Stream ids{indices.data()};
        const double inset=std::min({.5*px,.5*w,.5*h});
        const Color ink(op.ink,std::min(1.,w/px)*std::min(1.,h/px));
        v[0]=ink.at(center);
        const Point delta=direction(2*pi/n);
        Point u{1,0};
        for(int i=0;i<n;++i,u=u.rotated(delta)) {
            const Point normal=w==h ? u : Point{u.x*h,u.y*w}.unit();
            const Point p=center+Point{u.x*w*.5,u.y*h*.5};
            const int from=1+2*i, to=i+1==n ? 1 : from+2;
            v[from]=ink.at(p-normal*inset);
            v[from+1]=clear(p+normal*(px-inset));
            ids.tri(0,from,to);
            ids.band(from,to);
        }
        return true;
    }

    if(op.c==0 || !std::isfinite(op.c)) return false;
    const double sweep=std::clamp(op.c,-360.,360.)*pi/180;
    const int n=samples(.5*std::max(w,h)/px,sweep);
    const Stroke stroke(packed,op.a>0 ? op.a : px,op.ink,px);
    const bool core=stroke.inner>0;
    const int cap=std::abs(op.c)<360. ? std::max(4,samples(stroke.outer/px,pi)) : 0;
    const int count=4*(n+1)+(cap ? 2*(int(core)+2*cap) : 0);
    const int elements=(core ? 18 : 12)*n + (core ? 18 : 6)*cap;
    if(count>std::numeric_limits<quint16>::max() ||
       elements>std::numeric_limits<quint16>::max()) return false;
    packed.resize(count);
    indices.resize(elements);
    auto* v=packed.data();
    Stream ids{indices.data()};
    auto pair=[&](int at,Edge e) {v[at]=e.inner; v[at+1]=e.outer;};
    const Point delta=direction(sweep/n);
    const Point capStep=cap ? direction(pi/cap) : Point{};
    int extra=4*(n+1);
    Point u=direction(op.b*pi/180);
    for(int i=0;i<=n;++i,u=u.rotated(delta)) {
        const Point p=center+Point{u.x*w*.5,u.y*h*.5};
        const Point normal=w==h ? u : Point{u.x*h,u.y*w}.unit();
        const int k=4*i;
        pair(k,stroke.edge(p,normal));
        pair(k+2,stroke.edge(p,normal*(-1)));
        if(i) {
            if(core) ids.quad(k-4,k-2,k+2,k);
            ids.band(k-4,k);
            ids.band(k-2,k+2);
        }
        if(cap && (i==0 || i==n)) {
            const int pivot=extra;
            if(core) v[extra++]=stroke.ink.at(p);
            const double sign=sweep>0 ? 1 : -1;
            const double side=i==0 ? -sign : sign;
            Point tangent=normal*side;
            int last=side>0 ? k : k+2;
            for(int j=0;j<cap;++j) {
                tangent=tangent.rotated(capStep);
                pair(extra,stroke.edge(p,tangent));
                if(core) {
                    ids.tri(pivot,last,extra);
                    ids.band(last,extra);
                } else ids.tri(last,last+1,extra+1);
                last=extra;
                extra+=2;
            }
        }
    }
    return true;
}

// At least one physical pixel keeps the solid inner color independent of
// coverage. Bound both the rail and any contained disc for 16-bit indices.
inline bool capsule(const Op& rail,double dpr) {
    return rail.kind==1 && dpr>0 && rail.w>rail.h && std::isfinite(rail.w) &&
           rail.h*dpr>=1 && rail.h*dpr<=4096 && rail.a>=rail.h*.5;
}

inline bool switchPair(const Op& rail,const Op& dot,double dpr) {
    return dot.kind==2 && capsule(rail,dpr) && dot.w==dot.h && dot.w>0 &&
           dot.x>=rail.x && dot.y>=rail.y &&
           dot.x+dot.w<=rail.x+rail.w && dot.y+dot.h<=rail.y+rail.h;
}

// Append vertices, prepend indices. An optional switch thumb already in
// the buffers must paint after the rail, while a fan step stands alone.
inline void prependCapsule(const Op& rail,double dpr,mesh::Buffer& v,
                           std::vector<quint16>& indices) {
    const int count=int(indices.size()), center=int(v.size());
    const mesh::Point mid{rail.x+rail.w*.5,rail.y+rail.h*.5};
    const mesh::Color ink(rail.ink);
    const double px=1./dpr, half=.5*px;
    v.push_back(ink.at(mid));
    auto same=[](const mesh::Vertex& a,const mesh::Vertex& b) {
        return a.x==b.x && a.y==b.y;
    };
    mesh::roundedEdges(mid,rail.w,rail.h,rail.h*.5,px,[&](mesh::Point p,mesh::Point normal) {
        const auto inner=ink.at(p-normal*half), outer=mesh::clear(p+normal*half);
        // Coincident cap endpoints would only emit zero-area triangles.
        if(int(v.size())>center+1 && same(v[v.size()-2],inner) && same(v.back(),outer)) return;
        v.push_back(inner);
        v.push_back(outer);
    });
    const int first=center+1;
    if(int(v.size())>first+2 && same(v[first],v[v.size()-2]) && same(v[first+1],v.back()))
        v.resize(v.size()-2);
    const int railCount=9*((int(v.size())-first)/2);
    indices.resize(count+railCount);
    if(count) std::memmove(indices.data()+railCount,indices.data(),count*sizeof(quint16));
    Stream ids{indices.data()};
    for(int i=first;i<int(v.size());i+=2) {
        const int next=i+2==int(v.size()) ? first : i+2;
        ids.tri(center,i,next);
        ids.band(i,next);
    }
}

inline bool buildCapsule(const Op& op,double dpr,mesh::Buffer& v,std::vector<quint16>& indices) {
    if(!capsule(op,dpr)) return false;
    v.clear();
    indices.clear();
    prependCapsule(op,dpr,v,indices);
    return true;
}

inline void buildSwitch(const Op& rail,const Op& dot,double dpr,mesh::Buffer& v,
                        std::vector<quint16>& indices) {
    if(!build(dot,dpr,v,indices)) qFatal("Invalid switch thumb");
    prependCapsule(rail,dpr,v,indices);
}
} // namespace direct
