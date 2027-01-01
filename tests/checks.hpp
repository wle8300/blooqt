#pragma once
#include <QtTest/QTest>
#include <QtGui/QImage>
#include <QtCore/QDebug>
#include <QtCore/QDir>
#include <cmath>
#include <cstdlib>

static void require(bool condition, const char *description) {
    if (!condition) {
        qCritical() << "Failed:" << description;
        std::exit(2);
    }
}

#include "tiles.hpp"
#include "clip.hpp"
#include "retained.hpp"
#include "mesh_checks.hpp"
#include "direct_checks.hpp"
#include "layer_plan_checks.hpp"

static QImage testFrame(QQuickWindow& win) {
#ifdef BQT_RENDER_CONTROL_TEST
    return static_cast<RenderTestWindow&>(win).capture();
#else
    return win.grabWindow();
#endif
}

static void testResize(QQuickWindow& win, QSize size) {
#ifdef BQT_RENDER_CONTROL_TEST
    static_cast<RenderTestWindow&>(win).fit(size);
#else
    win.resize(size);
#endif
}

// Inspect the submitted frame, then compare incremental output against an explicit redraw.
struct FrameProbe {
    static void checkRepaint(QQuickWindow& win, Canvas& c, const char* description) {
        // The render control submits pending scene updates on capture.
        auto updated = [&](quint64 serial) {
            QTest::qWait(30);
            auto capture=testFrame(win);
            require(c.stats().serial > serial && !capture.isNull(),"render completed");
            return capture;
        };
        QTest::qWait(45);
        const auto before=testFrame(win);
        const auto partial=c.stats();
        if(partial.native)
            qInfo("BQT_MEASURE %s at %gx, %d/%d nodes, %lld vertex bytes, %d labels",
                  description,win.effectiveDevicePixelRatio(),partial.changed,partial.total,
                  partial.vertexBytes,partial.labels);
        else
            qInfo("BQT_MEASURE %s at %gx, %d/%d tiles, %lld/%lld pixel bytes",description,
                  win.effectiveDevicePixelRatio(),partial.changed,partial.total,partial.bytes,partial.potential);
        if(c.forceFull) return;
        require(partial.changed>0 && partial.changed<partial.total,"only some nodes updated");
        require(partial.native ? (partial.bytes==0 && partial.vertexBytes>0) :
                partial.bytes<partial.potential,"incremental payload");
        const auto serial=c.stats().serial;
        c.forceFull=true;
        c.publish();
        const auto after=updated(serial);
        require(c.stats().changed==partial.total,"forced full redraw");
        c.forceFull=false;
        if(after!=before){
            QRect diff; int n=0;
            for(int y=0;y<after.height();++y) for(int x=0;x<after.width();++x)
                if(after.pixel(x,y)!=before.pixel(x,y)){
                    if(n<5) qInfo()<<x<<y<<Qt::hex<<before.pixel(x,y)<<after.pixel(x,y);
                    diff|=QRect(x,y,1,1); ++n;
                }
            qWarning()<<"Mismatched pixels"<<n<<diff;
        }
        require(after==before,"partial and full Qt frames match");
        const auto again=c.stats().serial;
        c.publish();
        updated(again);
        require(!c.stats().changed && !c.stats().bytes && !c.stats().vertexBytes && !c.stats().labels && !c.stats().painted,
                "unchanged frame reuses all textures");
    }

