#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Keep dense Blood regions intact. Use spare textures only for small
// clusters of curves that would otherwise be tessellated draws every frame.
namespace gpu {
enum class Pass { Direct, Dense, Compact };
struct Interval { int start,end; Pass pass; };

struct LayerPlan {
    static constexpr int Limit=8;
    static constexpr int DenseMinimum=64;
    static constexpr int CompactPixels=256;
    int prefix=0;
    std::vector<Interval> ranges;

    void reset(int n) { prefix=n; ranges.clear(); }

    // 'spans' comes from ui_layers. Validate it before indexing any records.
    bool build(const Op* ops,int n,const int32_t* spans,int regions,qreal scale,const QSizeF& size) {
        reset(n);
        if(regions<0 || regions>Limit || !(scale>0)) return false;
        int cursor=0;
        for(int i=0;i<regions;++i) {
            const int a=spans[2*i], b=spans[2*i+1];
            if(a<cursor || b<=a || b>n) return false;
            cursor=b;
        }
        // A dense region can start inside a viewport, and compact icons can
        // sit across its edge. Keep clipped frames in the main scene so that
        // the enclosing scissor always owns every descendant.
        for(int i=0;i<n;++i) if(ops[i].kind==10) return true;
        cursor=0;
        int spare=Limit-regions;
        auto retain=[&](int a,int b,Pass pass) {
            if(ranges.empty()) prefix=a;
            else if(cursor<a) ranges.push_back({cursor,a,Pass::Direct});
            ranges.push_back({a,b,pass});
            cursor=b;
        };
        for(int i=0;i<=regions;++i) {
            const int stop=i==regions ? n : spans[i*2];
            for(int j=cursor;j<stop && spare;) {
                const int a=j;
                if(ops[j].kind==7) {
                    // A group of complete cubic contours forms one icon.
                    int paths=0;
                    do {
                        ++j;
                        while(j<stop && ops[j].kind==8) ++j;
                        if(j==stop || ops[j].kind!=9) { reset(n); return false; }
                        ++j; ++paths;
                    } while(j<stop && ops[j].kind==7);
                    if(paths<3) continue;
                } else if(ops[j].kind==2 && stop-j>=3 &&
                          ops[j+1].kind==2 && ops[j+2].kind==3) {
                    // Circular keys have two fills and one or two strokes.
                    j+=3;
                    if(j<stop && ops[j].kind==3) ++j;
                } else { ++j; continue; }
                if(!small(ops+a,j-a,scale,size)) continue;
                retain(a,j,Pass::Compact);
                --spare;
            }
            if(i<regions) retain(stop,spans[2*i+1],Pass::Dense);
        }
        if(!ranges.empty() && cursor<n) ranges.push_back({cursor,n,Pass::Direct});
        return true;
    }
private:
    static bool small(const Op* ops,int n,qreal scale,const QSizeF& size) {
        // Bound control points as well as endpoints. Account for the same
        // stroke/fringe padding and pixel rounding as the layer allocator.
        double l=ops->x, r=l, t=ops->y, b=t, stroke=0;
        auto point=[&](double x,double y) {
            l=std::min(l,x); r=std::max(r,x); t=std::min(t,y); b=std::max(b,y);
        };
        for(int i=0;i<n;++i) {
            const Op& o=ops[i];
            if(o.kind!=8 && o.kind!=9) point(o.x,o.y);
            if(o.kind==2) point(o.x+o.w,o.y+o.h);
            else if(o.kind!=9) point(o.w,o.h);
            if(o.kind==7 || o.kind==8) { point(o.a,o.b); point(o.c,o.d); }
            if(o.kind==3 || o.kind==9) stroke=std::max(stroke,o.a);
        }
        const auto pad=2+stroke*.5;
        return l>=0 && t>=0 && r<=size.width() && b<=size.height() &&
               (r-l+2*pad)*scale+2<=CompactPixels && (b-t+2*pad)*scale+2<=CompactPixels;
    }
};
} // namespace gpu
