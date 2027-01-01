#if defined(__aarch64__)
#include <arm_acle.h>
#endif
#include "app.h"
using Op = bqt_Op;
#include "paint.hpp"

#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtGui/QHoverEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <vector>
#include "runtime.hpp"
#include "tiles.hpp"
#include "gpu.hpp"
#include "layers.hpp"
#include "clock.hpp"
#ifdef BQT_SHOWCASE
#include "session.hpp"
#endif
#ifdef BQT_DEV_TEST
#include <QtTest/QTest>
#endif
#ifdef BQT_TEST

template<class T>
static T checked(T value)
{
    if (const int code = blood_last_trap_code()) {
        const char* message = blood_last_trap_msg();
        qFatal("Blood trap %d: %s", code, message ? message : "no message");
    }
    return value;
}

#endif

class Canvas final : public QQuickItem, private Frame {
#ifdef BQT_TEST
    friend struct FrameProbe;
#endif
public:
    Canvas(QQuickWindow& win, std::unique_ptr<Instance> initial)
        : QQuickItem(win.contentItem()), active(std::move(initial))
    {
        initialClear=win.color();
        setFlag(ItemHasContents, true);

        // Qt synthesizes left mouse events for the first unhandled touch.
        setAcceptedMouseButtons(Qt::LeftButton);
        setAcceptHoverEvents(true);
        setAntialiasing(true);
        forceActiveFocus();
        if(trace) connect(&win,&QQuickWindow::afterSynchronizing,this,[this] {
            const auto s=stats();
            if(s.native) qInfo("BQT_FRAME geometry %d/%d nodes, %lld mesh bytes, %d labels, %lld us build",
                               s.changed,s.total,s.vertexBytes,s.labels,s.ns/1000);
        },Qt::DirectConnection);
        repeat.setTimerType(Qt::PreciseTimer);
        connect(&repeat, &QTimer::timeout, this, [this] {
            if (repeat.interval() != 125)
                repeat.setInterval(125);
            send(Repeat, pointer);
        });
        connect(&win, &QWindow::activeChanged, this, [this, &win] {
            if (!win.isActive())
                cancel();
        });
        auto root = win.contentItem();
        auto fit = [this, root] { setSize(root->size()); };
        connect(root, &QQuickItem::widthChanged, this, fit);
        connect(root, &QQuickItem::heightChanged, this, fit);
        fit();
    }

