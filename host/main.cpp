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
#include <QtGui/QWheelEvent>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <cstring>
#include <vector>
#include "runtime.hpp"
#include "editor.hpp"
#include "accessibility.hpp"
#include <QtGui/QContextMenuEvent>
#include "tiles.hpp"
#include "gpu.hpp"
#include "layers.hpp"
#include "clock.hpp"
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
    friend struct NativeFocusProbe;
#endif
public:
    Canvas(QQuickWindow& win, std::unique_ptr<Instance> initial)
        : QQuickItem(win.contentItem()), active(std::move(initial))
    {
        initialClear=win.color();
        setFlag(ItemHasContents, true);

        // Qt synthesizes left mouse events for the first unhandled touch.
        setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
        editor.onEdit=[this](const QString& value) {
            const auto utf8=value.toUtf8();
            const int result=active->api.ui_text(active->id,field.id,
                reinterpret_cast<const uint8_t*>(utf8.constData()),utf8.size());
            if(!acceptResult(result)) syncDesktop();
        };
        editor.onSelection=[this]{access.selectionChanged();};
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

    const QVector<DesktopControl>& controls() const { return snapshot.items; }
    uint64_t handle() const { return active->id; }
    tiles::Stats stats() const { return layers.sum(last); }

#ifdef BQT_DEV
    // A bad build, trap, ABI mismatch or incompatible model leaves the window,
    // its live controls and its previous executable generation in place.
    bool install(const QString& path) {
        auto next=std::make_unique<Instance>();
        Frame candidate;
        SemanticSnapshot nextControls;
        if(!next->open(path) || !next->restoreFrom(*active) ||
           !prepare(*next) || !next->render(candidate,size()) || !candidate.valid() || !nextControls.read(*next)) {
            qWarning("Candidate could not restore state or produce a valid frame. Keeping current UI.");
            return false;
        }
        const int more=next->api.ui_animating(next->id);
        if(!next->ok() || more<0 || more>1) return false;
        clock.request(false); repeat.stop(); down=false; wheelDelta=0;
        patchKind=0;
        pendingPress=false;
        renderedMotion=motion;
        editor.reset();
        field={};
        selecting=false;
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
    SemanticSnapshot snapshot;
    LineEditor editor{this};
    DesktopKey field;
    bool editing=false, selecting=false;
    Accessibility access{this,&editor,[this](DesktopKey key,int kind,int value) {
        if(down) cancel();
        return acceptResult(active->api.ui_action(active->id,key.id,key.role,key.part,kind,value));
    }};
    bool acceptResult(int status) {
        if(!active->ok() || status<0 || status>1) qFatal("Invalid desktop input status");
        if(!status) return false;
        patchKind=0;
        redraw();
        return true;
    }
    bool desktop(int kind,QPointF pos={},qreal delta=0) {
        return acceptResult(active->api.ui_desktop(active->id,kind,pos.x(),pos.y(),delta));
    }
    void syncDesktop() {
        if(!snapshot.read(*active)) qFatal("Invalid control snapshot");
        const DesktopControl* search=nullptr;
        for(const auto& item:controls())
            if(item.key.role==10 && !item.offscreen && (!search || item.focused)) search=&item;
        editing=search && search->enabled && search->focused;
        setFlag(ItemAcceptsInputMethod,editing);
        if(search) {
            if(field!=search->key) editor.reset();
            field=search->key;
            editorPlaceholder=search->placeholder;
            editor.sync(search->box,search->text,search->placeholder,editing);
        } else if(field.id) {
            // Keep the underlying query visible while the popup owns input.
            if(!controls().isEmpty() && controls().first().key.role==11) {
                const QRectF box(editor.position(),editor.size());
                editor.sync(box,editor.text(),editorPlaceholder,false);
                if(box.intersects(controls().first().box)) editor.setVisible(false);
            } else {
                field={};
                editor.reset();
            }
        }
        if(!editing) selecting=false;
        access.sync(controls());
    }
    QString editorPlaceholder;
    tiles::Stats last;
    gpu::Layers layers;
#ifdef BQT_DEV
    int duplicateId=0;
#endif
    QColor initialClear;
    int prefixStart=0;
    void updateClear() {
        // A full, opaque, square-corner root fill is exactly the render
        // pass clear. Let Metal clear the attachment instead of shading an
        // extra full-screen quad. Preserve every Blood record for diffing.
        auto* w=window();
        if(!w) return;
        prefixStart=0;
        if(!useTiles && layers.prefix>0 && layers.metalEnabled(w)) {
            const auto& op=ops.front();
            if(op.kind==1 && (op.ink>>24)==255 && op.a==0 && op.x==0 && op.y==0 &&
               op.w==width() && op.h==height() && size()==QSizeF(w->size())) prefixStart=1;
        }
        const auto color=prefixStart ? QColor::fromRgba(ops.front().ink) : initialClear;
        if(w->color()!=color) w->setColor(color);
    }
    void publish() {
#ifdef BQT_DEV
        const int id=active->api.ui_work(active->id,7);
        if(!active->ok()) qFatal("Cannot inspect control IDs");
        if(id>0 && id!=duplicateId)
            qWarning("Duplicate control ID %d. Assign each control a unique positive ID.",id);
        duplicateId=id;
#endif
        if(trace) qInfo("BQT_LAYOUT %d visits, %d reused, %d rebuilt, %d replayed commands, %d view builds",
                        active->api.ui_work(active->id,0),active->api.ui_work(active->id,1),
                        active->api.ui_work(active->id,2),active->api.ui_work(active->id,3),
                        active->api.ui_work(active->id,5));
        layers.submit(*this,*active,*this,useTiles,forceFull);
        updateClear();
        syncDesktop();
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
                 Next, Previous, Activate, Decrease, Increase,
                 PageUp, PageDown, WheelUp, WheelDown, WheelProbe, Minimum, Maximum };
    QTimer repeat;
    QPointF pointer;
    QPointF wheelPosition;
    int wheelDelta=0;
    bool wheelPixels=false;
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
        // Layout can retire a held stepper (e.g. on its last increment).
        // Do not keep waking the event loop or release onto a replacement.
        if(!patched && repeat.isActive()) {
            const int captured=active->api.ui_work(active->id,6);
            if(!active->ok() || captured<0 || captured>1) qFatal("Invalid repeat state");
            if(!captured) {
                repeat.stop();
                down=false;
            }
        }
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
            wheelDelta=0;
            redraw();
        }
    }

    bool send(Input kind, QPointF pos = {})
    {
        if (kind!=WheelProbe) patchKind=0;
        const int result = active->api.ui_input(active->id, kind, pos.x(), pos.y());
        if(!active->ok()) qFatal("Input handler trapped");
        if (result < 0 || result > 2)
            qFatal("ui_input returned invalid status %d", result);
        if (!result || kind==WheelProbe) return result!=0;
        if (result == 2 && down && !repeat.isActive())
            repeat.start(440);
        // Only a visual change may wait for polish. Drags and sliders can
        // modify the model and hit regions on press, so render them now.
        if(kind==Press && count>0 && renderedMotion==motion && !trace && !forceFull &&
           !field.id && (controls().isEmpty() || controls().first().key.role!=11)) {
            const bool paintOnly=active->api.ui_paint_only(active->id);
            if(!active->ok()) qFatal("Invalid press state");
            if(paintOnly) {
                pendingPress=true;
                polish();
                return true;
            }
        }
        redraw();
        return true;
    }

    void cancel()
    {
        repeat.stop();
        wheelDelta=0;
        down = false;
        selecting=false;
        editor.cancelPreedit();
        send(Cancel, pointer);
    }

    void inputMethodEvent(QInputMethodEvent* e) override {
        if(editing) editor.ime(e);
        else e->ignore();
    }
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override {
        return editing ? editor.query(query) : QQuickItem::inputMethodQuery(query);
    }
    bool event(QEvent* event) override {
        if(event->type()==QEvent::ContextMenu && !down) {
            auto *e=static_cast<QContextMenuEvent*>(event);
            if((!controls().isEmpty() && controls().first().key.role==11) ||
               (e->reason()==QContextMenuEvent::Keyboard ? desktop(2) : desktop(1,e->pos()))) {
                e->accept();
                return true;
            }
        }
        return QQuickItem::event(event);
    }
    void mousePressEvent(QMouseEvent* e) override
    {
        if(e->button()==Qt::RightButton && !down) {
            e->setAccepted(desktop(1,e->position()));
            return;
        }
        if (e->button()!=Qt::LeftButton || down) { e->ignore(); return; }
        wheelDelta=0;
        down = true;
        pointer = e->position();
        if (!send(Press, pointer)) {
            down=false;
            e->ignore();
            return;
        }
        forceActiveFocus(Qt::MouseFocusReason);
        if(field.id && QRectF(editor.position(),editor.size()).contains(pointer)) {
            selecting=editing;
            if(selecting) editor.press(pointer,e->modifiers().testFlag(Qt::ShiftModifier));
        }
        e->accept();
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        if (!down) { e->ignore(); return; }
        pointer = e->position();
        if(selecting) editor.drag(pointer);
        else send(Move, pointer);
        e->accept();
    }

    void mouseReleaseEvent(QMouseEvent* e) override
    {
        if (!down || e->button()!=Qt::LeftButton) { e->ignore(); return; }
        down = false;
        repeat.stop();
        selecting=false;
        send(Release, e->position());
        e->accept();
    }

    void focusOutEvent(QFocusEvent* e) override {
        cancel();
        QQuickItem::focusOutEvent(e);
    }
    void mouseUngrabEvent() override { if (down) cancel(); }
    void hoverEnterEvent(QHoverEvent* e) override { send(Hover, e->position()); }
    void hoverMoveEvent(QHoverEvent* e) override { send(Hover, e->position()); }
    void hoverLeaveEvent(QHoverEvent*) override { wheelDelta=0; send(Hover, {-1, -1}); }

    void wheelEvent(QWheelEvent* e) override
    {
        e->ignore();
        // A page is a discrete step. Keep partial notches only within one
        // gesture at one target, never combine pixel and angle units.
        const bool pixels=!e->pixelDelta().isNull();
        const QPoint delta=pixels ? e->pixelDelta() : e->angleDelta();
        if (e->phase()==Qt::ScrollBegin || wheelPosition!=e->position() ||
            wheelPixels!=pixels || (wheelDelta<0)!=(delta.y()<0))
            wheelDelta=0;
        if (down || e->modifiers()!=Qt::NoModifier ||
            std::abs(qint64(delta.x()))>std::abs(qint64(delta.y()))) {
            wheelDelta=0;
            return;
        }
        const qreal units=pixels ? 1. : QGuiApplication::styleHints()->wheelScrollLines()*20./120.;
        if(delta.y() && desktop(5,e->position(),-qreal(delta.y())*units)) {
            wheelDelta=0;
            e->accept();
            return;
        }
        if(!send(WheelProbe,e->position())) {
            wheelDelta=0;
            return;
        }
        if (!delta.y()) {
            if(e->phase()==Qt::ScrollBegin || e->phase()==Qt::ScrollEnd) {
                wheelDelta=0;
                e->accept();
            }
            return;
        }
        wheelPosition=e->position();
        wheelPixels=pixels;
        const qint64 total=qint64(wheelDelta)+delta.y();
        wheelDelta=e->phase()==Qt::ScrollEnd ? 0 : int(total%120);
        // Qt has already applied the user's scrolling direction. At most
        // one page per update keeps a high-speed flick controllable.
        if (std::abs(total)<120 || send(total>0 ? WheelUp : WheelDown,wheelPosition))
            e->accept();
    }

    void keyPressEvent(QKeyEvent* e) override
    {
        e->ignore();
        const auto modifiers=e->modifiers() & ~Qt::KeypadModifier;
        if(!down && e->matches(QKeySequence::Find) && desktop(4)) {
            if(editing) editor.selectAll();
            e->accept();
            return;
        }
        if(!down && ((modifiers==Qt::ShiftModifier && e->key()==Qt::Key_F10) ||
                    (modifiers==Qt::NoModifier && e->key()==Qt::Key_Menu))) {
            e->setAccepted(desktop(2));
            return;
        }
        if(editing && !down && editor.key(e)) { e->accept(); return; }
        if(editing && down && e->key()!=Qt::Key_Escape) return;
        const bool reverse=modifiers==Qt::ShiftModifier &&
                           (e->key()==Qt::Key_Tab || e->key()==Qt::Key_Backtab);
        if(modifiers!=Qt::NoModifier && !reverse) return;
        Input input;
        switch (e->key()) {
        case Qt::Key_Escape:
            if(down) { cancel(); e->accept(); }
            else if(desktop(3) || (editing && (editor.cancelPreedit() ||
                    (!editor.text().isEmpty() && editor.replace(0,editor.text().size(),{}))))) e->accept();
            return;
        case Qt::Key_Tab: input=reverse ? Previous : Next; break;
        case Qt::Key_Backtab: input=Previous; break;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if(e->isAutoRepeat() || down) return;
            input=Activate;
            break;
        case Qt::Key_Left:
        case Qt::Key_Down: input=Decrease; break;
        case Qt::Key_Right:
        case Qt::Key_Up: input=Increase; break;
        case Qt::Key_PageUp: input=PageUp; break;
        case Qt::Key_PageDown: input=PageDown; break;
        case Qt::Key_Home: input=Minimum; break;
        case Qt::Key_End: input=Maximum; break;
        default: return;
        }
        wheelDelta=0;
        if(down) cancel();
        if(send(input)) e->accept();
    }
};