    static void pressCheck(Canvas& c) {
        if(c.forceFull || c.trace || qEnvironmentVariableIsSet("BQT_FULL_LAYOUT")) return;
        const QPointF fan{681,564}, key{320,420};
        auto color=[&](uint32_t ink) {
            return std::any_of(c.ops.begin(),c.ops.begin()+c.count,[&](auto& op){ return op.ink==ink; });
        };
        // Both events arrive before the next Qt polish pass. There must
        // already be a final frame, and polish must not compose another.
        c.send(Canvas::Press,fan);
        require(c.pendingPress && !color(0xfff1faff),"visual press waits for polish");
        c.send(Canvas::Release,fan);
        require(!c.pendingPress && labels(c)[9]=="4","same-frame tap settles synchronously");
        c.ensurePolished();
        require(checked(ui_work(c.handle(),5))==1,"no redundant redraw after release");
        c.send(Canvas::Press,{605,564});
        c.send(Canvas::Release,{605,564});
        require(labels(c)[9]=="3","restore fan");
        c.send(Canvas::Press,fan);
        c.ensurePolished();
        require(!c.pendingPress && color(0xfff1faff),"fan press visible at first frame");
        c.cancel();
        require(labels(c)[9]=="3" && !color(0xfff1faff),"cancel clears pressed ink");
        c.send(Canvas::Press,key);
        require(c.pendingPress,"repeat button press defers only painting");
        c.ensurePolished();
        require(color(0xff445260),"step button shows its pressed state");
        c.send(Canvas::Release,{0,0});
        require(labels(c)[3]=="20.5" && !color(0xff445260),"release outside cancels");
        c.send(Canvas::Press,{152,180});
        require(!c.pendingPress && checked(ui_work(c.handle(),5))==1,
                "direct dial press routes and renders synchronously");
        c.send(Canvas::Release,{152,180});
        require(labels(c)[3]=="20.5","pressing current dial value preserves temperature");
        c.send(Canvas::Press,fan);
        c.cancel();
        c.ensurePolished();
        require(!c.pendingPress && !color(0xfff1faff),"cancel before polish retires visual state");
        qInfo()<<"Same-frame taps, held feedback, cancellation and direct input passed";
    }

    // Exercise the real Qt animation driver independent of the fixed-step capture.
    static void motionCheck(QQuickWindow& win,Canvas& c) {
        c.motion=true;
        c.redraw();
        auto step=[&](int x) { QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{x,420}); };
        auto arc=[&]{
            for(int i=0;i<c.count;++i)
                if(c.ops[i].kind==4 && c.ops[i].ink==0xff79e1ff) return c.ops[i].c;
            return -1.0;
        };
        auto running=[&]{return c.clock.state()==QAbstractAnimation::Running;};
        const auto initial=arc();
        require(initial>0 && !running(),"settled initial dial");
        step(320);
        require(running() && labels(c)[3]=="21.0","transition starts with immediate model update");
        require(QTest::qWaitFor([&]{return arc()>initial && arc()<initial+9;},500),"intermediate dial angle");
        step(220);
        require(labels(c)[3]=="20.5","retarget model");
        require(QTest::qWaitFor([&]{return !running();},1200) && arc()==initial,"retarget and sleep");
        c.motion=false;
        step(320);
        require(!running() && arc()>initial,"reduced motion");
        step(220);
        require(!running() && arc()==initial,"restore driver");
        qInfo()<<"Qt motion, interruption, idle and reduced motion passed";
    }

    // Optional deterministic 60 Hz capture of real scene graph frames.
    static void preview(QQuickWindow& win,Canvas& c,const QString& path) {
        QDir folder(path);
        require(folder.mkpath("."),"preview folder");
        c.motion=true;
        auto tap=[&](int x,int y) { QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{x,y}); };
        const double start=c.clock.milliseconds()+10;
        for(int i=0;i<390;++i) {
            c.previewTime=start+i*(1000./60);
            switch(i) {
            case 24: tap(836,564); break;
            case 61: tap(320,420); break;
            case 86: tap(320,420); break;
            case 110: tap(320,420); break;
            case 150: tap(910,50); break;
            case 182: tap(220,420); break;
            case 204: tap(220,420); break;
            case 229: tap(451,564); break;
            case 265: tap(910,50); break;
            case 294: tap(780,420); break;
            case 315: tap(780,420); break;
            case 336: tap(780,420); break;
            case 356: tap(605,564); break;
            }
            c.redraw();
            require(testFrame(win).save(folder.filePath(QString("%1.png").arg(i,4,10,QChar('0')))),
                    "save preview");
        }
    }

    static QStringList labels(const Canvas& c) {
        return labels(static_cast<const Frame&>(c));
    }
    static QStringList labels(const Frame& c) {
        QStringList out;
        require(c.count > 0 && size_t(c.count) <= c.ops.size(), "display list size");
        for (int i = 0; i < c.count; ++i) {
            const Op& op = c.ops[i];
            if (op.kind != 5) continue;
            require(op.offset >= 0 && op.length >= 0 &&
                    size_t(op.offset + op.length) <= c.text.size(), "text bounds");
            out << QString::fromUtf8(reinterpret_cast<const char*>(c.text.data()+op.offset), op.length);
        }
        return out;
    }
};

