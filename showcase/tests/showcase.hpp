#pragma once
#include "cases.hpp"
#include <QtCore/QTemporaryDir>
// Use QTest events only on the existing QQuickWindow. The software test
// disables animations so saved and restored models can be compared exactly.
static void exerciseShowcase(QQuickWindow& win, Canvas& canvas, const QString& location) {
    QDir folder(QFileInfo(location).absolutePath()+"/screens");
    require(folder.mkpath("."),"create screenshot directory");
    bool all=true;
#ifdef BQT_SHOWCASE
    QTemporaryDir saved;
    require(saved.isValid(),"isolated workspace");
    const auto path=saved.filePath("session.json");
#endif
    auto point=[&](QPoint p) { return QPoint(qRound(p.x()*win.width()/1120.0),
                                              qRound(p.y()*win.height()/736.0)); };
    auto click=[&](QPoint p) {
        QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,point(p));
        QTest::mouseMove(&win,{5,5});
        QTest::qWait(18);
    };
    auto home=[&]() {
        click({88,38});
        require(FrameProbe::labels(canvas).contains("BloodQt Showcase"),"menu restored");
    };
    auto open=[&](int i) {
        click(tile(i));
        require(FrameProbe::labels(canvas).contains(demos[i].name) &&
                FrameProbe::labels(canvas).contains("Restart"),"routing");
    };
    auto body=[&]() {
        auto screen=win.grabWindow();
        require(!screen.isNull(),"frame rendered");
        const int y=qRound(76*screen.height()/736.0);
        return screen.copy(0,y,screen.width(),screen.height()-y);
    };
    auto matches=[](const QImage& a,const QImage& b) {
        if(a==b)return true;
        QRect bounds;
        int n=0,maxError=0;
        for(int y=0;y<a.height();++y)for(int x=0;x<a.width();++x){
            QRgb p=a.pixel(x,y),q=b.pixel(x,y);
            if(p==q)continue;
            if((x+1)%tiles::Edge) return false;
            ++n;
            bounds|=QRect(x,y,1,1);
            for (int i=0;i<24;i+=8)
                maxError=qMax(maxError,qAbs(int((p>>i)&255)-int((q>>i)&255)));
        }
        // QPainter can round antialiased edges differently at the right
        // boundary of a 128 px clip. The drawing commands must match exactly.
        qInfo()<<"Tile boundary"<<n<<maxError<<bounds;
        return n<=128 && maxError<=1;
    };
    for (int pass=0;pass<2;++pass) {
        if(pass) { win.resize(896,589); QTest::qWait(75); }
        for(int i=0;i<20;++i) {
            qInfo()<<win.size()<<i+1<<demos[i].name;
            open(i);
            const QImage before=body();
            const auto original=FrameProbe::drawing(canvas);
            if(!pass) require(win.grabWindow().save(folder.filePath(
                QString("%1.png").arg(i+1,2,10,QChar('0')))),"save demo");
            click(demos[i].tap);
            if(body()==before || FrameProbe::drawing(canvas)==original) { qWarning()<<"No visual change"; all=false; }
            for(auto where:workflows[i]) {
                const auto previous=body();
                click(where+QPoint(0,84));
                if(body()==previous) { qWarning()<<"No response at"<<where; all=false; }
            }
            const QImage changed=body();
            const auto after=FrameProbe::drawing(canvas);
#ifdef BQT_SHOWCASE
            if(!pass) {
                require(win.grabWindow().copy(0,84,1120,644).save(folder.filePath(
                    QString("flow-%1.png").arg(i+1,2,10,QChar('0')))),"save user flow");
                require(ShowcaseSession::save(canvas.handle(),path),"serialize active models");
                const auto fresh=checked(ui_open());
                require(fresh && ShowcaseSession::load(fresh,path),"restore workspace into fresh instance");
                require(checked(ui_start_demo(fresh,i+1)),"select saved demo");
                require(ShowcaseSession::save(fresh,path+".copy"),"reserialize");
                QFile l(path),r(path+".copy");
                require(l.open(QIODevice::ReadOnly) && r.open(QIODevice::ReadOnly) && l.readAll()==r.readAll(),
                        "roundtrip application state");
                require(checked(ui_close(fresh)),"close fresh model");
            }
#endif
            home();
            open(i);
            if(FrameProbe::drawing(canvas)!=after || !matches(body(),changed)){ qWarning()<<"Lost model"; all=false; }
            click({1043,38});
            if(FrameProbe::drawing(canvas)!=original || !matches(body(),before)){ qWarning()<<"Mismatch after restart"; all=false; }
            home();
        }
    }
#ifdef BQT_SHOWCASE
    open(0);
    click({888,38});
    require(checked(ui_navigate(canvas.handle(),5))==1,"enter presentation mode");
    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,{120,4});
    QTest::mouseMove(&win,{120,98});
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,{120,98});
    require(checked(ui_navigate(canvas.handle(),5))==0,"reveal navigation with swipe");
    QTest::keyClick(&win,Qt::Key_Escape);
    require(FrameProbe::labels(canvas).contains("BloodQt Showcase"),"escape to library");
    open(6);
    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,point({316,164}));
    QTest::mouseMove(&win,point({764,164}));
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,point({796,164}));
    require(FrameProbe::labels(canvas).contains("1 / 24 steps"),"one edit per drag");
    click({582,113});
    require(FrameProbe::labels(canvas).contains("0 / 24 steps"),"undo stroke");
    home();
    require(!ShowcaseSession::load(canvas.handle(),path+".absent"),"missing session");
#endif
    require(all,"20 demo actions, retention and restart at both sizes");
}
