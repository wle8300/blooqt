#pragma once
#include <QtQuick/QQuickItem>
#include <QtCore/QVariant>
#include <QtCore/QPointer>

// A retained display-list interval. A heavy subtree gets a Qt Quick GPU layer.
// Intervening lightweight intervals render directly, preserving painter order.
namespace gpu {
class Part final : public QQuickItem {
    tiles::Picture picture;
    std::vector<Op> local;
    tiles::Stats previous;
    QPointer<QObject> layer;
    QRectF bounds;
    quint64 pending=0, painted=0;
    bool force=false;

    bool same(const Op* ops,int count,const std::vector<uint8_t>& text) const {
        if(size_t(count)!=picture.ops.size() || !count ||
           std::memcmp(ops,picture.ops.data(),sizeof(Op)*count)) return false;
        if(picture.bytes.empty()) return true;
        for(const auto& v:picture.ops) {
            if(v.kind==5 && v.length && (size_t(v.offset)+v.length>text.size() ||
                std::memcmp(text.data()+v.offset,picture.bytes.data()+v.offset,v.length))) return false;
        }
        return true;
    }

    // A tap can replace a numeric label and highlight a button without
    // changing any coordinates. Keep the existing bounds and local mesh.
    bool repaint(const Op* ops,int n,const std::vector<uint8_t>& text) {
        if(!cached || int(picture.ops.size())!=n || text.size()<picture.bytes.size()) return false;
        for(int j=0;j<n;++j) {
            const auto& old=picture.ops[j];
            if(ops[j].kind!=old.kind || std::memcmp(&ops[j].x,&old.x,sizeof(Op)-offsetof(Op,x)))
                return false;
        }
        for(int j=0;j<n;++j) local[j].ink=picture.ops[j].ink=ops[j].ink;
        if(!picture.bytes.empty()) std::memcpy(picture.bytes.data(),text.data(),picture.bytes.size());
        return true;
    }

