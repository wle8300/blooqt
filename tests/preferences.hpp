#pragma once
#include <QtGui/QWheelEvent>

static void exercisePreferences(QQuickWindow& win, Canvas& canvas) {
    auto editor = [&](const QString& profile, int value, bool enabled = true) {
        const auto labels = FrameProbe::labels(canvas);
        const int title = labels.indexOf("Next") + 1;
        const int volume = labels.indexOf("Output volume") + 1;
        require(title > 0 && volume > title && labels.value(title) == profile,
                "editing the intended profile");
        require(labels.value(title+1) == (enabled ? "Enabled" : "Disabled"),
                "profile enabled state");
        require(labels.value(volume) == QString::number(value)+"%", "profile volume");
        require(labels.contains(enabled ? "12 of 12 profiles enabled" : "11 of 12 profiles enabled"),
                "only the selected profile changed state");
    };
    auto page = [&](int number) {
        const auto labels = FrameProbe::labels(canvas);
        require(labels.contains(number == 1 ? "1–6 of 12" : "7–12 of 12"), "profile list page");
    };
    auto key = [&](Qt::Key k) { QTest::keyClick(&win,k); };
    auto back = [&] { QTest::keyClick(&win,Qt::Key_Tab,Qt::ShiftModifier); };

    // Start without a pointer. Keep a custom Cinema level across the Studio reset.
    page(1);
    editor("Cinema",65);
    back(); // Reset
    back(); // Volume
    key(Qt::Key_Home);
    editor("Cinema",0);
    key(Qt::Key_End);
    editor("Cinema",100);
    key(Qt::Key_Left);
    editor("Cinema",99);
    key(Qt::Key_Tab);
    key(Qt::Key_PageDown);
    page(2);
    editor("Cinema",99);
    key(Qt::Key_Tab); // Wrap from Reset into the newly visible list.
    key(Qt::Key_Return);
    editor("Studio",50);
    back();
    back();
    const auto before=testFrame(win);
    key(Qt::Key_Right);
    editor("Studio",51);
    const auto edited=testFrame(win);
    require(!before.isNull() && !edited.isNull() && before!=edited,"keyboard updates visible volume");
    back();
    key(Qt::Key_Space);
    editor("Studio",51,false);
    const auto disabled=testFrame(win);
    require(!disabled.isNull() && disabled!=edited,"disabled profile redraws");
    key(Qt::Key_Tab); // Skip the disabled volume control.
    key(Qt::Key_Return);
    editor("Studio",50);
    key(Qt::Key_Tab);
    key(Qt::Key_PageUp);
    page(1);
    key(Qt::Key_Tab);
    key(Qt::Key_Space);
    editor("Cinema",99);
    back();
    key(Qt::Key_Return);
    editor("Cinema",65);

    auto wheel = [&](QPoint pos, int angle, int pixels = 0) {
        QWheelEvent event(pos,win.mapToGlobal(pos),{0,pixels},{0,angle},
                          Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QCoreApplication::sendEvent(&canvas,&event);
        return event.isAccepted();
    };
    require(!wheel({820,230},-120),"wheel outside the list passes through");
    require(wheel({180,250},-60),"partial wheel notch");
    page(1);
    require(wheel({180,250},-60),"complete wheel notch");
    page(2);
    require(wheel({180,250},-120,120),"prefer the delivered pixel direction");
    page(1);
    editor("Cinema",65);

    auto finger = QTest::touchEvent(&win,QTest::createTouchDevice(),false);
    auto pointer = [&](bool touch) {
        auto tap = [&](int x,int y) {
            const QPoint pos(qRound(x*win.width()/1080.),qRound(y*win.height()/720.));
            if(touch) {
                finger.press(0,pos,&win).commit();
                finger.release(0,pos,&win).commit();
                QTest::qWait(25);
            } else {
                QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,pos);
            }
        };
        tap(863,533);
        editor("Cinema",75);
        tap(280,650);
        page(2);
        tap(180,197);
        editor("Studio",50);
        tap(585,533);
        editor("Studio",25);
        tap(980,155);
        editor("Studio",25,false);
        tap(863,533);
        editor("Studio",25,false);
        tap(938,641);
        editor("Studio",50);
        tap(125,650);
        page(1);
        tap(180,197);
        editor("Cinema",75);
        tap(938,641);
        editor("Cinema",65);
    };
    pointer(false);
    testResize(win,{810,540});
    QTest::qWait(70);
    require(canvas.size().toSize() == win.size(), "preferences follows resize");
    pointer(true);
    require(!testFrame(win).isNull(),"resized preferences frame");
    qInfo()<<"Preferences keyboard, paging, wheel, pointer, touch and profile isolation passed";
}
