#pragma once

#include <QtQuick/QSGImageNode>
#include <QtQuick/QSGRendererInterface>
#include <QtGui/QImage>
#include <QtCore/QElapsedTimer>
#include <cstddef>
#include <cstring>
#include <vector>

// One command may consist of a path or viewport. Treat it as a unit when comparing,
// computing bounds and replaying. Offsets into the UTF-8 arena are not identity.
namespace tiles {
constexpr int Edge = 128; // physical pixels
struct Command { int begin, end; QRectF box; };

struct Picture {
    std::vector<Op> ops;
    std::vector<uint8_t> bytes;
    std::vector<Command> commands;
    QRectF extents;

    void assign(const Op *list, int n, const std::vector<uint8_t>& text,bool bounds=true,bool combine=false) {
        ops.assign(list,list+n);
        commands.clear();
        size_t used=0;
        extents={};
        auto keepText=[&](const Op& v) {
            if(v.offset<0 || v.length<0 || size_t(v.offset)+v.length>text.size())
                qFatal("Invalid UTF-8 span");
            used=std::max(used,size_t(v.offset)+v.length);
        };
        // Descendants can include nested clips, paths and labels. Retain
        // their text even when the native renderer requests no bounds.
        auto clipEnd=[&](int start,int length) {
            if(length<0 || length>n-start) qFatal("Invalid clip span");
            const int end=start+length;
            for(int j=start;j<end;++j)
                if(ops[j].kind==5) keepText(ops[j]);
            return end;
        };
        if(!bounds) {
            // Bounding boxes belong to the layer planner and tile renderer.
            for(int i=0;i<n;) {
                const int first=i;
                const auto& v=ops[i++];
                if(v.kind==5) {
                    keepText(v);
                } else if(v.kind==7) {
                    while(i<n && ops[i++].kind!=9) {}
                } else if(v.kind==10) i=clipEnd(i,v.length);
                commands.push_back({first,i,{}});
            }
            bytes.assign(text.begin(),text.begin()+used);
            return;
        }
        for (int i=0; i<n;) {
            const int first=i;
            const Op &v=ops[i++];
            QRectF r(v.x,v.y,v.w,v.h);
            double extra=2;
            if (v.kind==3) {
                r=QRectF(QPointF(v.x,v.y),QPointF(v.w,v.h)).normalized();
                extra+=v.a/2;
            } else if (v.kind==4) {
                extra+=v.a/2;
            } else if (v.kind==5) {
                keepText(v);
            } else if (v.kind==10) {
                i=clipEnd(i,v.length);
            } else if (v.kind==7) {
                double x0=v.x, y0=v.y, x1=v.x, y1=v.y;
                auto include=[&](double x, double y){
                    x0=std::min(x0,x); y0=std::min(y0,y);
                    x1=std::max(x1,x); y1=std::max(y1,y);
                };
                for(int j=first;j<n;++j) {
                    const Op &part=ops[j];
                    if(part.kind==9){ extra+=part.a/2; i=j+1; break; }
                    include(part.w,part.h); include(part.a,part.b); include(part.c,part.d);
                }
                r=QRectF(x0,y0,x1-x0,y1-y0);
            }
            const auto box=r.adjusted(-extra,-extra,extra,extra);
            if(combine) extents=extents.united(box);
            else commands.push_back({first,i,box});
        }
        bytes.assign(text.begin(),text.begin()+used);
    }