#include "native_focus.hpp"
#include "preferences.hpp"
#include "editor.hpp"
#include "accessibility.hpp"

static void exerciseCabin(QQuickWindow& win, Canvas& canvas, const QSize size) {
    testResize(win,size);
    QTest::qWait(70);
    require(canvas.size().toSize() == size, "canvas follows window size");
    auto check = [&](int d, int p, int f) {
        const auto actual = FrameProbe::labels(canvas);
        const auto temp = [](int n) { return QString::number(n/2.0, 'f', 1); };
        if (actual.size() != 10 || actual[3] != temp(d) || actual[6] != temp(p)
            || actual[9] != (f ? QString::number(f) : QStringLiteral("Off"))) {
            qCritical() << "Expected temperatures in half-degrees and fan" << d << p << f
                        << "at size" << size << "but saw" << actual;
            std::exit(2);
        }
    };
    auto point = [&](double x, double y) { return QPoint(qRound(x*size.width()), qRound(y*size.height())); };
    auto click = [&](double x, double y) {
        QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,point(x,y));
        QGuiApplication::processEvents();
    };
    const QImage before = testFrame(win);
    click(0.32,0.675);
    FrameProbe::checkRepaint(win,canvas,"driver dial");
    click(0.68,0.675);
    check(42,45,3);
    QTest::qWait(30);
    require(testFrame(win) != before, "state change visibly redraws window");
    click(0.91,0.08);
    check(42,42,3);
    FrameProbe::checkRepaint(win,canvas,"Sync toggle");
    click(0.78,0.675);
    check(43,43,3);
    click(0.91,0.08);
    click(0.22,0.675);
    check(42,43,3);

    // Releasing away from a button must not commit the tap.
    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,point(0.32,0.675));
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,point(0.5,0.52));
    check(42,43,3);
    for (int i = 1; i <= 6; ++i) {
        click(0.412 + (i-0.5)*0.077,0.91);
        check(42,43,i);
    }
    for (int i=0; i<7; ++i) click(0.366,0.91);
    check(42,43,0);
    for (int i=0; i<7; ++i) click(0.92,0.91);
    check(42,43,6);
    click(0.605,0.91);
    check(42,43,3);

    auto *device = QTest::createTouchDevice();
    auto drag = [&](double cx) {
        auto finger = QTest::touchEvent(&win, device, false);
        auto pos = [&](double t) {
            const double angle=(t-0.5)*4.39822971502571;
            return point(cx + 0.158*std::sin(angle),0.48-0.255*std::cos(angle));
        };
        finger.press(0,pos(0),&win).commit();
        QTest::qWait(20);
        check(cx < 0.5 ? 32 : 60, cx < 0.5 ? 43 : 32,3);
        for(int i=1;i<=10;++i) {
            finger.move(0,pos(i/10.0),&win).commit();
            // A manual render loop must flush queued touch motion explicitly.
            require(!testFrame(win).isNull(),"dial drag frame");
            const int target=qRound(32+i*2.8);
            require(QTest::qWaitFor([&]{
                auto labels=FrameProbe::labels(canvas);
                return qRound(2*labels[cx<0.5?3:6].toDouble())==target;
            },1000),"dial follows touch");
        }
        finger.release(0,pos(1),&win).commit();
        QTest::qWait(20);
        check(60,cx<0.5 ? 43 : 60,3);
    };
    drag(0.27); drag(0.73);
    click(0.32,0.675); click(0.78,0.675);
    check(60,60,3);
    // Keyboard traversal and a synchronized decrement, then restore the starting values.
    click(0.02,0.02); // Start outside all controls, independent of either dial's focus.
    QTest::keyClick(&win,Qt::Key_Tab);
    QTest::keyClick(&win,Qt::Key_Space);
    QTest::keyClick(&win,Qt::Key_Tab);
    QTest::keyClick(&win,Qt::Key_Left);
    check(59,59,3);
    click(0.91,0.08);
    for(int i=0;i<18;++i) click(0.22,0.675);
    for(int i=0;i<13;++i) click(0.68,0.675);
    check(41,46,3);
    qInfo() << "Click, cancel, segment, bounds, keyboard and touch tests passed" << size;
}