    QSGNode* updatePaintNode(QSGNode* old,UpdatePaintNodeData*) override {
        auto *scene=old ? static_cast<Scene*>(old) : new Scene;
        const auto& ops=cached ? local : picture.ops;
        previous=scene->sync(window(),ops.data(),int(ops.size()),picture.bytes,force,cached);
        painted=pending;
        force=false;
        return scene;
    }
public:
    const bool cached;
    explicit Part(QQuickItem* parent,bool texture):QQuickItem(parent),cached(texture){
        setFlag(ItemHasContents);
        if(texture) {
            // Access the documented Qt Quick layer.enabled property without
            // a QML engine. Direct geometry remains valid if unavailable.
            layer=property("layer").value<QObject*>();
            if(layer) layer->setProperty("enabled",true);
        }
    }
    void submit(const Frame& frame,const Op* ops,int n,const QSizeF& size,
                quint64 generation,bool rebuild) {
        // Press, hover and release can arrive before a single render. Compare
        // against the last submitted picture, not the last input event.
        pending=generation;
        if(!rebuild && !bounds.isEmpty()) {
            if(same(ops,n,frame.text)) return;
            if(repaint(ops,n,frame.text)) { update(); return; }
        }
        force=force || rebuild;
        // Direct geometry needs no layer bounds. Avoid computing a set of
        // command boxes here that the render thread would immediately repeat.
        picture.assign(ops,n,frame.text,cached,cached);
        QRectF rect({0.,0.},size);
        if(cached) {
            const auto ink=picture.extents;
            const qreal scale=window()->effectiveDevicePixelRatio();
            // Keep the offscreen pass on the display's physical pixel grid.
            const auto px=QRectF(ink.x()*scale,ink.y()*scale,ink.width()*scale,ink.height()*scale)
                .toAlignedRect();
            if(!px.isEmpty())
                rect=QRectF(px.x()/scale,px.y()/scale,px.width()/scale,px.height()/scale)
                    .intersected(rect);
        }
        if(rect.isEmpty()) rect=QRectF(QPointF(),size);
        if(cached) {
            // Express every point directly in layer coordinates. Keeping
            // fractional projections out of the parent transform avoids
            // small coverage differences between cached and rebuilt meshes.
            local=picture.ops;
            for(auto& v:local) {
                if(v.kind<=7) {v.x-=rect.x(); v.y-=rect.y();}
                if(v.kind==3 || v.kind==7 || v.kind==8) {v.w-=rect.x(); v.h-=rect.y();}
                if(v.kind==7 || v.kind==8) {
                    v.a-=rect.x(); v.b-=rect.y(); v.c-=rect.x(); v.d-=rect.y();
                }
            }
        }
        if(bounds!=rect) {
            bounds=rect;
            setPosition(rect.topLeft());
            setSize(rect.size());
        }
        update();
    }
    bool fits(const Op& op) const {
        // Only knob positions move. Arc sweeps, tick inks and segment
        // colors leave their original conservative extents unchanged.
        if(!cached || op.kind!=2) return true;
        return bounds.contains(QRectF(op.x-2,op.y-2,op.w+4,op.h+4));
    }
    void patch(int index,const Op& op,quint64 generation) {
        picture.ops[index]=op;
        if(cached) {
            auto& v=local[index];
            v=op;
            v.x-=bounds.x(); v.y-=bounds.y();
            if(v.kind==3) { v.w-=bounds.x(); v.h-=bounds.y(); }
        }
        if(pending!=generation) { pending=generation; update(); }
    }
    void accumulate(tiles::Stats& s,quint64 generation) const {
        s.total+=previous.total;
        s.commands+=previous.commands;
        if(painted!=generation) return;
        s.changed+=previous.changed;
        s.painted+=previous.painted;
        s.vertexBytes+=previous.vertexBytes;
        s.labels+=previous.labels;
        s.tintHits+=previous.tintHits;
        s.ns+=previous.ns;
    }
};

class Layers {
    std::vector<std::unique_ptr<Part>> parts;
    QSizeF size;
    qreal dpr=0;
    quint64 generation=0;
    const bool enabled=!qEnvironmentVariableIsSet("BQT_NO_LAYERS");
    struct Interval { int start,end; bool cached; };
    std::vector<Interval> plan;
public:
    int prefix=0;
    void submit(QQuickItem& canvas,Instance& app,const Frame& frame,bool tiles,bool force) {
        auto* window=canvas.window();
        ++generation;
        prefix=frame.count;
        plan.clear();
        const bool use=window && enabled && !tiles &&
                       window->rendererInterface()->graphicsApi()==QSGRendererInterface::Metal;
        if(!use) { parts.clear(); return; }
        const auto scale=window->effectiveDevicePixelRatio();
        force=force || size!=canvas.size() || dpr!=scale;
        dpr=scale;
        size=canvas.size();
        int32_t spans[8*2];
        const int regions=app.api.ui_layers(app.id,64,spans,16);
        if(!app.ok() || regions<0 || regions>8) { parts.clear(); return; }
        int cursor=0;
        for(int i=0;i<regions;++i) {
            const int a=spans[2*i], b=spans[2*i+1];
            if(a<cursor || b<=a || b>frame.count) {
                parts.clear(); prefix=frame.count; return;
            }
            if(plan.empty()) prefix=a;
            else if(a>cursor) plan.push_back({cursor,a,false});
            plan.push_back({a,b,true});
            cursor=b;
        }
        if(!plan.empty() && cursor<frame.count) plan.push_back({cursor,frame.count,false});
        if(parts.size()!=plan.size()) parts.clear();
        for(size_t i=0;i<parts.size();++i) {
            if(parts[i]->cached!=plan[i].cached) {parts.clear();break;}
        }
        for(size_t i=0;i<plan.size();++i) {
            const auto& p=plan[i];
            if(i>=parts.size()) parts.push_back(std::make_unique<Part>(&canvas,p.cached));
            parts[i]->submit(frame,frame.ops.data()+p.start,p.end-p.start,size,generation,force);
        }
    }
    // Motion patches preserve all intervals and text offsets. The
    // render thread may still be waiting to consume earlier input events.
    void patch(const Frame& frame,const uint32_t* indices,int n,int stride) {
        ++generation;
        for(int j=0;j<n;++j) {
            const int index=int(indices[stride*j]);
            if(index<prefix) continue;
            for(size_t i=0;i<parts.size();++i) {
                if(index<plan[i].end) {
                    const auto& interval=plan[i];
                    if(!parts[i]->fits(frame.ops[index])) {
                        parts[i]->submit(frame,frame.ops.data()+interval.start,
                                         interval.end-interval.start,size,generation,true);
                    } else parts[i]->patch(index-interval.start,frame.ops[index],generation);
                    break;
                }
            }
        }
    }
    tiles::Stats sum(tiles::Stats s) const {
        if(s.native) for(const auto& part:parts) part->accumulate(s,generation);
        return s;
    }
};
} // namespace gpu