#ifdef BQT_METAL_TEST
#include "metal.hpp"
using RenderTestWindow = MetalTestWindow;
#elif defined(BQT_GL_TEST)
#include "opengl.hpp"
using RenderTestWindow = OpenGLTestWindow;
#endif
#if defined(BQT_METAL_TEST) || defined(BQT_GL_TEST)
#define BQT_RENDER_CONTROL_TEST
#endif
static const char* backendName(QSGRendererInterface::GraphicsApi api) {
    switch(api) {
    case QSGRendererInterface::Software: return "Software";
    case QSGRendererInterface::Metal: return "Metal";
    case QSGRendererInterface::OpenGL: return "OpenGL";
    case QSGRendererInterface::Vulkan: return "Vulkan";
    case QSGRendererInterface::Direct3D11: return "Direct3D11";
    case QSGRendererInterface::Direct3D12: return "Direct3D12";
    case QSGRendererInterface::Null: return "Null";
    default: return "Unknown";
    }
}

#ifdef BQT_TEST
#include "checks.hpp"
#endif

int main(int argc, char** argv)
{
    QGuiApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents);
    bool isolate=false;
#if defined(BQT_TEST) || defined(BQT_DEV_TEST)
    QCoreApplication::setAttribute(Qt::AA_PluginApplication);
