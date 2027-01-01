#pragma once

// Inspect the timer as well as the model. Discarding a late action alone
// would still leave the native event loop waking up eight times a second.
struct NativeFocusProbe {
    static bool repeating(const Canvas& canvas) { return canvas.repeat.isActive(); }
};

static void exerciseNativeFocus(QQuickWindow& win, Canvas& canvas) {
    const QPoint plus(320,420);
    auto driver = [&] { return FrameProbe::labels(canvas)[3]; };
    auto repeating = [&] { return NativeFocusProbe::repeating(canvas); };
    auto interrupted = [&](auto stop, const char* reason) {
        QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,plus);
        canvas.ensurePolished();
        require(repeating() && checked(ui_work(canvas.handle(),6))==1,"repeat armed on press");
        stop();
        require(!repeating() && checked(ui_work(canvas.handle(),6))==0,reason);
        QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,plus);
        require(driver()=="20.5","late release after cancellation has no action");
    };
    interrupted([&] { QTest::keyClick(&win,Qt::Key_Escape); },"Escape cancels a held button");
    interrupted([&] { QTest::keyClick(&win,Qt::Key_Tab); },"switching to Tab cancels a held button");
    interrupted([&] { canvas.ungrabMouse(); },"losing the grab cancels a held button");
    interrupted([&] {
        QFocusEvent lost(QEvent::FocusOut,Qt::OtherFocusReason);
        QCoreApplication::sendEvent(&canvas,&lost);
    },"focus loss cancels a held button");
    interrupted([&] {
        QEvent inactive(QEvent::WindowDeactivate);
        QCoreApplication::sendEvent(&win,&inactive);
    },"window deactivation cancels a held button");

    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,plus);
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,{0,0});
    require(driver()=="20.5" && !repeating(),"outside release stops repeat without a tap");
    QTest::mouseClick(&win,Qt::RightButton,Qt::NoModifier,plus);
    require(driver()=="20.5" && !repeating(),"secondary click never activates");
    QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,plus);
    require(driver()=="21.0","primary tap triggers once");
    auto key = [&](Qt::Key k, Qt::KeyboardModifiers m=Qt::NoModifier, bool automatic=false) {
        QKeyEvent event(QEvent::KeyPress,k,m,QString(),automatic);
        QCoreApplication::sendEvent(&canvas,&event);
        return event.isAccepted();
    };
    require(!key(Qt::Key_Space,Qt::ControlModifier) && !key(Qt::Key_Return,Qt::MetaModifier) &&
            !key(Qt::Key_Space,Qt::NoModifier,true) && !key(Qt::Key_PageDown) &&
            driver()=="21.0","shortcuts, activation repeat and unhandled keys pass through");
    require(key(Qt::Key_Enter,Qt::KeypadModifier) && driver()=="21.5","keypad Enter activates once");
    QWheelEvent wheel(plus,win.mapToGlobal(plus),{},QPoint(0,120),Qt::NoButton,Qt::NoModifier,
                      Qt::NoScrollPhase,false);
    QCoreApplication::sendEvent(&canvas,&wheel);
    require(!wheel.isAccepted() && driver()=="21.5","wheel passes through outside a paged pane");
    QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{220,420});
    QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{220,420});
    require(driver()=="20.5","driver restored");

    // One increment will disable the captured fan button before release.
    auto fan = [&] { return FrameProbe::labels(canvas)[9]; };
    QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{758,564});
    require(fan()=="5","one step below the fan limit");
    QTest::mousePress(&win,Qt::LeftButton,Qt::NoModifier,{920,564});
    require(QTest::qWaitFor([&] { return fan()=="6"; },2000),"native repeat reaches the limit");
    require(!repeating() && checked(ui_work(canvas.handle(),6))==0,"disable stops the native timer");
    QTest::mouseRelease(&win,Qt::LeftButton,Qt::NoModifier,{920,564});
    QTest::mouseClick(&win,Qt::LeftButton,Qt::NoModifier,{605,564});
    require(fan()=="3","fan restored");
    qInfo()<<"Native cancellation, modifiers, primary click and repeat lifetime passed";
}
