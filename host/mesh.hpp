#pragma once
#include <QtQuick/QSGGeometry>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <vector>

// One retained mesh per drawing command. All positions are in item coordinates.
// Vertex RGB is premultiplied, including the zero-alpha antialiasing boundary.
namespace mesh {
using Vertex = QSGGeometry::ColoredPoint2D;
using Buffer = std::vector<Vertex>;
constexpr double pi = 3.14159265358979323846;

struct Point {
    double x,y;
    Point operator+(Point b) const { return {x+b.x,y+b.y}; }
    Point operator-(Point b) const { return {x-b.x,y-b.y}; }
    Point operator*(double k) const { return {x*k,y*k}; }
    Point perp() const { return {-y,x}; }
    double dot(Point b) const { return x*b.x+y*b.y; }
    double cross(Point b) const { return x*b.y-y*b.x; }
    double length2() const { return dot(*this); }
    Point unit() const {
        double l=length2();
        return l>1e-18 ? *this*(1/std::sqrt(l)) : Point{0,0};
    }
    Point rotated(Point step) const {
        return {x*step.x-y*step.y,y*step.x+x*step.y};
    }
};

struct Color {
    uint8_t r,g,b,a;
    explicit Color(uint32_t ink,double opacity=1) {
        a=uint8_t((ink>>24)*std::clamp(opacity,0.,1.)+.5);
        auto channel=[&](int shift){ return uint8_t((((ink>>shift)&255)*a+127)/255); };
        r=channel(16); g=channel(8); b=channel(0);
    }
    Vertex at(Point p) const { return {float(p.x),float(p.y),r,g,b,a}; }
};
inline Vertex clear(Point p) { return {float(p.x),float(p.y),0,0,0,0}; }
inline void tri(Buffer& out,Vertex a,Vertex b,Vertex c) {
    out.push_back(a); out.push_back(b); out.push_back(c);
}
inline void quad(Buffer& out,Vertex a,Vertex b,Vertex c,Vertex d) {
    tri(out,a,b,c); tri(out,c,d,a);
}

// Bound chord error in device pixels. Only compute trigonometric functions
// once per run, then rotate unit vectors incrementally.
inline int samples(double radiusPx,double radians) {
    return std::clamp(int(std::ceil(std::abs(radians)*
                         std::sqrt(std::clamp(radiusPx,1.,1048576.)/0.8))),1,4096);
}
inline Point direction(double angle) { return {std::cos(angle),std::sin(angle)}; }

struct Edge { Vertex inner,outer; };
inline void band(Buffer& out,Edge from,Edge to) {
    quad(out,from.inner,from.outer,to.outer,to.inner);
}

inline bool alignedBox(const Op& op,double px) {
    auto aligned=[px](double v) { return std::abs(v/px-std::round(v/px))<1e-5; };
    return aligned(op.x) && aligned(op.y) && aligned(op.w) && aligned(op.h);
}

// The expanded and directly indexed renderers sample the exact same outline.
template<class Emit>
inline void roundedEdges(Point center,double w,double h,double r,double px,Emit edge) {
    const double half=.5*px;
    constexpr Point corners[]={{1,1},{-1,1},{-1,-1},{1,-1}};
    const int n=std::max(2,samples(r/px,pi/2));
    auto delta=direction(pi/(2*n));
    Point start{1,0};
    for(auto side:corners) {
        Point c=center+Point{side.x*(w*.5-r),side.y*(h*.5-r)};
        if(r<half) {
            edge(center+Point{side.x*w*.5,side.y*h*.5},side);
        } else {
            Point u=start;
            for(int i=0;i<=n;++i,u=u.rotated(delta)) edge(c+u*r,u);
        }
        start=start.perp();
    }
}

// A filled convex shape with a smooth, one-physical-pixel boundary.
inline void solid(Buffer& out,const Op& op,double px) {
    const double w=op.w, h=op.h;
    if(w<=0 || h<=0) return;
    const double r=std::clamp(op.a,0.,std::min(w,h)*.5);
    const bool ellipse=op.kind==2;
    const Point center{op.x+w*.5,op.y+h*.5};
    const double half=.5*px;
    const double inset=std::min({half,.5*w,.5*h});
    const Color ink(op.ink,std::min(1.,w/px)*std::min(1.,h/px));
    if(!ellipse && r==0) {
        if(alignedBox(op,px)) {
            quad(out,ink.at({op.x,op.y}),ink.at({op.x+w,op.y}),
                 ink.at({op.x+w,op.y+h}),ink.at({op.x,op.y+h}));
            return;
        }
    }
    Edge first{},prev{};
    bool started=false;
    auto next=[&](Edge edge) {
        if(started) {
            tri(out,ink.at(center),prev.inner,edge.inner);
            band(out,prev,edge);
        } else { first=edge; started=true; }
        prev=edge;
    };
    auto edge=[&](Point p,Point normal) {
        next({ink.at(p-normal*inset),clear(p+normal*(px-inset))});
    };
    if(ellipse) {
        const int n=std::max(8,samples(.5*std::max(w,h)/px,2*pi));
        auto delta=direction(2*pi/n);
        Point u{1,0};
        for(int i=0;i<n;++i,u=u.rotated(delta)) {
            Point norm = w==h ? u : Point{u.x*h,u.y*w}.unit();
            edge(center+Point{u.x*w*.5,u.y*h*.5},norm);
        }
    } else {
        roundedEdges(center,w,h,r,px,edge);
    }
    next(first);
}

inline void gradient(Buffer& out,const Op& op,double px) {
    if(op.w<=0 || op.h<=0) return;
    const Point c{op.x+op.w*.5,op.y+op.h*.5};
    const Color dim(op.ink,.4), ink(op.ink);
    const int n=std::max(12,samples(.5*std::max(op.w,op.h)/px,2*pi));
    auto step=direction(2*pi/n);
    Point u{1,0};
    Vertex a{},b{},d{};
    for(int i=0;i<=n;++i,u=u.rotated(step)) {
        const Point p{op.w*.5*u.x,op.h*.5*u.y};
        Vertex x=dim.at(c+p*.68), y=ink.at(c+p*.87), z=clear(c+p);
        if(i) {
            tri(out,clear(c),a,x);
            quad(out,a,b,y,x);
            quad(out,b,d,z,y);
        }
        a=x; b=y; d=z;
    }
}

// Cross sections of a stroke share their end vertices. At tight bends
// the outside edge sweeps a round join as the inside pivots in place.
struct Stroke {
    Buffer& out;
    double px,inner,outer;
    Color ink;
    Edge prevA{},prevB{};
    Stroke(Buffer& v,double width,uint32_t argb,double pixel)
        :out(v),px(pixel),inner(std::max(0.,(width-px)*.5)),outer(inner+px),
         ink(argb,width/px) {}
    Edge edge(Point p,Point normal) const {
        return {ink.at(p+normal*inner),clear(p+normal*outer)};
    }
    void section(Point p,Point a,Point b,bool first=false) {
        const auto left=edge(p,a),right=edge(p,b);
        if(!first) {
            if(inner>0) quad(out,prevA.inner,prevB.inner,right.inner,left.inner);
            band(out,prevA,left);
            band(out,prevB,right);
        }
        prevA=left; prevB=right;
    }
    void cap(Point p,Point start,double sweep=pi) const {
        int n=std::max(4,samples(outer/px,sweep));
        Point step=direction(sweep/n);
        auto prev=edge(p,start);
        for(int i=0;i<n;++i) {
            start=start.rotated(step);
            auto e=edge(p,start);
            if(inner>0) {
                tri(out,ink.at(p),prev.inner,e.inner);
                band(out,prev,e);
            } else {
                // Both inner vertices coincide at p. The second triangle
                // of this band has zero area on hairlines.
                tri(out,prev.inner,prev.outer,e.outer);
            }
            prev=e;
        }
    }
    void segment(Point p,Point q) {
        auto normal=(q-p).perp().unit();
        if(normal.length2()<.5) { cap(p,{1,0},pi*2); return; }
        section(p,normal,normal*(-1),true);
        section(q,normal,normal*(-1));
        cap(p,normal); cap(q,normal*(-1));
    }
    void arc(const Op& op) {
        if(op.w<=0 || op.h<=0 || op.c==0) return;
        const auto sweep=std::clamp(op.c,-360.,360.)*pi/180;
        const int n=std::max(1,samples(.5*std::max(op.w,op.h)/px,sweep));
        const Point c{op.x+op.w*.5,op.y+op.h*.5},delta=direction(sweep/n);
        Point u=direction(op.b*pi/180);
        for(int i=0;i<=n;++i,u=u.rotated(delta)) {
            Point p=c+Point{u.x*op.w*.5,u.y*op.h*.5};
            Point normal=op.w==op.h ? u : Point{u.x*op.h,u.y*op.w}.unit();
            section(p,normal,normal*(-1),i==0);
            if((i==0 || i==n) && std::abs(op.c)<360.) {
                double sign=sweep>0 ? 1 : -1;
                cap(p,normal*(i==0 ? -sign : sign));
            }
        }
    }
    void line(const std::vector<Point>& points) {
        if(points.size()<2) return;
        auto n=(points[1]-points[0]).perp().unit();
        cap(points.front(),n);
        section(points.front(),n,n*(-1),true);
        for(size_t i=1;i+1<points.size();++i) {
            const Point p=points[i], m=(points[i+1]-p).perp().unit();
            const double cosine=n.dot(m);
            auto bisector=(n+m)*(1/std::max(.4,1+cosine));
            if(cosine>.94) section(p,bisector,bisector*(-1));
            else {
                const auto sweep=std::atan2(n.cross(m),cosine);
                int count=std::max(2,samples(outer/px,sweep));
                auto step=direction(sweep/count);
                for(int k=0;k<=count;++k,n=n.rotated(step)) {
                    if(sweep>0) section(p,bisector,n*(-1));
                    else section(p,n,bisector*(-1));
                }
            }
            n=m;
        }
        section(points.back(),n,n*(-1));
        cap(points.back(),n*(-1));
    }
};

// Flat cubic segments (such as consecutive samples in a sparkline) cost
// one span. Subdivide only where control points depart from the chord.
inline void cubic(std::vector<Point>& path,Point a,Point b,Point c,Point d,
                  double tolerance2,int depth=0) {
    const Point chord=d-a;
    const double length2=chord.length2();
    auto distance2=[&](Point v) {
        v=v-a;
        const double t=length2>1e-18 ? std::clamp(v.dot(chord)/length2,0.,1.) : 0.;
        return (v-chord*t).length2();
    };
    if(depth>=12 || (distance2(b)<=tolerance2 && distance2(c)<=tolerance2)) {
        if((path.back()-d).length2()>1e-14) path.push_back(d);
        return;
    }
    const Point ab=(a+b)*.5, bc=(b+c)*.5, cd=(c+d)*.5;
    const Point left=(ab+bc)*.5, right=(bc+cd)*.5, mid=(left+right)*.5;
    cubic(path,a,ab,left,mid,tolerance2,depth+1);
    cubic(path,mid,right,cd,d,tolerance2,depth+1);
}

// Filled icon contours can be concave. Clip ears of the inside contour
// so the blade and its antialiased boundary never share covered pixels.
inline void polygon(Buffer& out,std::vector<Point>& path,Color color,double px) {
    if(path.size()>1 && (path.front()-path.back()).length2()<1e-12) path.pop_back();
    const size_t n=path.size();
    if(n<3) return;
    double area=0;
    for(size_t i=0;i<n;++i) area+=path[i].cross(path[(i+1)%n]);
    if(area<0) std::reverse(path.begin(),path.end());
    auto normal=[&](size_t i){ return (path[(i+1)%n]-path[i]).perp().unit(); };
    std::vector<Edge> boundary;
    boundary.reserve(n);
    Point previous=normal(n-1);
    for(size_t i=0;i<n;++i) {
        Point current=normal(i);
        Point offset=(previous+current)*(.5*px/std::max(.4,1+previous.dot(current)));
        boundary.push_back({color.at(path[i]+offset),clear(path[i]-offset)});
        previous=current;
    }
    for(size_t i=0;i<n;++i) band(out,boundary[i],boundary[(i+1)%n]);
    std::vector<size_t> remaining(n);
    std::iota(remaining.begin(),remaining.end(),0);
    auto point=[&](size_t i) {
        auto p=boundary[i].inner;
        return Point{p.x,p.y};
    };
    auto left=[&](size_t i,size_t j,size_t k) {
        return (point(j)-point(i)).cross(point(k)-point(i));
    };
    while(remaining.size()>=3) {
        bool removed=false;
        const size_t count=remaining.size();
        for(size_t i=0;i<count;++i) {
            const size_t a=remaining[(i+count-1)%count], b=remaining[i], c=remaining[(i+1)%count];
            if(left(a,b,c)<0) continue;
            bool occupied=false;
            for(auto k:remaining) {
                if(k!=a && k!=b && k!=c &&
                   left(a,b,k)>0 && left(b,c,k)>0 && left(c,a,k)>0) {
                    occupied=true;
                    break;
                }
            }
            if(occupied) continue;
            tri(out,boundary[a].inner,boundary[b].inner,boundary[c].inner);
            remaining.erase(remaining.begin()+i);
            removed=true;
            break;
        }
        if(!removed) break;
    }
}

inline void build(Buffer& out,const Op* ops,int count,qreal dpr) {
    if(!ops || count<=0 || !(dpr>0)) return;
    const double px=1./dpr;
    const auto& op=ops[0];
    switch(op.kind) {
    case 1:
    case 2:
        solid(out,op,px);
        break;
    case 3:
        Stroke(out,op.a>0 ? op.a : px,op.ink,px).segment({op.x,op.y},{op.w,op.h});
        break;
    case 4:
        Stroke(out,op.a>0 ? op.a : px,op.ink,px).arc(op);
        break;
    case 6:
        gradient(out,op,px);
        break;
    case 7: {
        if(count<2 || ops[count-1].kind!=9) return;
        const auto& end=ops[count-1];
        std::vector<Point> path;
        path.reserve(std::max(24,count));
        path.push_back({op.x,op.y});
        for(int i=0;i<count-1;++i) {
            const auto& part=ops[i];
            cubic(path,path.back(),{part.w,part.h},{part.a,part.b},{part.c,part.d},.0144*px*px);
        }
        if(end.a>0) Stroke(out,end.a,end.ink,px).line(path);
        else polygon(out,path,Color(end.ink),px);
        break;
    }
    default:
        break; // Text uses the scene graph's glyph rendering path.
    }
}
} // namespace mesh