    uint64_t handle() const { return active->id; }
    tiles::Stats stats() const { return layers.sum(last); }

#ifdef BQT_DEV
    // A bad build, trap, ABI mismatch or incompatible model leaves the window,
    // its live controls and its previous executable generation in place.
    bool install(const QString& path) {
        auto next=std::make_unique<Instance>();
        Frame candidate;
        if(!next->open(path) || !next->restoreFrom(*active) ||
           !prepare(*next) || !next->render(candidate,size()) || !candidate.valid()) {
            qWarning("Candidate could not restore state or produce a valid frame. Keeping current UI.");
            return false;
        }
        const int more=next->api.ui_animating(next->id);
        if(!next->ok() || more<0 || more>1) return false;
        clock.request(false); repeat.stop(); down=false;
        patchKind=0;
        pendingPress=false;
        renderedMotion=motion;
        active.swap(next);
        static_cast<Frame&>(*this)=std::move(candidate);
        window()->setTitle(active->title);
        window()->setMinimumSize(active->minimum);
        clock.request(motion && more);
        publish();
        return true;
    }
#ifdef BQT_DEV_TEST
    void reportLabels() const {
        QStringList labels;
        for(int i=0;i<count;++i) {
            if(ops[i].kind==5) labels << QString::fromUtf8(
                reinterpret_cast<const char*>(text.data()+ops[i].offset), ops[i].length);
        }
        std::printf("BQT_TEST labels %s\n",qPrintable(labels.join('|')));
        std::fflush(stdout);
    }
#endif
#endif

private:
    std::unique_ptr<Instance> active;
    tiles::Stats last;
    gpu::Layers layers;
    QColor initialClear;
    int prefixStart=0;
    void updateClear() {
        // A full, opaque, square-corner root fill is exactly the render
        // pass clear. Let Metal clear the attachment instead of shading an
        // extra full-screen quad. Preserve every Blood record for diffing.
        auto* w=window();
        if(!w) return;
        prefixStart=0;
        if(!useTiles && layers.prefix>0 && w->rendererInterface()->graphicsApi()==QSGRendererInterface::Metal) {
            const auto& op=ops.front();
            if(op.kind==1 && (op.ink>>24)==255 && op.a==0 && op.x==0 && op.y==0 &&
               op.w==width() && op.h==height() && size()==QSizeF(w->size())) prefixStart=1;
        }
        const auto color=prefixStart ? QColor::fromRgba(ops.front().ink) : initialClear;
        if(w->color()!=color) w->setColor(color);
    }
    void publish() {
        if(trace) qInfo("BQT_LAYOUT %d visits, %d reused, %d rebuilt, %d replayed commands, %d view builds",
                        active->api.ui_work(active->id,0),active->api.ui_work(active->id,1),
                        active->api.ui_work(active->id,2),active->api.ui_work(active->id,3),
                        active->api.ui_work(active->id,5));
        layers.submit(*this,*active,*this,useTiles,forceFull);
        updateClear();
        update();
    }
    MotionClock clock{[this]{redraw();}};
#ifdef BQT_TEST
    bool motion=false; // the motion integration test enables this explicitly
    double previewTime=-1;
#else
    bool motion=motionEnabled() && !QCoreApplication::arguments().contains("--snapshot");
#endif
    bool prepare(Instance& app) {
        double now=clock.milliseconds();
#ifdef BQT_TEST
        if(previewTime>=0) now=previewTime;
#endif
        const int result=app.api.ui_time(app.id,now,motion);
        return app.ok() && result==1;
    }
    const bool useTiles=qEnvironmentVariable("BQT_RENDERER")=="tiles";
    bool forceFull=qEnvironmentVariableIsSet("BQT_FULL_REDRAW");
    const bool trace=qEnvironmentVariableIsSet("BQT_TRACE");
    QSGNode *updatePaintNode(QSGNode *previous, UpdatePaintNodeData*) override {
        if (size().isEmpty()) { delete previous; return nullptr; }
        const auto api=window()->rendererInterface()->graphicsApi();
        if(!useTiles && api!=QSGRendererInterface::Software && api!=QSGRendererInterface::Unknown) {
            auto *scene=previous ? static_cast<gpu::Scene*>(previous) : new gpu::Scene;
            last=scene->sync(window(),ops.data()+prefixStart,layers.prefix-prefixStart,text,forceFull);
            return scene;
        }
        auto *scene=previous ? static_cast<tiles::Scene*>(previous) : new tiles::Scene;
        last=scene->sync(window(),size(),ops.data(),count,text,forceFull);
        if(trace) qInfo("BQT_FRAME repaint %d/%d tiles, %d/%d ops, %lld/%lld bytes, %lld us raster",
                        last.changed,last.total,last.painted,last.commands,last.bytes,last.potential,last.ns/1000);
        return scene;
    }
    void itemChange(ItemChange change, const ItemChangeData& data) override {
        QQuickItem::itemChange(change,data);
        if(change==ItemDevicePixelRatioHasChanged && active && count) { patchKind=0; publish(); }
    }

    enum Input { Press = 1, Move, Release, Cancel, Repeat, Hover,
                 Next, Previous, Activate, Decrease, Increase };
    QTimer repeat;
    QPointF pointer;
    bool down = false;
    int patchKind=0;
    bool pendingPress=false;
    bool renderedMotion=false;

    // A held button is painted before Qt syncs the next frame. An intervening
    // release, move, cancel, repeat or resize can supply that frame directly.
    void updatePolish() override {
        if(pendingPress) redraw();
    }

    template<int N,typename Fn>
    bool patchRecords(Fn generate) {
        uint32_t indices[N];
        Op records[N];
        const int n=generate(active->id,indices,N,records,N);
        if(!active->ok()) qFatal("Blood animation trapped");
        if(n<0 || n>N) return false;
        for(int j=0;j<n;++j) {
            const auto i=indices[j];
            const auto k=records[j].kind;
            if(i>=uint32_t(count) || k!=ops[i].kind || (j && i<=indices[j-1])) return false;
            if constexpr(N==3) {
                // A toggle may only change the label ink, never its text span.
                if(k!=1 && k!=2 && k!=5) return false;
                if(k==5 && (records[j].offset!=ops[i].offset || records[j].length!=ops[i].length))
                    return false;
            } else if(k<2 || k>4) return false;
        }
        for(int j=0;j<n;++j) ops[indices[j]]=records[j];
        layers.patch(*this,indices,n,1);
        return true;
    }

