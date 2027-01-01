#pragma once
#include <QtGui/QImage>
#include <limits>
static void testEditor(QQuickWindow& win) {
    require(QGuiApplication::platformName()=="offscreen","editor test requires isolated platform");
    LineEditor editor;
    const QRectF field(55,46,168,44);
    int changes=0;
    QString committed;
    editor.onEdit=[&](const QString& value) {
        ++changes;
        committed=value;
        editor.sync(field,committed,"Search",true);
    };
    editor.sync(field,{},"Search",true);
    auto key=[&](int k,Qt::KeyboardModifiers modifiers=Qt::NoModifier,QString text={}) {
        QKeyEvent e(QEvent::KeyPress,k,modifiers,text);
        return editor.key(&e);
    };
    auto shortcut=[&](QKeySequence::StandardKey action) {
        auto combo=QKeySequence(action)[0];
        require(key(combo.key(),combo.keyboardModifiers()),"editing shortcut handled");
    };
    auto snapshot=[&] {
        QImage image(field.size().toSize(),QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        editor.paint(&painter);
        painter.end();
        return image;
    };
    const auto empty=snapshot();
    QInputMethodEvent composition("とう",{{QInputMethodEvent::Cursor,1,1}});
    editor.ime(&composition);
    require(composition.isAccepted() && !changes && committed.isEmpty() &&
            editor.query(Qt::ImSurroundingText).toString().isEmpty() && snapshot()!=empty,
            "preedit is visible and leaves model unchanged");
    QInputMethodEvent commit;
    commit.setCommitString("東京");
    editor.ime(&commit);
    require(changes==1 && committed=="東京" && editor.cursor()==2,
            "IME commit delivered exactly once");
    QInputMethodEvent correction;
    correction.setCommitString("都",-1,1);
    editor.ime(&correction);
    require(committed=="東都" && changes==2,"IME replacement");
    QInputMethodEvent select({},{{QInputMethodEvent::Selection,0,1}});
    editor.ime(&select);
    require(editor.query(Qt::ImCurrentSelection).toString()=="東" && editor.anchor()==0,
            "IME selection query");
    editor.ime(&composition);
    require(editor.cancelPreedit() && !editor.cancelPreedit() && changes==2,
            "canceled composition does not apply to model");
    QInputMethodEvent invalid;
    invalid.setCommitString("x",std::numeric_limits<int>::max(),2);
    editor.ime(&invalid);
    require(!invalid.isAccepted() && changes==2 && committed=="東都","invalid IME range rejected");
    QInputMethodEvent replaceSelection;
    replaceSelection.setCommitString("京",0,1);
    editor.ime(&replaceSelection);
    require(committed=="京" && changes==3,"selection and IME replacement commit atomically");
    shortcut(QKeySequence::SelectAll);
    require(key(Qt::Key_unknown,Qt::NoModifier,"a\u0301👩🏽‍💻") && committed=="a\u0301👩🏽‍💻",
            "Unicode input replaces selection");
    require(key(Qt::Key_Left) && editor.cursor()==2,"left moves across one joined emoji");
    require(key(Qt::Key_Delete) && committed=="a\u0301","delete removes one joined emoji");
    require(key(Qt::Key_Backspace) && committed.isEmpty(),"Backspace removes a combined accent");
    shortcut(QKeySequence::Undo);
    require(committed=="a\u0301","undo restores a grapheme");
    shortcut(QKeySequence::Redo);
    require(committed.isEmpty(),"redo reapplies the deletion");
    key(Qt::Key_unknown,Qt::NoModifier,"Headphones");
    editor.press({field.left()+5,field.center().y()});
    editor.drag({field.right()+30,field.center().y()});
    require(editor.query(Qt::ImCurrentSelection).toString()=="Headphones","drag selection");
    shortcut(QKeySequence::Cut);
    require(committed.isEmpty(),"cut selection");
    shortcut(QKeySequence::Paste);
    require(committed=="Headphones","paste selection");
    key(Qt::Key_Home);
    key(Qt::Key_Right,Qt::ShiftModifier);
    shortcut(QKeySequence::Copy);
    key(Qt::Key_End);
    shortcut(QKeySequence::Paste);
    require(committed=="HeadphonesH","Shift selection and clipboard");
    key(Qt::Key_End);
    const auto atEnd=editor.query(Qt::ImCursorRectangle).toRectF();
    require(field.contains(atEnd) && editor.offsetAt(editor.rectFor(0).center())==0,
            "input queries return Canvas space bounds");
    editor.selectAll();
    key(Qt::Key_unknown,Qt::NoModifier,QString(50,'W'));
    require(field.contains(editor.query(Qt::ImCursorRectangle).toRectF()),"reveal end of long text");
    key(Qt::Key_Home);
    require(field.contains(editor.query(Qt::ImCursorRectangle).toRectF()),"reveal start of long text");
    auto saved=committed;
    require(!editor.replace(0,1,"\n") && !editor.replace(0,1,QString(1,QChar(0))) &&
            !editor.replace(0,1,QString(1500,QChar(0x4e00))) && !editor.replace(0,1,QString(1,QChar(0xd800))) &&
            saved==committed,"single-line field rejects malformed or oversized replacements");
    editor.reset();
    editor.sync(field,"אבג","Search",true);
    shortcut(QKeySequence::Undo);
    require(editor.text()=="אבג" && field.contains(editor.query(Qt::ImCursorRectangle).toRectF()),
            "a new field starts with its own history and a visible RTL cursor");
    qInfo()<<"Single-line IME, Unicode graphemes, clipboard, selection and undo passed";
    Q_UNUSED(win);
}
