#pragma once
#include "desktop.hpp"
#include <memory>
#include <cmath>
#include <vector>
#include <QtGui/QStyleHints>
#include <QtCore/QSize>
#include <QtCore/QString>
#include <QtQuick/QQuickWindow>

#ifdef BQT_DEV
#include "reload.hpp"
using AppApi = ReloadModule;
#else
// Directly linked in the packaged app. No file watcher or dlopen path is shipped.
struct AppApi {
#define BQT_API(name) decltype(&::name) name = ::name;
#include "exports.def"
#undef BQT_API
    decltype(&::blood_last_trap_code) blood_last_trap_code = ::blood_last_trap_code;
    decltype(&::blood_last_trap_msg) blood_last_trap_msg = ::blood_last_trap_msg;
};
#endif

struct Frame {
    std::vector<Op> ops = std::vector<Op>(256);
    std::vector<uint8_t> text = std::vector<uint8_t>(4096);
    int count=0;
#ifdef BQT_DEV
    // Reject malformed display lists before retiring the current generation.
    bool valid() const {
        bool path=false;
        int end[65]={count},depth=0;
        for(int i=0;i<count;++i) {
            const auto& v=ops[i];
            while(depth && end[depth]==i) {
                if(path) return false;
                --depth;
            }
            if(v.kind==10) {
                if(depth==64 || v.length<0 || v.length>end[depth]-i-1 || v.w<0 || v.h<0) return false;
                end[++depth]=i+1+v.length;
            }
            if(v.kind<1 || v.kind>10 || ((v.kind==8 || v.kind==9)!=path)) return false;
            for(double value:{v.x,v.y,v.w,v.h,v.a,v.b,v.c,v.d})
                if(!std::isfinite(value)) return false;
            if(v.kind==5 && (v.offset<0 || v.length<0 || size_t(v.offset)+v.length>text.size())) return false;
            if(v.kind==7) path=true;
            if(v.kind==9) path=false;
        }
        return !path;
    }
#endif
};

struct Instance {
    AppApi api;
    uint64_t id=0;
    QString title;
    QSize initial, minimum;
    Instance() = default;
    Instance(const Instance&) = delete;
    Instance& operator=(const Instance&) = delete;

    bool ok() const {
        const int code=api.blood_last_trap_code();
        if(!code) return true;
        const char* message=api.blood_last_trap_msg();
        qWarning("Blood trap %d: %s",code,message ? message : "no message");
        return false;
    }

    bool open(const QString& file={}) {
#ifdef BQT_DEV
        if(!api.load(file)) return false;
#else
        Q_UNUSED(file);
#endif
        uint8_t bytes[4096];
        const int n=api.ui_title(bytes,sizeof bytes);
        if(!ok() || n<0 || n>int(sizeof bytes)) return false;
        title=QString::fromUtf8(reinterpret_cast<const char*>(bytes),n);
        int dims[4];
        for(int i=0;i<4;++i) {
            dims[i]=api.ui_config(i);
            if(!ok() || dims[i]<=0 || dims[i]>16384) return false;
        }
        initial={dims[0],dims[1]}; minimum={dims[2],dims[3]};
        id=api.ui_open();
        if(!ok() || !id) return false;
        const int configured=api.ui_desktop(id,6,0,0,QGuiApplication::styleHints()->startDragDistance());
        if(!ok() || configured!=1) return false;
        const int result=api.ui_incremental(id,!qEnvironmentVariableIsSet("BQT_FULL_LAYOUT"));
        return ok() && result==1;
    }

    ~Instance(){
        if(id) {
            const bool closed=api.ui_close(id);
            if(!ok() || !closed) qWarning("Failed to close Blood instance");
        }
    }

    bool render(Frame& f, QSizeF s) {
        if(s.isEmpty()) return false;
        for (;;) {
            const int n=api.ui_frame(id,s.width(),s.height(),f.ops.data(),f.ops.size(),f.text.data(),f.text.size());
            if(!ok()) return false;
            if(n>=0 && size_t(n)<=f.ops.size()) { f.count=n; return true; }
            if(n!=-2 || f.ops.size()>=262144) return false;
            f.ops.resize(f.ops.size()*2);
            f.text.resize(f.text.size()*2);
        }
    }

#ifdef BQT_DEV
    bool restoreFrom(Instance& active) {
        std::vector<uint8_t> json(2048);
        int n;
        for(;;) {
            n=active.api.ui_snapshot(active.id,json.data(),json.size());
            if(!active.ok()) return false;
            if(n!=-2) break;
            if(json.size()>=1024*1024) return false;
            json.resize(2*json.size());
        }
        if(n<=0 || size_t(n)>json.size()) return false;
        const int accepted=api.ui_restore(id,json.data(),size_t(n));
        return ok() && accepted==1;
    }
#endif
};

// Reuse bounded scratch storage across frames. Qt owns all copied strings,
// including when a development module is about to be unloaded.
class SemanticSnapshot {
    std::vector<bqt_Access> rows=std::vector<bqt_Access>(32);
    std::vector<uint8_t> bytes=std::vector<uint8_t>(8192);
public:
    QVector<DesktopControl> items;
    bool read(Instance& app) {
        int count;
        for(;;) {
            count=app.api.ui_describe(app.id,rows.data(),rows.size(),bytes.data(),bytes.size());
            if(!app.ok()) return false;
            if(count!=-2) break;
            if(rows.size()>=65536) return false;
            rows.resize(2*rows.size());
            bytes.resize(2*bytes.size());
        }
        if(count<0 || size_t(count)>rows.size()) return false;
        items.clear();
        items.reserve(count);
        for(int i=0;i<count;++i) {
            const auto& r=rows[i];
            if(!(r.unit_step>0) || !std::isfinite(r.unit_step) || !std::isfinite(r.high*r.unit_step) ||
               !std::isfinite(r.low*r.unit_step) || !std::isfinite(r.value*r.unit_step) ||
               !r.id || r.role<1 || r.role>12 || r.flags<0 || r.flags>63 ||
               r.offset<0 || r.name_len<0 || r.text_len<0 || r.hint_len<0 ||
               size_t(r.offset)+r.name_len+r.text_len+r.hint_len>bytes.size() ||
               !std::isfinite(r.x) || !std::isfinite(r.y) || !std::isfinite(r.w) || !std::isfinite(r.h)) return false;
            const auto *p=reinterpret_cast<const char*>(bytes.data()+r.offset);
            items.push_back({{r.id,r.role,r.part},{r.x,r.y,r.w,r.h},
                QString::fromUtf8(p,r.name_len),QString::fromUtf8(p+r.name_len,r.text_len),
                QString::fromUtf8(p+r.name_len+r.text_len,r.hint_len),r.value,r.low,r.high,
                bool(r.flags&1),bool(r.flags&2),bool(r.flags&4),bool(r.flags&8),bool(r.flags&16),bool(r.flags&32),r.unit_step});
        }
        return true;
    }
};