static void exerciseGallery(QQuickWindow& win, Canvas& canvas, QSize size) {
    testResize(win,size);
    QTest::qWait(70);
    require(!testFrame(win).isNull(),"gallery resize presented");
    auto point=[&](int x,int y){return QPoint(qRound(x*size.width()/1080.),qRound(y*size.height()/660.));};
    auto click=[&](int x,int y){QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,point(x,y));};
    auto label=[&](int index){return FrameProbe::labels(canvas).value(index);};
    auto initial=[&]{require(label(3)=="Sine" && label(8)=="333 ms" && label(10)=="0°" &&
                             label(12)=="51%" && label(18)=="72%" && label(20)=="3 Hz","initial signal");};
    initial();
    // Inspect the actual pixels around the thumb, away from labels and the mint track.
    auto ringVisible=[&](const QImage& image) {
        const auto dpr=win.effectiveDevicePixelRatio();
        const QRect thumb(point(975,310)*dpr,point(1027,352)*dpr);
        require(image.rect().contains(thumb),"amplitude thumb in frame");
        int bright=0;
        for(int y=thumb.top();y<=thumb.bottom();++y)
            for(int x=thumb.left();x<=thumb.right();++x) {
                const auto pixel=image.pixel(x,y);
                if(qRed(pixel)>230 && qGreen(pixel)>230 && qBlue(pixel)>230) ++bright;
            }
        return bright>30;
    };
    auto capture=[&](const QString& name) {
        QTest::qWait(35);
        const auto image=testFrame(win);
        const auto path=qEnvironmentVariable("BQT_FOCUS_DIR");
        if(!path.isEmpty() && size==QSize(1080,660)) {
            QDir folder(path);
            require(folder.mkpath(".") && image.save(folder.filePath(name)),"save focus evidence");
        }
        return image;
    };
    click(1010,331);
    require(label(18)=="100%" && label(20)=="3 Hz","click maximum amplitude");
    require(!ringVisible(capture("click.png")),"pointer focus hides keyboard ring");
    QTest::keyClick(&win,Qt::Key_Left);
    const auto afterLeft=capture("left.png");
    require(label(18)=="99%" && label(20)=="3 Hz","Left after click adjusts only amplitude without Tab");
    require(ringVisible(afterLeft),"Left reveals keyboard focus on amplitude");
    QTest::mouseMove(&win,point(834,421));
    QTest::qWait(35);
    require(ringVisible(testFrame(win)),"hover over frequency keeps amplitude ring");
    QTest::keyClick(&win,Qt::Key_Right);
    require(label(18)=="100%" && label(20)=="3 Hz","hover leaves keyboard target intact");
    click(974,62);
    initial();

    // Test both traversal directions independently of the click-to-focus path.
    click(12,12);
    for(int i=0;i<5;++i) QTest::keyClick(&win,Qt::Key_Tab);
    QTest::keyClick(&win,Qt::Key_Right);
    require(label(18)=="73%" && label(20)=="3 Hz","Tab reaches amplitude from the start");
    click(12,12);
    QTest::keyClick(&win,Qt::Key_Tab,Qt::ShiftModifier);
    QTest::keyClick(&win,Qt::Key_Space);
    require(label(10)=="180°","Shift-Tab starts at the last control");
    QTest::keyClick(&win,Qt::Key_Backtab);
    QTest::keyClick(&win,Qt::Key_Backtab);
    QTest::keyClick(&win,Qt::Key_Up);
    require(label(18)=="73%" && label(20)=="4 Hz","Backtab reaches frequency");
    QTest::keyClick(&win,Qt::Key_Home);
    require(label(18)=="73%" && label(20)=="1 Hz","Home uses the focused slider's minimum");
    QTest::keyClick(&win,Qt::Key_End);
    require(label(18)=="73%" && label(20)=="9 Hz","End uses the focused slider's maximum");
    for(int i=0;i<3;++i) QTest::keyClick(&win,Qt::Key_Tab);
    QTest::keyClick(&win,Qt::Key_Return);
    initial(); // Tab wrapped around to Reset.
    qInfo()<<"Click to Left, visible focus, hover and bidirectional traversal passed"<<size;

    click(834,218);
    require(label(3)=="Triangle" && label(12)=="42%","triangle selection and RMS");
    QTest::keyClick(&win,Qt::Key_Right);
    require(label(3)=="Square","Right follows the clicked segment");
    QTest::keyClick(&win,Qt::Key_Left);
    require(label(3)=="Triangle","Left keeps focus within the segment group");
    click(955,218);
    require(label(3)=="Square" && label(12)=="72%","square selection and RMS");
    require(!testFrame(win).isNull(),"square shown before amplitude change");
    click(834,331);
    require(label(18)=="50%" && label(12)=="50%","amplitude midpoint");
    FrameProbe::checkRepaint(win,canvas,"amplitude change");
    click(834,421);
    require(label(20)=="5 Hz" && label(8)=="200 ms","frequency midpoint");
    click(700,572);
    require(label(10)=="180°","invert waveform");
    QTest::qWait(60);
    auto grid=testFrame(win);
    click(700,516);
    FrameProbe::checkRepaint(win,canvas,"hide grid");
    auto chart=QRect(point(80,200)*win.effectiveDevicePixelRatio(),point(550,432)*win.effectiveDevicePixelRatio());
    require(grid.copy(chart)!=testFrame(win).copy(chart),"grid visibility");
    auto finger=QTest::touchEvent(&win,QTest::createTouchDevice(),false);
    finger.press(0,point(660,331),&win).commit();
    QTest::qWait(25);
    require(label(18)=="0%","touch slider minimum");
    finger.move(0,point(1020,331),&win).commit();
    require(!testFrame(win).isNull(),"slider drag frame");
    require(QTest::qWaitFor([&]{return label(18)=="100%";},1000),"slider follows touch");
    finger.release(0,point(1020,331),&win).commit();
    QTest::qWait(25);
    require(label(18)=="100%","touch slider maximum");
    QTest::keyClick(&win,Qt::Key_Left);
    require(label(18)=="99%" && label(20)=="5 Hz","Left follows touch focus");
    click(974,62);
    initial();
    qInfo()<<"Gallery interactions passed"<<size;
}

