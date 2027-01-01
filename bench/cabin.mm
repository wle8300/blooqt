// Compile this file separately against each untouched host and Blood library.
// The production Canvas, event handlers and renderer execute in both builds.
#import <Metal/Metal.h>
#define BQT_TEST
#define main bloodqt_production_main
#include "main.cpp"
#undef main
#include <QtTest/QTest>
#include <QtCore/QElapsedTimer>
#include <cstdio>
#include <QtCore/QDir>
#include "trial.hpp"

static void tap(QQuickWindow& w, QPointF p) {
    const auto global=w.mapToGlobal(p);
    QMouseEvent down(QEvent::MouseButtonPress,p,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QCoreApplication::sendEvent(&w,&down);
    QMouseEvent up(QEvent::MouseButtonRelease,p,global,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QCoreApplication::sendEvent(&w,&up);
}

int bqt_trial(QQuickWindow& win, Surface& surface, int run, int samples,
              FILE* rows, FILE* log, QByteArray& hashes) {
    @autoreleasepool {
        const bool check = win.rendererInterface()->graphicsApi()==QSGRendererInterface::Software;
        int index=0;
        auto initial=std::make_unique<Instance>();
        if(!initial->open()) return 2;
        Canvas canvas(win,std::move(initial));
        QTest::qWait(80);
        const QImage& launch=surface.frame();
        const QSize size=launch.size();
        if(run==0 && PHASE==8 && !launch.save(qEnvironmentVariable("BQT_AUDIT_PATH")+"/cabin.png"))
            reject("Cannot save launch image");
        if(run==-1) {
            QDir folder(qEnvironmentVariable("BQT_CAPTURE_DIR"));
            if(!folder.mkpath(".")) return 2;
            for(int i=0;i<390;++i) {
                @autoreleasepool {
                    FrameProbe::time(canvas,10000+i*(1000./60),true);
                    auto press=[&](int x,int y) { tap(win,QPointF(x,y)); };
                    switch(i) {
                    case 24: press(836,564); break;
                    case 61: case 86: case 110: press(320,420); break;
                    case 150: case 265: press(910,50); break;
                    case 182: case 204: press(220,420); break;
                    case 229: press(451,564); break;
                    case 294: case 315: case 336: press(780,420); break;
                    case 356: press(605,564); break;
                    }
                    FrameProbe::tick(canvas);
                    if(!surface.frame().save(folder.filePath(QString("%1.png").arg(i,4,10,QChar('0'))))) return 2;
                }
            }
            return 0;
        }
        auto* api=win.rendererInterface();
        if(size.isEmpty()) reject("Missing frame");
        if(check) {
            if(api->graphicsApi()!=QSGRendererInterface::Software) reject("Software check required");
        } else {
            if(api->graphicsApi()!=QSGRendererInterface::Metal) reject("Metal required");
            auto device=(__bridge id<MTLDevice>)api->getResource(&win,QSGRendererInterface::DeviceResource);
            std::fprintf(log,"%s run %d, %s, Qt %s, %dx%d px, DPR %g\n",sourceName(PHASE),run,
                         device.name.UTF8String,qVersion(),size.width(),size.height(),win.effectiveDevicePixelRatio());
        }
        QElapsedTimer clock;
        qint64 begin=0, cost=0;
        bool measuring=false;
        // The render control runs the callbacks on the GUI thread.
        // Both versions use these identical timing boundaries.
        auto start=QObject::connect(&win,&QQuickWindow::beforeSynchronizing,&win,[&]{
            if(measuring) begin=clock.nsecsElapsed();
        },Qt::DirectConnection);
        auto finish=QObject::connect(&win,&QQuickWindow::afterSynchronizing,&win,[&]{
            if(measuring) cost+=clock.nsecsElapsed()-begin;
        },Qt::DirectConnection);
        struct Case {const char* name; QPointF a,b; int ticks;};
        const Case cases[]={{"fan",{681,564},{605,564},9},{"dial",{320,420},{220,420},11},
                            {"sync",{910,50},{910,50},11}};
        double now=10000;
        FrameProbe::time(canvas,now,true);
        FrameProbe::tick(canvas);
        surface.frame();
        for(auto scenario:cases) {
            const int last=scenario.ticks;
            const bool isSync=std::strcmp(scenario.name,"sync")==0;
            int hits=0, updates=0;
            // Complete transitions, identical 60 Hz sample points in each
            // version, no dependence on the speed of the host running this loop.
            for(int g=-4;g<samples;++g) {
                QByteArray first, middle;
                now+=250;
                for(int i=0;i<=last;++i) {
                    @autoreleasepool {
                        FrameProbe::time(canvas,now+i*1000./60.,true);
                        const auto serial=canvas.stats().serial;
                        cost=0; measuring=true;
                        clock.start();
                        if(i==0) tap(win,(g%2==0)?scenario.a:scenario.b);
                        else FrameProbe::tick(canvas);
                        const auto input=clock.nsecsElapsed();
                        // Never move measured tap work into the untimed
                        // polish interval. Release must finish its redraw.
                        if(FrameProbe::pending(canvas)) reject("Incomplete tap");
                        const auto& frame=surface.frame();
                        const auto wall=clock.nsecsElapsed();
                        measuring=false;
                        const auto s=canvas.stats();
                        if(frame.size()!=size || (!check && (s.serial!=serial+1 || cost<=0)))
                            reject("Invalid sample %s %d, sync %lld ns, serial %llu to %llu",
                                   scenario.name,i,cost,serial,s.serial);
                        qint64 vertexBytes=0;
                        int labels=0,visited=0,reused=0,rebuilt=0;
                        if(!check && (!s.native || s.bytes!=0)) reject("GPU geometry path required");
                        vertexBytes=s.vertexBytes; labels=s.labels;
                        if(checked(ui_animating(canvas.handle()))!=int(i<last))
                            reject("Unexpected motion status %s at %d/%d",scenario.name,i,last);
                        visited=checked(ui_work(canvas.handle(),0));
                        reused=checked(ui_work(canvas.handle(),1));
                        rebuilt=checked(ui_work(canvas.handle(),2));
                        if(checked(ui_work(canvas.handle(),5))!=int(i==0)) reject("Unexpected view composition");
                        // Both directions of the measured dial stay above
                        // zero. Their arcs have stable record positions.
                        // The first link moves the passenger dial too.
                        // Include it in the pixel audit but keep both builds'
                        // measurements on identical single-control gestures.
                        const bool linkBoth=isSync && g==-4;
                        const bool patch=i>0 && !linkBoth;
                        if(reused+rebuilt!=4 || (patch ? visited!=0 || rebuilt!=0 : visited<=0))
                            reject("Unexpected layout work for %s tick %d, %d visits, %d rebuilt",scenario.name,i,visited,rebuilt);
                        const double gpu=surface.gpuUS;
                        if(g<0 && !(linkBoth && !rows)) continue;
                        if(isSync && g>=0) { hits+=s.tintHits; updates+=s.labels; }
                        // Hash the actual Blood display list after timing. Also
                        // check that a gesture shows an intermediate frame.
                        const auto hash=FrameProbe::digest(canvas);
                        if(i==0) first=hash;
                        if(i==last/2) middle=hash;
                        if(i==last && (first==middle || middle==hash || first==hash))
                            reject("Missing transition in %s",scenario.name);
                        hashes.append(hash);
                        if(!rows) { surface.verify(frame,PHASE,index++); continue; }
                        if(!(gpu>0)) reject("Missing Metal GPU timestamp");
                        std::fprintf(rows,"%d,%d,%s,%d,%d,%.3f,%.3f,%.3f,%.3f,%lld,%lld,%d,%d,%d,%.3f,%d,%d,%d\n",
                            PHASE,run,scenario.name,g,i,i*1000./60.,input/1.e3,cost/1.e3,wall/1.e3,
                            s.bytes,vertexBytes,labels,s.changed,s.total,gpu,visited,reused,rebuilt);
                    }
                }
            }
            if(isSync && !check) {
                if(updates<=0 || hits<=0 || hits>updates) reject("Expected cached label colors");
                std::fprintf(log,"%s Sync run %d, %d/%d changed labels reused a previous tint.\n",sourceName(PHASE),run,hits,updates);
            }
            if(rows) std::fflush(rows);
        }
        if(!rows) {
            // Reverse a moving dial, then interrupt the other dial with
            // a fan tap. Re-submit each settled view at the same instant.
            int step=0;
            QByteArray settled;
            for(const auto& action:auditSteps) {
                now+=action.deltaMS;
                FrameProbe::time(canvas,now,true);
                if(action.x) tap(win,QPointF(action.x,action.y));
                else FrameProbe::tick(canvas);
                const auto& frame=surface.frame();
                const auto hash=FrameProbe::digest(canvas);
                if(!action.deltaMS && hash!=settled) reject("Unstable settled view");
                settled=hash;
                hashes.append(hash);
                surface.verify(frame,PHASE,index++);
#if PHASE>=8
                if(!check) {
                    const int dense=FrameProbe::textures(canvas,gpu::Pass::Dense);
                    const int compact=FrameProbe::textures(canvas,gpu::Pass::Compact);
                    if(compact!=4 || ((step==1 || step==7) && dense!=1) ||
                       (!action.deltaMS && dense!=2))
                        reject("Unexpected Metal layer count at step %d: %d dense, %d compact",step,dense,compact);
                }
#endif
                ++step;
            }
        }
        QObject::disconnect(start); QObject::disconnect(finish);
        return 0;
    }
}