    bool same(size_t i, const Picture& old, size_t j) const {
        auto a=commands[i], b=old.commands[j];
        if (a.end-a.begin != b.end-b.begin) return false;
        const Op &x=ops[a.begin], &y=old.ops[b.begin];
        if (x.kind!=5 && x.kind!=10)
            return std::memcmp(&x,&y,sizeof(Op)*(a.end-a.begin))==0;
        // Equal-size edits within a viewport need not change any Op.
        for(int k=a.begin,l=b.begin;k<a.end;++k,++l) {
            const auto& p=ops[k];
            const auto& q=old.ops[l];
            if(p.kind!=5) {
                if(std::memcmp(&p,&q,sizeof(Op))) return false;
            } else if(std::memcmp(&p,&q,offsetof(Op,offset)) || p.length!=q.length ||
                      (p.length && std::memcmp(bytes.data()+p.offset,old.bytes.data()+q.offset,p.length)))
                return false;
        }
        return true;
    }
};

struct Stats {
    quint64 serial=0;
    int total=0, changed=0, commands=0, painted=0;
    qint64 bytes=0, potential=0, ns=0;
    bool native=false;
    qint64 vertexBytes=0;
    int labels=0, tintHits=0;
};

class Raster {
    Picture old, now;
    GlowCache glows{16*1024*1024};
    std::vector<Op> replay;
    qreal scale=0;
    QSizeF logical;
    int cols=0;
public:
    QImage image;
    std::vector<QRect> rectangles;
    std::vector<int> dirty;
    Stats stats;