    bool patchSteps() {
        // A step animation changes only existing fill colors. Validate the
        // entire patch before touching either copy of the display list.
        uint32_t pairs[256];
        const int n=active->api.ui_step_patch(active->id,pairs,256);
        if(!active->ok()) qFatal("Blood animation trapped");
        if(n<0 || n>128) return false;
        for(int j=0;j<n;++j) {
            const auto index=pairs[2*j];
            if(index>=uint32_t(count) || ops[index].kind!=1) return false;
        }
        for(int j=0;j<n;++j) ops[pairs[2*j]].ink=pairs[2*j+1];
        layers.patch(*this,pairs,n,2);
        return true;
    }

    void redraw()
    {
        if (width() <= 0 || height() <= 0)
            return;
        pendingPress=false;
        renderedMotion=motion;
        if(!prepare(*active)) qFatal("Invalid Blood clock");
        const bool patched=motion && !forceFull && !trace &&
                           ((patchKind==1 && patchSteps()) ||
                            (patchKind==2 && patchRecords<160>(active->api.ui_dial_patch)) ||
                            (patchKind==3 && patchRecords<3>(active->api.ui_toggle_patch)));
        if(!patched && !active->render(*this,size())) qFatal("Invalid Blood frame");
        const auto more=active->api.ui_animating(active->id);
        if(!active->ok() || more<0 || more>1) qFatal("Invalid animation status");
#ifdef BQT_TEST
        if(previewTime<0)
#endif
            clock.request(motion && more);
        if(!motion || !more) patchKind=0;
        else if(!patched) {
            patchKind=active->api.ui_patch_kind(active->id);
            if(!active->ok()) qFatal("Invalid motion patch mode");
        }
        if(patched) update();
        else publish();
    }

    void geometryChange(const QRectF& now, const QRectF& before) override
    {
        QQuickItem::geometryChange(now, before);
        if (now.size() != before.size()) {
            patchKind=0;
            redraw();
        }
    }

    void send(Input kind, QPointF pos = {})
    {
        patchKind=0;
        const int result = active->api.ui_input(active->id, kind, pos.x(), pos.y());
        if(!active->ok()) qFatal("Input handler trapped");
        if (result < 0 || result > 2)
            qFatal("ui_input returned invalid status %d", result);
        if (result == 2 && down && !repeat.isActive())
            repeat.start(440);
        if (!result) return;
        // Only a visual change may wait for polish. Drags and sliders can
        // modify the model and hit regions on press, so render them now.
        if(kind==Press && count>0 && renderedMotion==motion && !trace && !forceFull) {
            const bool paintOnly=active->api.ui_paint_only(active->id);
            if(!active->ok()) qFatal("Invalid press state");
            if(paintOnly) {
                pendingPress=true;
                polish();
                return;
            }
        }
        redraw();
    }

    void cancel()
    {
        repeat.stop();
        down = false;
        send(Cancel, pointer);
    }

#ifdef BQT_SHOWCASE
    bool edgeGesture=false;
#endif
    void mousePressEvent(QMouseEvent* e) override
    {
#ifdef BQT_SHOWCASE
        edgeGesture=e->position().y()<=10 && ui_navigate(active->id,5)==1;
        if(edgeGesture) { e->accept();return; }
#endif
        forceActiveFocus(Qt::MouseFocusReason);
        down = true;
        pointer = e->position();
        send(Press, pointer);
        e->accept();
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        pointer = e->position();
        if (down)
            send(Move, pointer);
    }

    void mouseReleaseEvent(QMouseEvent* e) override
    {
#ifdef BQT_SHOWCASE
        if(edgeGesture) {
            edgeGesture=false;
            if(e->position().y()>=64 && ui_navigate(active->id,1)==0) {
                patchKind=0;
                redraw();
            }
            e->accept();
            return;
        }
#endif
        if (!down)
            return;
        down = false;
        repeat.stop();
        send(Release, e->position());
    }

    void mouseUngrabEvent() override { if (down) cancel(); }
    void hoverEnterEvent(QHoverEvent* e) override { send(Hover, e->position()); }
    void hoverMoveEvent(QHoverEvent* e) override { send(Hover, e->position()); }
    void hoverLeaveEvent(QHoverEvent*) override { send(Hover, {-1, -1}); }

