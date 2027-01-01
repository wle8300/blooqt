#pragma once
#include <QtQuick/QSGGeometryNode>
#include <QtQuick/QSGVertexColorMaterial>
#include <QtQuick/QSGTextNode>
#include <QtQuick/QSGSimpleRectNode>
#include <QtGui/QGlyphRun>
#include <QtQuick/QSGClipNode>
#include <QtGui/QTextLayout>
#include "indexed.hpp"
#include "direct.hpp"

// This path never constructs a QImage or a painter. Qt owns the graphics
// pipeline, vertex buffers and distance-field glyph atlas on the render thread.
namespace gpu {

class Shape final : public QSGGeometryNode {
    int capacity=0, indexCapacity=0;
public:
    Shape() {
        auto *g=new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(),0);
        g->setDrawingMode(QSGGeometry::DrawTriangles);
        g->setVertexDataPattern(QSGGeometry::DynamicPattern);
        g->setIndexDataPattern(QSGGeometry::DynamicPattern);
        setGeometry(g);
        setFlag(OwnsGeometry);
        setMaterial(new QSGVertexColorMaterial);
        setFlag(OwnsMaterial);
    }
    // Solid fills have just two coverage values, the premultiplied inner
    // color and a transparent fringe. Reuse positions and the index buffer.
    bool recolor(const Op& before,const Op& after,qint64& bytes) {
        if(after.kind!=1 || before.kind!=1 || (before.ink>>24)!=255 ||
           (after.ink>>24)!=255 || after.w<1 || after.h<1 ||
           std::memcmp(&before.x,&after.x,offsetof(Op,offset)-offsetof(Op,x))) return false;
        auto* g=geometry();
        auto* v=g->vertexDataAsColoredPoint2D();
        const mesh::Color ink(after.ink);
        for(int i=0;i<g->vertexCount();++i) {
            if(v[i].a) { v[i].r=ink.r; v[i].g=ink.g; v[i].b=ink.b; }
        }
        g->markVertexDataDirty();
        markDirty(DirtyGeometry);
        bytes+=qint64(g->vertexCount())*sizeof(mesh::Vertex);
        return true;
    }
    qint64 submit(const std::vector<mesh::Vertex>& v, const std::vector<quint16>& ids) {
        auto* g=geometry();
        const int count=int(v.size());
        const int countIndices=int(ids.size());
        const bool grow=count>capacity || countIndices>indexCapacity;
        const bool upload=countIndices && (grow || countIndices!=g->indexCount() ||
            std::memcmp(g->indexData(),ids.data(),sizeof(quint16)*countIndices));
        if(grow) {
            // A growing sweep often adds just one segment per tick.
            // Keep modest headroom on growth, with no cost for static nodes.
            if(count>capacity) capacity=std::max(count,capacity+capacity/4);
            if(countIndices>indexCapacity)
                indexCapacity=std::max(countIndices,indexCapacity+indexCapacity/4);
            g->allocate(capacity,indexCapacity);
        }
        g->setVertexCount(count);
        g->setIndexCount(countIndices);
        if(count) std::memcpy(g->vertexData(),v.data(),sizeof(mesh::Vertex)*count);
        // Translation and tint leave topology unchanged on most ticks.
        if(upload) {
            std::memcpy(g->indexData(),ids.data(),sizeof(quint16)*countIndices);
            g->markIndexDataDirty();
        }
        g->markVertexDataDirty();
        markDirty(DirtyGeometry);
        return count*sizeof(mesh::Vertex)+(upload ? countIndices*sizeof(quint16) : 0);
    }
};