// Exercise the generated C ABI directly before testing Qt event delivery.
// An independently reopened handle must have a fresh model.
static void testCounterLifecycle() {
    auto value=[](uint64_t id) {
        Frame f;
        f.count=checked(ui_frame(id,480,320,f.ops.data(),f.ops.size(),f.text.data(),f.text.size()));
        const auto labels=FrameProbe::labels(f);
        require(labels.size()==4 && labels.last()=="Add one","Counter command stream");
        return labels[1];
    };
    const auto id=checked(ui_open());
    require(id && value(id)=="0","Counter opens at zero");
    require(checked(ui_input(id,1,320,250))==1 && value(id)=="0","press does not increment");
    require(checked(ui_input(id,3,320,250))==1 && value(id)=="1","release increments exactly once");
    require(checked(ui_close(id)),"close Counter");
    const auto reopened=checked(ui_open());
    require(reopened && value(reopened)=="0","Counter reopens at zero");
    require(checked(ui_close(reopened)),"close reopened Counter");
    qInfo("Counter ABI passed: 0 -> 1 -> close -> reopen at 0");
}

#include "graphics.hpp"

static int runTests(QQuickWindow& win, Canvas& canvas, const QStringList& args) {
    testTiles();
    testIndexed();
    testMeshUpdates();
    testDirect();
    testSwitchMesh();
    testLayerPlan();
    require(args.size()==3, "app name, screenshot file");
#ifndef BQT_RENDER_CONTROL_TEST
    require(QTest::qWaitForWindowExposed(&win), "offscreen software surface ready");
#endif
    QTest::qWait(100);
    const auto image = testFrame(win);
    require(!image.isNull(), "Qt frame capture");
    checkGraphics(win,canvas);
    require(image.save(args[2]), "save frame after verifying the renderer");
    checkControlTree(canvas,args[1]);
    if (args[1]=="cabin") {
        if(auto path=qEnvironmentVariable("BQT_PREVIEW_DIR"); !path.isEmpty()){
            FrameProbe::preview(win,canvas,path);
            return 0;
        }
        testRetained();
        FrameProbe::pressCheck(canvas);
        QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{681,564});
        require(FrameProbe::labels(canvas)[9]=="4","fan step");
        FrameProbe::checkRepaint(win,canvas,"fan 3 to 4");
        QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{605,564});
        FrameProbe::motionCheck(win,canvas);
        auto read = [&]{ return FrameProbe::labels(canvas)[3].toDouble(); };
        // Let pointer and hover delivery from the preceding animation drain
        // before beginning a separate, stationary hold at the other button.
        QTest::mouseMove(&win,{320,420});
        QTest::qWait(80);
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, {320,420});
        require(QTest::qWaitFor([&]{return read()>=21.5;},2000),"held button auto-repeats");
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, {320,420});
        const auto final = read();
        QTest::qWait(200);
        require(read()==final, "release stops auto-repeat");
        for(int i=0;i<qRound(2*final-41);++i)
            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, {220,420});
        require(read()==20.5,"reset after hold");
        exerciseNativeFocus(win,canvas);
        exerciseCabin(win,canvas,QSize(1000,620));
        exerciseCabin(win,canvas,QSize(680,420));
        exerciseCabin(win,canvas,QSize(1600,992));
        auto *root=QAccessible::queryAccessibleInterface(&canvas);
        for(int i=0;i<root->childCount();++i) {
            auto *item=root->child(i);
            if(item->role()!=QAccessible::Dial || item->text(QAccessible::Name)!="Driver") continue;
            item->valueInterface()->setCurrentValue(19.5);
            require(FrameProbe::labels(canvas)[3]=="19.5" && item->text(QAccessible::Value)=="19.5 °C",
                    "assistive temperature change converts to half-degree ticks");
        }
    } else if(args[1]=="gallery") {
        exerciseGallery(win,canvas,{1080,660});
        exerciseGallery(win,canvas,{756,462});
    } else if(args[1]=="preferences") {
        testClips(win);
        // Clipboard operations belong exclusively to the isolated platform.
        if(QGuiApplication::platformName()=="offscreen") testEditor(win);
        exercisePreferences(win,canvas);
        exerciseAccessibility(win,canvas);
    } else if(args[1]=="counter") {
        testCounterLifecycle();
        for (int i=1;i<=3;++i) {
            QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{320,250});
            require(FrameProbe::labels(canvas)[1]==QString::number(i), "increment");
        }
        QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{105,250});
        require(FrameProbe::labels(canvas)[1]=="0", "reset");
        QTest::keyClick(&win,Qt::Key_Tab);
        QTest::keyClick(&win,Qt::Key_Return);
        const auto updated=testFrame(win);
        const auto digits=QRectF(100,65,280,145);
        const auto dpr=win.effectiveDevicePixelRatio();
        const QRect region=(QTransform::fromScale(dpr,dpr).mapRect(digits)).toAlignedRect();
        require(FrameProbe::labels(canvas)[1]=="1" && updated.size()==image.size() &&
                updated.copy(region)!=image.copy(region),"keyboard increment redraws the digit");
        QTest::keyClick(&win,Qt::Key_Backtab);
        QTest::keyClick(&win,Qt::Key_Space);
        require(FrameProbe::labels(canvas)[1]=="0","keyboard reset");
    }
    // An independent second instance with a tiny buffer must refuse it safely.
    const auto id = checked(ui_open());
    require(id && id != canvas.handle(), "independent instance");
    Op op{};
    uint8_t byte = 99;
    require(checked(ui_frame(id,1000,620,&op,1,&byte,1)) == -2 && op.kind==0 && byte==99, "short buffer");
    bqt_Access row{};
    require(checked(ui_describe(id,&row,1,&byte,1))==-2 && !row.id && byte==99,
            "short semantic buffers are not partially written");
    if(args[1]=="preferences") {
        const uint8_t letter='a', bad[]={0xc0,0xaf}, newline='\n', nul=0;
        require(!checked(ui_text(id,1,&letter,1)) && checked(ui_desktop(id,4,0,0,0))==1,
                "only a focused field can be edited");
        require(!checked(ui_text(id,2,&letter,1)) && !checked(ui_text(id,1,bad,sizeof bad)) &&
                !checked(ui_text(id,1,&newline,1)) && !checked(ui_text(id,1,&nul,1)),
                "wrong field, invalid UTF-8 and line breaks rejected");
        std::vector<uint8_t> large(4097,'a');
        require(!checked(ui_text(id,1,large.data(),large.size())) && checked(ui_text(id,1,&letter,1))==1,
                "oversized edit rejected without losing the next valid edit");
    }
    require(checked(ui_close(id)), "release handle");
    require(checked(ui_describe(id,&row,1,&byte,1))==-1 && checked(ui_action(id,1,1,0,1,0))==-1,
            "stale accessibility handles rejected");
    require(!checked(ui_close(id)), "stale handle");
    qInfo() << args[1] << "passed";
    return 0;
}