#ifndef BQT_GL_TEST
    isolate=true;
#endif
#elif defined(Q_OS_MACOS)
    // Snapshots are unattended. Never create a Cocoa window, even when a
    // caller forgot to select the headless platform in its environment.
    for(int i=1;i<argc;++i) if(!std::strcmp(argv[i],"--snapshot")) {
        isolate=true;
        QCoreApplication::setAttribute(Qt::AA_PluginApplication);
        qputenv("QT_QUICK_BACKEND","software");
    }
#endif
    if(isolate) qputenv("QT_QPA_PLATFORM","offscreen");
    QGuiApplication app(argc, argv);
    if(isolate && app.platformName()!="offscreen") return 2;
#ifdef BQT_RENDER_CONTROL_TEST
#ifdef BQT_METAL_TEST
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Metal);
#else
    if(app.platformName()!="xcb" && app.platformName()!="wayland") {
        qCritical("The OpenGL test needs an X11 or Wayland connection");
        return 2;
    }
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
#endif
    QQuickRenderControl driver;
    RenderTestWindow window(driver);
#else
    QQuickWindow window;
#endif
#ifndef BQT_TEST
    QObject::connect(&window,&QQuickWindow::sceneGraphInitialized,&window,[&window] {
        qInfo("BQT_RENDER platform=%s backend=%s Qt=%s",qPrintable(QGuiApplication::platformName()),
              backendName(window.rendererInterface()->graphicsApi()),qVersion());
    },Qt::DirectConnection);
#endif
    auto initial=std::make_unique<Instance>();
#ifdef BQT_DEV
    const auto args=app.arguments();
    if(args.size()!=4 || !initial->open(args[3]+"/initial.dylib")) return 2;
#else
    if(!initial->open()) return 2;
#endif
    window.setTitle(initial->title);
    window.setMinimumSize(initial->minimum);
#ifdef BQT_RENDER_CONTROL_TEST
    window.fit(initial->initial.expandedTo(initial->minimum));
#else
    window.resize(initial->initial.expandedTo(initial->minimum));
#endif
    Canvas canvas(window,std::move(initial));
#ifndef BQT_RENDER_CONTROL_TEST
    window.show();
#endif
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