class Label final : public QSGNode {
    struct Run {
        Op style{};
        QByteArray bytes;
        std::unique_ptr<QSGTextNode> node;
        bool clipped=true;
    };
    Run runs[3];
    // Keep the glyphs for repeated short-label colors attached to the same
    // clip. Cache only the current string and style, never whole frames.
    struct Tint {
        uint32_t ink=0;
        std::unique_ptr<QSGTextNode> node;
    };
    static constexpr int MaxTints=24;
    std::vector<Tint> palette;
    int replaceTint=0;
    std::unique_ptr<QSGTextNode> newGlyphs() const {
        std::unique_ptr<QSGTextNode> node(owner->createTextNode());
        if(!node) qFatal("Qt Quick text renderer unavailable");
        node->setFlag(QSGNode::OwnedByParent,false);
        node->setRenderType(layer ? QSGTextNode::CurveRendering : QSGTextNode::QtRendering);
        return node;
    }
    bool retint(Run& run,uint32_t ink,const QRectF& box) {
        if(run.style.ink==ink) return true;
        // The active glyphs remain owned by their run. Only one variant
        // participates in rendering, even when the palette is full.
        Tint* slot=nullptr;
        for(auto& entry:palette) {
            if(entry.ink==ink) { slot=&entry; break; }
        }
        const bool hit=slot!=nullptr;
        if(!hit) {
            if(palette.size()<MaxTints) {
                palette.emplace_back();
                slot=&palette.back();
                slot->node=newGlyphs();
            } else {
                slot=&palette[replaceTint];
                replaceTint=(replaceTint+1)%MaxTints;
                slot->node->clear();
            }
            slot->ink=ink;
            slot->node->setColor(QColor::fromRgba(ink));
            slot->node->addTextLayout({box.x(),box.center().y()-layout->lineAt(0).height()/2},layout.get());
        }
        auto* group=run.node->parent();
        group->removeChildNode(run.node.get());
        run.node.swap(slot->node);
        std::swap(run.style.ink,slot->ink);
        group->appendChildNode(run.node.get());
        return hit;
    }
    std::unique_ptr<QSGClipNode> clip;
    void detach() {
        if(active<0) return;
        auto* glyphs=runs[active].node.get();
        glyphs->parent()->removeChildNode(glyphs);
        if(clip && clip->parent()) removeChildNode(clip.get());
    }
    void attach(const Run& run,const QRectF& box) {
        if(!run.clipped) {
            appendChildNode(run.node.get());
            return;
        }
        if(!clip) {
            clip=std::make_unique<QSGClipNode>();
            clip->setFlag(QSGNode::OwnedByParent,false);
            clip->setIsRectangular(true);
        }
        clip->setClipRect(box);
        clip->appendChildNode(run.node.get());
        appendChildNode(clip.get());
    }
    // Only omit a scissor when every positioned glyph, including a margin
    // for rasterization and pixel rounding, lies inside the label box.
    bool fits(const QRectF& box,QPointF origin) const {
        const auto pad=2./owner->effectiveDevicePixelRatio();
        const auto safe=box.adjusted(pad,pad,-pad,-pad);
        if(safe.isEmpty()) return false;
        const auto glyphRuns=layout->glyphRuns();
        if(glyphRuns.isEmpty()) return false;
        for(const auto& r:glyphRuns) {
            const auto font=r.rawFont();
            const auto ids=r.glyphIndexes();
            const auto positions=r.positions();
            if(!font.isValid() || ids.isEmpty() || positions.size()!=ids.size()) return false;
            for(int i=0;i<ids.size();++i) {
                const auto ink=font.boundingRect(ids[i]);
                if(!ink.isEmpty() && !safe.contains(ink.translated(origin+positions[i]))) return false;
            }
        }
        return true;
    }
    int active=-1;
    QQuickWindow* owner;
    QFont system;
    const bool layer;
    int next=0;
    std::unique_ptr<QTextLayout> layout;
    bool same(const Run& run,const Op& v,const std::vector<uint8_t>& content) const {
        // Ignore color when reusing a shaped text layout.
        return run.node && run.bytes.size()==v.length &&
               !std::memcmp(&run.style.x,&v.x,offsetof(Op,offset)-offsetof(Op,x)) &&
               (!v.length || !std::memcmp(run.bytes.constData(),content.data()+v.offset,v.length));
    }
public:
    Label(QQuickWindow* window,bool offscreen):owner(window),layer(offscreen) {}
    ~Label() override { detach(); }
    bool submit(const Op& v,const std::vector<uint8_t>& content) {
        const QRectF box(v.x,v.y,v.w,v.h);
        auto font=QFontDatabase::systemFont(QFontDatabase::GeneralFont);
        const bool recolor=active>=0 && system==font && same(runs[active],v,content);
        if(recolor && v.length<=32 && layout && layout->lineCount())
            return retint(runs[active],v.ink,box);
        palette.clear();
        replaceTint=0;
        detach();
        const bool previousClip=recolor && runs[active].clipped;
        active=-1;
        if(!v.length || box.isEmpty()) { layout.reset(); return false; }
        if(system!=font) {
            for(auto& run:runs) run.node.reset();
            layout.reset();
            system=font;
        }
        for(int i=0;i<3;++i) {
            if(runs[i].style.ink==v.ink && same(runs[i],v,content)) {
                if(!recolor) layout.reset();
                active=i;
                attach(runs[active],box);
                return false;
            }
        }
        active=next;
        next=(next+1)%3;
        auto& run=runs[active];
        run.style=v;
        run.bytes=QByteArray(reinterpret_cast<const char*>(content.data()+v.offset),v.length);
        if(!run.node) run.node=newGlyphs();
        else run.node->clear();
        auto* glyphs=run.node.get();
        if(!recolor || !layout) {
            font.setStyleHint(QFont::SansSerif);
            font.setPixelSize(std::max(1,qRound(v.a)));
            font.setWeight(static_cast<QFont::Weight>(std::clamp(qRound(v.b),100,900)));
            font.setLetterSpacing(QFont::AbsoluteSpacing,v.c);
            const auto string=QString::fromUtf8(reinterpret_cast<const char*>(content.data()+v.offset),v.length);
            layout=std::make_unique<QTextLayout>(string,font);
            layout->setCacheEnabled(true);
            QTextOption option;
            option.setWrapMode(QTextOption::NoWrap);
            option.setAlignment(v.d==1 ? Qt::AlignHCenter : v.d==2 ? Qt::AlignRight : Qt::AlignLeft);
            layout->setTextOption(option);
            layout->beginLayout();
            auto line=layout->createLine();
            if(line.isValid()) line.setLineWidth(box.width());
            layout->endLayout();
        }
        if(!layout->lineCount()) { attach(run,box); return false; }
        const auto line=layout->lineAt(0);
        glyphs->setColor(QColor::fromRgba(v.ink));
        const QPointF origin(box.x(),box.center().y()-line.height()/2);
        glyphs->addTextLayout(origin,layout.get());
        run.clipped=recolor ? previousClip : !fits(box,origin);
        attach(run,box);
        return false;
    }
};

