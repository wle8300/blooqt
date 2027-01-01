#pragma once
#include <QtGui/QInputMethodEvent>
#include <QtGui/QKeySequence>
#include <QtGui/QWheelEvent>

static void exercisePreferences(QQuickWindow& win, Canvas& canvas) {
    const auto snapshots=qEnvironmentVariable("BQT_DESKTOP_DIR");
    auto capture = [&](const QString& name) {
        if(snapshots.isEmpty()) return;
        require(QDir().mkpath(snapshots),"create desktop snapshot directory");
        QTest::qWait(180); // Settle the toggle and level transitions.
        require(testFrame(win).save(QDir(snapshots).filePath(name+".png")),"save desktop snapshot");
    };
    // Consult the current layout after every event. A menu item shares the
    // owner's ID, and a scroll or resize can move a row without changing it.
    enum { Search=1, Clear=2, Back=3, Rail=4, Cinema=100, Studio=106, Ambient=111,
           CinemaVolume=201, CinemaReset=202, EnableStudio=218, StudioVolume=219, StudioReset=220 };
    auto control = [&](int id, bool menu=false) {
        for(const auto& c:canvas.controls())
            if(c.key.id==id && (c.key.role==11)==menu) return c;
        return DesktopControl{};
    };
    auto point = [&](int id, bool menu=false) {
        const auto c=control(id,menu);
        require(!c.offscreen && !c.box.isEmpty(),"pointer target on screen");
        return c.box.center().toPoint();
    };
    auto slider = [&](int id, double fraction) {
        const auto r=control(id).box.adjusted(12,0,-12,0);
        return QPoint(qRound(r.left()+fraction*r.width()),qRound(r.center().y()));
    };
    auto editor = [&](const QString& profile, int value, bool enabled=true) {
        const auto labels=FrameProbe::labels(canvas);
        const int title=labels.indexOf(enabled ? "Enabled" : "Disabled")-1;
        const int volume=labels.indexOf("Output volume")+1;
        require(title>=0 && labels.value(title)==profile,"intended profile and enabled state");
        require(volume>title && labels.value(volume)==QString::number(value)+"%","profile volume");
        if(win.width()==1100)
            require(labels.contains(enabled ? "12 of 12 profiles enabled" : "11 of 12 profiles enabled"),
                    "only one profile changed state");
    };
    auto key = [&](Qt::Key k, Qt::KeyboardModifiers mods=Qt::NoModifier) { QTest::keyClick(&win,k,mods); };
    auto find = [&] {
        const auto shortcut=QKeySequence(QKeySequence::Find)[0];
        key(shortcut.key(),shortcut.keyboardModifiers());
        require(control(Search).focused,"Find focuses profile search");
    };
    auto click = [&](QPoint pos, Qt::MouseButton button=Qt::LeftButton) {
        QTest::mouseClick(&win,button,Qt::NoModifier,pos);
    };
    auto wheel = [&](QPoint pos, int angle, int pixels=0) {
        QWheelEvent event(pos,win.mapToGlobal(pos),{0,pixels},{0,angle},
                          Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QCoreApplication::sendEvent(&canvas,&event);
        return event.isAccepted();
    };

    // Keyboard only. Keep a custom Cinema volume to catch cross-profile edits.
    editor("Cinema",65);
    find();
    key(Qt::Key_Backtab); key(Qt::Key_Backtab);
    key(Qt::Key_Home);
    editor("Cinema",0);
    key(Qt::Key_End);
    editor("Cinema",100);
    key(Qt::Key_Left);
    editor("Cinema",99);
    find();
    for(char ch:QByteArray("studio")) QTest::keyClick(&win,ch);
    key(Qt::Key_Left);
    require(control(Search).text=="studio" && !control(Cinema).key.id,"committed search filters rows");
    editor("Cinema",99);
    key(Qt::Key_Tab); key(Qt::Key_Tab);
    require(control(Studio).focused,"Tab past Clear to the only match");
    key(Qt::Key_Return);
    editor("Studio",50);
    key(Qt::Key_Tab); key(Qt::Key_Tab);
    const auto before=testFrame(win);
    key(Qt::Key_Right);
    editor("Studio",51);
    const auto after=testFrame(win);
    require(!before.isNull() && after.size()==before.size() && after!=before,"visible keyboard edit");
    capture("studio");
    key(Qt::Key_F10,Qt::ShiftModifier);
    require(control(StudioVolume,true).focused,"keyboard opens volume context menu");
    capture("menu");
    key(Qt::Key_Escape);
    require(!control(StudioVolume,true).key.id && control(StudioVolume).focused,"Escape restores focus");
    key(Qt::Key_Tab,Qt::ShiftModifier);
    key(Qt::Key_Space);
    editor("Studio",51,false);
    key(Qt::Key_Tab);
    require(control(StudioReset).focused,"Tab skips the disabled slider");
    key(Qt::Key_Return);
    editor("Studio",50);
    key(Qt::Key_Tab); key(Qt::Key_Tab);
    key(Qt::Key_Space);
    require(control(Search).text.isEmpty() && !control(Clear).enabled,"keyboard clear");
    find();
    key(Qt::Key_Tab);
    key(Qt::Key_Return);
    editor("Cinema",99);
    key(Qt::Key_PageDown);
    require(control(Rail).value>0 && !control(Ambient).offscreen,"Page Down reaches the end");
    key(Qt::Key_PageUp);
    require(control(Rail).value==0 && control(Cinema).focused,"Page Up restores first row");
    for(int i=Cinema;i<Ambient;++i) key(Qt::Key_Tab);
    require(control(Ambient).focused && control(Ambient).box.height()==60,"Tab reveals full last row");
    key(Qt::Key_Menu);
    require(control(Ambient,true).focused,"Menu key targets the visible row");
    key(Qt::Key_Escape);

    // A preedit changes no rows. Committing a miss removes the list, then
    // clearing must recover all rows, with a valid scroll offset.
    find();
    QInputMethodEvent preedit("音",{});
    QCoreApplication::sendEvent(&canvas,&preedit);
    require(preedit.isAccepted() && control(Ambient).key.id && control(Search).text.isEmpty(),
            "input method composition leaves rows intact");
    QInputMethodEvent commit;
    commit.setCommitString("音");
    QCoreApplication::sendEvent(&canvas,&commit);
    require(commit.isAccepted() && FrameProbe::labels(canvas).contains("No profiles found") &&
            !control(Ambient).key.id && !control(Rail).key.id,"committed miss removes stale controls");
    capture("empty");
    click(point(Clear));
    require(control(Rail).value==0 && control(Ambient).offscreen,"clear restores scroll range");
    click(point(CinemaReset));
    editor("Cinema",65);

    const QPoint list=point(Cinema)+QPoint(0,100);
    require(!wheel(point(CinemaVolume),-120),"wheel outside list passes through");
    require(wheel(list,-60) && control(Rail).value>0 && control(Rail).value<60,"fractional notch");
    wheel(list,0,1000);
    require(wheel(list,120,-13) && control(Rail).value==13 && control(Cinema).box.height()==47,
            "trackpad pixels take precedence and clip row bounds");
    capture("scroll");
    require(wheel(list,0,13) && control(Rail).value==0,"trackpad reverses precisely");

    auto finger=QTest::touchEvent(&win,QTest::createTouchDevice(),false);
    auto tap = [&](QPoint pos) {
        finger.press(0,pos,&win).commit();
        finger.release(0,pos,&win).commit();
        QTest::qWait(25);
    };
    auto drag = [&](QPoint start, QPoint end) {
        QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,start);
        QTest::mouseMove(&win,end);
        QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,end);
    };
    const auto bar=control(Rail).box;
    drag({qRound(bar.center().x()),qRound(bar.top()+20)},
         {qRound(bar.center().x()),qRound(bar.bottom()-20)});
    require(control(Rail).value==control(Rail).high && control(Cinema).offscreen,"thumb clamps at end");
    click(slider(CinemaVolume,.75));
    editor("Cinema",75);
    click(point(Studio));
    editor("Studio",50);
    drag(point(StudioVolume),{win.width()-1,point(StudioVolume).y()});
    editor("Studio",100);
    click(point(EnableStudio));
    editor("Studio",100,false);
    click(slider(StudioVolume,.25));
    editor("Studio",100,false);
    click(point(StudioReset));
    editor("Studio",50);
    wheel(list,0,1000);
    click(point(Cinema));
    editor("Cinema",75);

    // Use precise wheel events and clicks. Restore an unselected row without
    // switching the editor or resetting the other profile.
    require(wheel(list,0,-155),"precise scroll into Studio");
    click(point(Studio));
    editor("Studio",50);
    click(slider(StudioVolume,.25));
    editor("Studio",25);
    click(point(EnableStudio));
    editor("Studio",25,false);
    wheel(list,0,155);
    click(point(Cinema));
    click(point(Studio),Qt::RightButton);
    require(control(Studio,true).name=="Restore defaults" && control(Studio,true).focused,
            "secondary click opens the intended row menu");
    click(point(Studio,true));
    editor("Cinema",75);
    click(point(Studio));
    editor("Studio",50);
    click(point(Cinema));
    editor("Cinema",75);

    // A press on the list cannot follow a reflow into the compact editor.
    const auto held=point(Cinema+1);
    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,held);
    auto resize = [&](QSize size) {
        testResize(win,size);
        QTest::qWait(70);
        require(canvas.size().toSize()==size && !testFrame(win).isNull(),"live resize");
    };
    resize({480,640});
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,held);
    editor("Cinema",75);
    require(!control(Cinema).key.id,"compact editor hides profile rows");
    tap(point(Back));
    require(control(Cinema).selected && !control(CinemaVolume).key.id,"compact list hides editor");

    capture("compact");
    // Touch only, without typing. Pan from a non-selected row and tap Studio.
    const auto start=point(Cinema+4), end=start-QPoint(0,220);
    finger.press(0,start,&win).commit();
    finger.move(0,end,&win).commit();
    QTest::qWait(25);
    finger.release(0,end,&win).commit();
    QTest::qWait(25);
    require(control(Rail).value==220 && control(Cinema).selected,"touch pan never activates a row");
    tap(point(Studio));
    editor("Studio",50);
    capture("compact-editor");
    tap(slider(StudioVolume,.25));
    editor("Studio",25);
    tap(point(EnableStudio));
    editor("Studio",25,false);
    tap(point(StudioReset));
    editor("Studio",50);
    tap(point(Back));
    require(control(Studio).selected,"touch returns to the same selection");
    find();
    for(char ch:QByteArray("stu")) QTest::keyClick(&win,ch);
    require(control(Studio).selected && !control(Rail).key.id,"filtered selected row fits viewport");
    tap(point(Studio));
    tap(point(Back));
    require(control(Search).text=="stu","Back preserves filter");
    tap(point(Clear));
    resize({1100,760});
    click(point(Cinema));
    editor("Cinema",75);
    click(point(CinemaReset));
    editor("Cinema",65);
    click({4,4});
    qInfo()<<"Preferences keyboard, wheel, trackpad, touch, reflow, search and menus passed";
}