    void keyPressEvent(QKeyEvent* e) override
    {
#ifdef BQT_SHOWCASE
        int nav=-1;
        if(e->key()==Qt::Key_Escape) nav=0;
        if(e->modifiers()&Qt::ControlModifier) {
            if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter) nav=1;
            if(e->key()==Qt::Key_Left) nav=2;
            if(e->key()==Qt::Key_Right) nav=3;
        }
        if(nav>=0) {
            e->accept();
            if(e->isAutoRepeat())return;
            if(down)cancel();
            if(ui_navigate(active->id,nav)<0 || !active->ok())qFatal("Navigation failed");
            patchKind=0;
            redraw();
            return;
        }
#endif
        switch (e->key()) {
        case Qt::Key_Tab: send(e->modifiers() & Qt::ShiftModifier ? Previous : Next); break;
        case Qt::Key_Backtab: send(Previous); break;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter: if (!e->isAutoRepeat()) send(Activate); break;
        case Qt::Key_Left:
        case Qt::Key_Down: send(Decrease); break;
        case Qt::Key_Right:
        case Qt::Key_Up: send(Increase); break;
        default: e->ignore(); return;
        }
        e->accept();
    }
};

#ifdef BQT_TEST
#include "checks.hpp"
#endif

int main(int argc, char** argv)
{
    QGuiApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents);
    QGuiApplication app(argc, argv);
    QQuickWindow window;
    auto initial=std::make_unique<Instance>();
#ifdef BQT_DEV
    const auto args=app.arguments();
    if(args.size()!=4 || !initial->open(args[3]+"/initial.dylib")) return 2;
#else
    if(!initial->open()) return 2;
#endif
#ifdef BQT_SHOWCASE
    const auto args=app.arguments();
    const bool present=args.contains("--present");
    const int demo=args.indexOf(present ? "--present" : "--demo");
    const bool remember=!args.contains("--snapshot") && !qEnvironmentVariableIsSet("BQT_EPHEMERAL");
    if(remember) ShowcaseSession::load(initial->id);
    if(demo>0) {
        bool ok=false;
        int number=args.value(demo+1).toInt(&ok);
        if(!ok || !ui_start_demo(initial->id,number) || !initial->ok()) {
            qWarning("Use --demo with a number from 1 to 20");
            return 2;
        }
        if(present) {
            if(ui_navigate(initial->id,1)!=1) return 2;
            initial->initial={1120,644};
            initial->minimum={896,515};
            window.setTitle("BloodQt");
        }
    }
#endif
    if(window.title().isEmpty()) window.setTitle(initial->title);
    window.setMinimumSize(initial->minimum);
    window.resize(initial->initial.expandedTo(initial->minimum));
    Canvas canvas(window,std::move(initial));
#if defined(BQT_SHOWCASE) && !defined(BQT_TEST)
    if(remember) QObject::connect(&app,&QCoreApplication::aboutToQuit,&canvas,
        [&canvas]{ ShowcaseSession::save(canvas.handle()); });
#endif
#ifdef BQT_TEST
    if (qEnvironmentVariableIsSet("BQT_REQUIRE_METAL")) {
        window.setFlag(Qt::FramelessWindowHint);
        window.setFlag(Qt::WindowTransparentForInput);
        window.setFlag(Qt::WindowDoesNotAcceptFocus);
        window.setFlag(Qt::WindowStaysOnBottomHint);
    }
#endif
    window.show();
#ifdef BQT_DEV
    ReloadWatcher watcher(args[1],args[2],args[3],[&](const QString& path) {
        const bool good=canvas.install(path);
#ifdef BQT_DEV_TEST
        if(good) canvas.reportLabels();
#endif
        return good;
    },nullptr);
#ifdef BQT_DEV_TEST
    QTest::qWait(100);
    const auto pos=qEnvironmentVariable("BQT_TEST_POINT","320,250").split(',');
    QTest::mouseClick(&window,Qt::LeftButton,Qt::NoModifier,{pos[0].toInt(),pos[1].toInt()});
    canvas.reportLabels();
    QTimer stop;
    QObject::connect(&stop,&QTimer::timeout,&app,[&]{
        if(QFile::exists(qEnvironmentVariable("BQT_CACHE")+"/stop")) app.quit();
    });
    stop.start(100);
#endif
#endif
#ifdef BQT_TEST
    return runTests(window, canvas, app.arguments());
#else
    const int snapshot = app.arguments().indexOf("--snapshot");
    if (snapshot > 0) {
        if (snapshot+1 >= app.arguments().size()) return 2;
        const auto path = app.arguments().at(snapshot+1);
        QTimer::singleShot(200, &window, [&app, &window, path] {
            const auto frame = window.grabWindow();
            app.exit(!frame.isNull() && frame.save(path) ? 0 : 1);
        });
    }
    return app.exec();
#endif
}
