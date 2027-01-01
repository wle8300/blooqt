#pragma once
#include <QtCore/QCryptographicHash>
// The same public test configuration as the app integration suite. Use its
// existing friend to set the clock. Production sources are never patched.
struct FrameProbe {
    static void time(Canvas& c, double ms, bool animated) {
#if PHASE>=3
        c.previewTime=ms;
        c.motion=animated;
#else
        Q_UNUSED(c); Q_UNUSED(ms); Q_UNUSED(animated);
#endif
    }
    static bool pending(const Canvas& c) {
#if PHASE>=7
        return c.pendingPress;
#else
        Q_UNUSED(c);
        return false;
#endif
    }
#if PHASE>=8
    static int textures(const Canvas& c,gpu::Pass pass) { return c.layers.textureCount(pass); }
#endif
    static void tick(Canvas& c){ c.redraw(); }
    static QByteArray digest(const Canvas& c) {
        QCryptographicHash h(QCryptographicHash::Sha256);
        h.addData(QByteArrayView(reinterpret_cast<const char*>(c.ops.data()),c.count*sizeof(Op)));
        for(int i=0;i<c.count;++i){
            const auto& v=c.ops[i];
            if(v.kind==5) h.addData(QByteArrayView(reinterpret_cast<const char*>(c.text.data()+v.offset),v.length));
        }
        return h.result().toHex();
    }
};
static int runTests(QQuickWindow&,Canvas&,const QStringList&){return 2;}
