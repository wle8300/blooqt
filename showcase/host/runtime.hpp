#pragma once
#include <memory>
#include <cmath>
#include <vector>
#include <QtCore/QSize>
#include <QtCore/QString>
#include <QtQuick/QQuickWindow>

#ifdef BQT_DEV
#include "reload.hpp"
using AppApi = ReloadModule;
#else
// Directly linked in the packaged app. No file watcher or dlopen path is shipped.
struct AppApi {
    decltype(&::ui_incremental) ui_incremental = ::ui_incremental;
    decltype(&::ui_dial_patch) ui_dial_patch = ::ui_dial_patch;
    decltype(&::ui_patch_kind) ui_patch_kind = ::ui_patch_kind;
    decltype(&::ui_paint_only) ui_paint_only = ::ui_paint_only;
    decltype(&::ui_toggle_patch) ui_toggle_patch = ::ui_toggle_patch;
    decltype(&::ui_step_patch) ui_step_patch = ::ui_step_patch;
    decltype(&::ui_layers) ui_layers = ::ui_layers;
    decltype(&::ui_work) ui_work = ::ui_work;
    decltype(&::ui_scope) ui_scope = ::ui_scope;
    decltype(&::ui_time) ui_time = ::ui_time;
    decltype(&::ui_animating) ui_animating = ::ui_animating;
    decltype(&::ui_open) ui_open = ::ui_open;
    decltype(&::ui_close) ui_close = ::ui_close;
    decltype(&::ui_input) ui_input = ::ui_input;
    decltype(&::ui_frame) ui_frame = ::ui_frame;
    decltype(&::ui_title) ui_title = ::ui_title;
    decltype(&::ui_config) ui_config = ::ui_config;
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
        for(int i=0;i<count;++i) {
            const auto& v=ops[i];
            if(v.kind<1 || v.kind>9 || ((v.kind==8 || v.kind==9)!=path)) return false;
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