class Scene final : public QSGNode {
    tiles::Picture prior, current;
    std::vector<QSGNode*> nodes;
    std::vector<mesh::Vertex> vertices, packed;
    std::vector<quint16> indices;
    qreal scale=0;
    quint64 serial=0;
    int descendants=0;
    int total() const { return int(nodes.size())+descendants; }
    enum class Type { Mesh, Label, OpaqueRect, Clip };
    static Type type(const Op& v,qreal dpr) {
        if(v.kind==5) return Type::Label;
        if(v.kind==10) return Type::Clip;
        // Preserve the original coverage for subpixel and rounded edges.
        // Let thin separators batch with neighboring vertex-color meshes.
        if(v.kind==1 && !v.a && (v.ink>>24)==255 && v.w*dpr>=8 && v.h*dpr>=8 &&
           mesh::alignedBox(v,1./dpr)) return Type::OpaqueRect;
        return Type::Mesh;
    }
    void discard(QSGNode* node) {
        if(node->type()==QSGNode::ClipNodeType)
            descendants-=static_cast<Scene*>(node->firstChild())->total();
        removeChildNode(node);
        delete node;
    }
    void erase(size_t from,size_t to) {
        for(size_t i=from;i<to;++i) discard(nodes[i]);
        nodes.erase(nodes.begin()+from,nodes.begin()+to);
    }
public:
    tiles::Stats sync(QQuickWindow* window,const Op* ops,int n,const std::vector<uint8_t>& text,bool force,bool offscreen=false) {
        QElapsedTimer timer;
        timer.start();
        const auto dpr=window->effectiveDevicePixelRatio();
        tiles::Stats stats{};
        stats.native=true;
        stats.serial=++serial;
        stats.commands=n;
        // Fast rejection of unchanged intervals, including the window
        // prefix above an animated layer. Text lives in a separate arena.
        if(!force && dpr==scale && n>0 && int(prior.ops.size())==n &&
           !std::memcmp(ops,prior.ops.data(),n*sizeof(Op)) &&
           (prior.bytes.empty() || (text.size()>=prior.bytes.size() &&
            !std::memcmp(text.data(),prior.bytes.data(),prior.bytes.size())))) {
            stats.total=total();
            stats.ns=timer.nsecsElapsed();
            return stats;
        }
        current.assign(ops,n,text,false);
        // Group only adjacent complete commands. The original display list
        // remains unchanged for matching, hit-testing and other renderers.
        auto& cmds=current.commands;
        size_t used=0;
        for(size_t i=0;i<cmds.size();++i) {
            auto c=cmds[i];
            if(ops[c.begin].kind==1 && i+1<cmds.size() &&
               direct::switchPair(ops[c.begin],ops[c.end],dpr)) c.end=cmds[++i].end;
            if(used!=i) cmds[used]=c;
            ++used;
        }
        cmds.resize(used);
        const size_t size=current.commands.size();
        // Preserve a stable suffix across additions/removals (focus rings,
        // zero-length arcs, hidden chart grids). Retain order for blending.
        size_t head=0, end=size;
        if(force || dpr!=scale) {
            erase(0,nodes.size());
            scale=dpr;
        }
        const bool splice=nodes.size()!=size;
        if(splice) {
            size_t tail=nodes.size();
            while(head<std::min(size,tail) && current.same(head,prior,head)) ++head;
            while(tail>head && end>head && current.same(end-1,prior,tail-1)){ --tail; --end; }
            erase(head,tail);
            nodes.insert(nodes.begin()+head,end-head,nullptr);
        }
        for(size_t i=head;i<end;++i) {
            if(!splice && current.same(i,prior,i)) continue;
            const auto c=current.commands[i];
            const auto& op=ops[c.begin];
            const auto kind=type(op,dpr);
            auto*& node=nodes[i];
            const Op* before=node ? &prior.ops[prior.commands[i].begin] : nullptr;
            if(node && type(*before,dpr)!=kind) {
                discard(node); node=nullptr;
            }
            if(!node) {
                if(kind==Type::Label) node=new Label(window,offscreen);
                else if(kind==Type::OpaqueRect) node=new QSGSimpleRectNode;
                else if(kind==Type::Clip) {
                    auto* clip=new QSGClipNode;
                    clip->setIsRectangular(true);
                    clip->appendChildNode(new Scene);
                    node=clip;
                } else node=new Shape;
                if(i) insertChildNodeAfter(node,nodes[i-1]);
                else prependChildNode(node);
            }
            if(kind==Type::Clip) {
                // Keep the scissor and its retained children independent.
                // A changed label leaves sibling meshes and clips intact.
                auto* clip=static_cast<QSGClipNode*>(node);
                const QRectF box(op.x,op.y,op.w,op.h);
                if(clip->clipRect()!=box) {
                    clip->setClipRect(box);
                    clip->markDirty(QSGNode::DirtyGeometry);
                    ++stats.changed;
                    ++stats.painted;
                }
                auto* scene=static_cast<Scene*>(clip->firstChild());
                const int previous=scene->total();
                const int count=box.isEmpty() ? 0 : op.length;
                const auto child=scene->sync(window,ops+c.begin+1,count,current.bytes,force,offscreen);
                descendants+=child.total-previous;
                stats.changed+=child.changed;
                stats.painted+=child.painted;
                stats.vertexBytes+=child.vertexBytes;
                stats.labels+=child.labels;
                stats.tintHits+=child.tintHits;
                continue;
            } else if(kind==Type::OpaqueRect) {
                auto* rect=static_cast<QSGSimpleRectNode*>(node);
                rect->setColor(QColor::fromRgba(op.ink));
                rect->setRect(op.x,op.y,op.w,op.h);
                stats.vertexBytes+=4*sizeof(QSGGeometry::Point2D);
            } else if(kind==Type::Label) {
                if(static_cast<Label*>(node)->submit(op,current.bytes)) ++stats.tintHits;
                ++stats.labels;
            } else if(op.kind==1 && c.end-c.begin==2) {
                direct::buildSwitch(op,ops[c.begin+1],dpr,packed,indices);
                stats.vertexBytes+=static_cast<Shape*>(node)->submit(packed,indices);
            } else if(!before || dpr<1 || type(*before,dpr)!=Type::Mesh ||
                      prior.commands[i].end-prior.commands[i].begin!=1 ||
                      !static_cast<Shape*>(node)->recolor(*before,op,stats.vertexBytes)) {
                bool compact=direct::buildCapsule(op,dpr,packed,indices) ||
                             direct::build(op,dpr,packed,indices);
                if(!compact) {
                    vertices.clear();
                    mesh::build(vertices,ops+c.begin,c.end-c.begin,dpr);
                    compact=indexed::pack(vertices,packed,indices);
                }
                const auto& buffer=compact ? packed : vertices;
                stats.vertexBytes+=static_cast<Shape*>(node)->submit(buffer,indices);
            }
            ++stats.changed;
            stats.painted+=c.end-c.begin;
        }
        stats.total=total();
        std::swap(prior,current);
        stats.ns=timer.nsecsElapsed();
        return stats;
    }
};
} // namespace gpu