    void sync(QSizeF size, qreal dpr, const Op* ops, int n,
              const std::vector<uint8_t>& bytes, bool force=false) {
        QElapsedTimer timer; timer.start();
        const QSize pixels(qCeil(size.width()*dpr),qCeil(size.height()*dpr));
        const bool resize=logical!=size || dpr!=scale || image.size()!=pixels;
        if(resize) {
            logical=size; scale=dpr; cols=(pixels.width()+Edge-1)/Edge;
            image=QImage(pixels,QImage::Format_ARGB32_Premultiplied);
            if(image.isNull()) qFatal("Cannot allocate frame buffer");
            rectangles.clear();
            for(int y=0;y<pixels.height();y+=Edge)
                for(int x=0;x<pixels.width();x+=Edge)
                    rectangles.push_back(QRect(x,y,Edge,Edge).intersected(image.rect()));
        }
        now.assign(ops,n,bytes);
        const bool full=resize || force;
        std::vector<uint8_t> touched(rectangles.size(),full);
        auto pixelsFor=[&](QRectF r) {
            return QRectF(r.x()*scale,r.y()*scale,r.width()*scale,r.height()*scale).toAlignedRect().intersected(image.rect());
        };
        auto mark=[&](QRectF r) {
            auto px=pixelsFor(r);
            if(px.isEmpty()) return;
            for(int y=px.top()/Edge;y<=px.bottom()/Edge;++y)
                for(int x=px.left()/Edge;x<=px.right()/Edge;++x) touched[y*cols+x]=1;
        };
        if(!full) {
            // Re-align after insertions and deletions, even if a second
            // control changes later. A bounded search keeps diff time linear.
            const auto nNow=now.commands.size(), nOld=old.commands.size();
            size_t i=0, j=0;
            while(i<nNow && j<nOld) {
                if(now.same(i,old,j)){ ++i; ++j; continue; }
                size_t add=1, remove=1;
                for(size_t delta=1; delta<=32; ++delta) {
                    if(i+delta<nNow && now.same(i+delta,old,j)){ add=delta; remove=0; break; }
                    if(j+delta<nOld && now.same(i,old,j+delta)){ add=0; remove=delta; break; }
                    if(i+delta<nNow && j+delta<nOld && now.same(i+delta,old,j+delta)) break;
                }
                // Include both old and new geometry. Changing a sweep can
                // affect antialiasing even at the start of an arc.
                for(size_t k=0;k<add;++k) mark(now.commands[i++].box);
                for(size_t k=0;k<remove;++k) mark(old.commands[j++].box);
            }
            while(i<nNow) mark(now.commands[i++].box);
            while(j<nOld) mark(old.commands[j++].box);
        }
        dirty.clear();
        stats={stats.serial+1,int(rectangles.size()),0,n,0,0,image.sizeInBytes(),0};
        for(size_t i=0;i<touched.size();++i) {
            if(!touched[i]) continue;
            dirty.push_back(int(i));
            stats.bytes+=qint64(rectangles[i].width())*rectangles[i].height()*4;
        }
        stats.changed=int(dirty.size());
        if(!dirty.empty()) {
            // Rectangular clips use the same Qt stroker as a full repaint.
            // A compound clip can select another rasterizer for thin strokes.
            QPainter p(&image);
            for(int start:dirty) {
                if(!touched[start]) continue;
                // Extend each horizontal run down as far as possible. An
                // unrelated control must not split a large path into bands.
                int span=1;
                while(start%cols+span<cols && touched[start+span]) ++span;
                int row=start;
                for(;;) {
                    std::fill_n(touched.begin()+row,span,0);
                    const int next=row+cols;
                    if(next>=int(touched.size()) ||
                       std::find(touched.begin()+next,touched.begin()+next+span,0)!=touched.begin()+next+span)
                        break;
                    row=next;
                }
                const QRect clip=rectangles[start].united(rectangles[row+span-1]);
                replay.clear();
                for(const auto& cmd:now.commands) {
                    if(full || clip.intersects(pixelsFor(cmd.box)))
                        replay.insert(replay.end(),ops+cmd.begin,ops+cmd.end);
                }
                stats.painted+=int(replay.size());
                p.resetTransform();
                p.setClipRect(clip);
                p.setCompositionMode(QPainter::CompositionMode_Source);
                p.fillRect(clip,Qt::transparent);
                p.setCompositionMode(QPainter::CompositionMode_SourceOver);
                p.scale(dpr,dpr);
                paintFrame(p,replay.data(),int(replay.size()),reinterpret_cast<const char*>(bytes.data()),int(bytes.size()),&glows);
            }
        }
        std::swap(old,now);
        stats.ns=timer.nsecsElapsed();
    }
};

// Owned by Qt's render thread. Retain image nodes between frames, upload only
// damage and let Qt batch atlas-eligible opaque tiles on the active RHI.
class Scene final : public QSGNode {
    Raster cache;
    std::vector<QSGImageNode*> nodes;
    QSizeF lastSize;
    qreal lastDpr=0;
public:
    Stats sync(QQuickWindow* window, QSizeF size, const Op *ops, int count,
               const std::vector<uint8_t>& bytes, bool force) {
        const qreal dpr=window->effectiveDevicePixelRatio();
        if(lastSize!=size || lastDpr!=dpr) {
            for(auto* node:nodes){ removeChildNode(node); delete node; }
            nodes.clear(); lastSize=size; lastDpr=dpr;
        }
        cache.sync(size,dpr,ops,count,bytes,force);
        const bool opaque=count && ops[0].kind==1 && ops[0].a==0 && ops[0].x==0 && ops[0].y==0 &&
            ops[0].w>=size.width() && ops[0].h>=size.height() && (ops[0].ink>>24)==255;
        QQuickWindow::CreateTextureOptions options=QQuickWindow::TextureCanUseAtlas;
        if(opaque) options|=QQuickWindow::TextureIsOpaque;
        const bool fresh=nodes.empty();
        if(fresh) nodes.resize(cache.rectangles.size());
        for(int index:cache.dirty) {
            const auto& r=cache.rectangles[index];
            QSGTexture* texture=window->createTextureFromImage(cache.image.copy(r),options);
            if(!texture) qFatal("Qt could not create a scene graph texture");
            auto*& node=nodes[index];
            if(!node) {
                node=window->createImageNode();
                node->setOwnsTexture(true);
                node->setFiltering(QSGTexture::Nearest);
                node->setTexture(texture);
                node->setRect(QRectF(r.x()/dpr,r.y()/dpr,r.width()/dpr,r.height()/dpr));
                appendChildNode(node);
            } else {
                node->setTexture(texture);
            }
        }
        return cache.stats;
    }
};
} // namespace tiles
