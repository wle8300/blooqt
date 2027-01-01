#pragma once
#include <QtCore/QTextBoundaryFinder>
#include <QtGui/QClipboard>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QKeySequence>
#include <QtGui/QPainter>
#include <QtGui/QTextLayout>
#include <QtQuick/QQuickPaintedItem>
#include <algorithm>
#include <functional>
#include <utility>

// Only Canvas owns native focus. This transparent child draws one line over
// the field supplied by Blood. All offsets here, including IME and accessibility
// queries, count UTF-16 units. Only complete graphemes are edited.
class LineEditor final : public QQuickPaintedItem {
    static constexpr int limit=4096;
    static constexpr qreal inset=16;
    struct State { QString value; int mark=0,caret=0; } current;
    QList<State> past,future;
    QString hint,preedit;
    int preeditCursor=0;
    bool focused=false,hideCursor=false;
    qreal scroll=0;
    QFont font=QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    QList<QTextLayout::FormatRange> marks;

    // Each call shapes its own line. The GUI and Qt Quick render threads
    // never share mutable QTextLayout caches.
    struct Line {
        QTextLayout layout;
        QTextLine line;
        Line(const QString& value,const QFont& font) : layout(value,font) {
            QTextOption opt;
            opt.setWrapMode(QTextOption::NoWrap);
            opt.setAlignment(Qt::AlignLeft | Qt::AlignAbsolute);
            layout.setTextOption(opt);
            layout.beginLayout();
            line=layout.createLine();
            line.setNumColumns(int(value.size())+1);
            layout.endLayout();
        }
    };
    int first() const { return std::min(anchor(),cursor()); }
    int last() const { return std::max(anchor(),cursor()); }
    int end() const { return int(current.value.size()); }
    QString selection() const { return text().mid(first(),last()-first()); }
    QString displayed() const {
        return preedit.isEmpty() ? text() : text().left(first()) + preedit + text().mid(last());
    }
    int visualCursor() const { return preedit.isEmpty() ? cursor() : first()+preeditCursor; }
    QPointF origin(const QTextLine& line) const {
        return {inset-scroll,(height()-line.height())/2.};
    }
    static bool valid(const QString& value) {
        if(value.size()>limit || !value.isValidUtf16() || value.toUtf8().size()>limit) return false;
        for(const auto c:value)
            if(c.category()==QChar::Other_Control || c==QChar::LineSeparator ||
               c==QChar::ParagraphSeparator) return false;
        return true;
    }
    static int snap(const QString& s,int at,bool after=false) {
        if(at<=0 || at>=s.size()) return std::clamp(at,0,int(s.size()));
        QTextBoundaryFinder f(QTextBoundaryFinder::Grapheme,s);
        f.setPosition(at);
        return f.isAtBoundary() ? at : int(after ? f.toNextBoundary() : f.toPreviousBoundary());
    }
    void refresh() {
        if(focused) {
            Line view(displayed(),font);
            const auto x=view.line.cursorToX(visualCursor());
            const auto room=std::max(0.,width()-2*inset-2);
            scroll=std::clamp(scroll,std::max(0.,x-room),std::max(0.,x));
            scroll=std::min(scroll,std::max(0.,view.line.horizontalAdvance()-room));
        } else scroll=0;
        update();
        if(focused) QGuiApplication::inputMethod()->update(Qt::ImQueryInput);
    }
    void notify(State old) {
        refresh();
        if(old.value!=text() && onEdit) onEdit(text());
        if((old.mark!=anchor() || old.caret!=cursor()) && onSelection) onSelection();
    }
    void unmark() {
        preedit.clear();
        marks.clear();
        preeditCursor=0;
        hideCursor=false;
    }
    bool apply(QString value,int caret) {
        if(!valid(value)) return false;
        const auto old=current;
        if(value!=text()) {
            if(past.size()>=64) past.removeFirst();
            past.append(old);
            future.clear();
        }
        unmark();
        const int at=snap(value,caret,true);
        current={std::move(value),at,at};
        notify(old);
        return true;
    }
    void restore(QList<State>& from,QList<State>& to) {
        if(from.isEmpty()) return;
        unmark();
        to.append(current);
        current=from.takeLast();
        notify(to.last());
    }
    int hit(QPointF pos,QTextLine::CursorPosition mode) const {
        Line view(text(),font);
        return view.line.xToCursor(pos.x()-x()-inset+scroll,mode);
    }
    QRectF caretRect(int at) const {
        Line view(displayed(),font);
        const auto top=position()+origin(view.line);
        return {top.x()+view.line.cursorToX(at),top.y(),2,view.line.height()};
    }
public:
    std::function<void(const QString&)> onEdit;
    std::function<void()> onSelection;
    explicit LineEditor(QQuickItem* parent=nullptr) : QQuickPaintedItem(parent) {
        font.setPixelSize(17);
        setAcceptedMouseButtons(Qt::NoButton);
        setZ(1); // Above the Canvas paint layers even if they are recreated.
        setFillColor(Qt::transparent);
        setVisible(false);
    }

    const QString& text() const { return current.value; }
    int cursor() const { return current.caret; }
    int anchor() const { return current.mark; }

    void reset() {
        unmark();
        current={};
        past.clear();
        future.clear();
        focused=false;
        scroll=0;
        setVisible(false);
    }
    void sync(QRectF box,const QString& value,const QString& placeholder,bool focus) {
        if(isVisible() && focused==focus && value==text() && placeholder==hint &&
           box==QRectF(position(),size())) return;
        // A synchronous model echo must preserve selection, undo and composition.
        if(value!=text()) {
            reset();
            if(valid(value)) current={value,int(value.size()),int(value.size())};
        }
        hint=placeholder;
        focused=focus;
        if(!focus) unmark();
        setPosition(box.topLeft());
        setSize(box.size());
        setVisible(!box.isEmpty());
        refresh();
    }
    bool cancelPreedit() {
        if(preedit.isEmpty()) return false;
        unmark();
        QGuiApplication::inputMethod()->reset();
        refresh();
        return true;
    }

    void select(int mark,int caret) {
        const auto old=current;
        unmark();
        current.mark=snap(text(),mark);
        current.caret=snap(text(),caret);
        notify(old);
    }
    void selectAll() { select(0,end()); }
    void press(QPointF pos,bool shift=false) {
        cancelPreedit();
        const int i=hit(pos,QTextLine::CursorBetweenCharacters);
        select(shift ? anchor() : i,i);
    }
    void drag(QPointF pos) { press(pos,true); }

    int offsetAt(QPointF pos) const { return hit(pos,QTextLine::CursorOnCharacter); }
    QRectF rectFor(int offset) const {
        if(offset<0 || offset>end()) return {};
        if(offset==end()) return caretRect(offset);
        Line view(text(),font);
        int a=snap(text(),offset),b=snap(text(),a+1,true);
        const auto top=position()+origin(view.line);
        const auto x1=view.line.cursorToX(a),x2=view.line.cursorToX(b);
        return {top.x()+std::min(x1,x2),top.y(),std::max(1.,std::abs(x2-x1)),view.line.height()};
    }
    bool replace(int a,int b,const QString& insert) {
        if(a<0 || b<a || b>end() || !valid(insert)) return false;
        const int lo=snap(text(),a),hi=a==b ? lo : snap(text(),b,true);
        auto value=text();
        value.replace(lo,hi-lo,insert);
        return apply(std::move(value),lo+int(insert.size()));
    }

    bool key(QKeyEvent* e) {
        const bool shift=e->modifiers().testFlag(Qt::ShiftModifier);
        auto move=[&](int at) { select(shift ? anchor() : at,at); };
        auto matches=[&](QKeySequence::StandardKey k){ return e->matches(k); };
        if(matches(QKeySequence::SelectAll)) selectAll();
        else if(matches(QKeySequence::Undo)) restore(past,future);
        else if(matches(QKeySequence::Redo)) restore(future,past);
        else if(matches(QKeySequence::Copy) || matches(QKeySequence::Cut)) {
            if(first()!=last()) {
                QGuiApplication::clipboard()->setText(selection());
                if(matches(QKeySequence::Cut)) replace(first(),last(),{});
            }
        } else if(matches(QKeySequence::Paste)) {
            const auto value=QGuiApplication::clipboard()->text();
            if(!value.isEmpty()) replace(first(),last(),value);
        } else if(e->key()==Qt::Key_Home || matches(QKeySequence::MoveToStartOfLine) ||
                  matches(QKeySequence::SelectStartOfLine)) move(0);
        else if(e->key()==Qt::Key_End || matches(QKeySequence::MoveToEndOfLine) ||
                matches(QKeySequence::SelectEndOfLine)) move(end());
        else if(e->key()==Qt::Key_Left || e->key()==Qt::Key_Right) {
            const bool left=e->key()==Qt::Key_Left;
            const bool backwards=left!=text().isRightToLeft();
            Line view(text(),font);
            if(!shift && first()!=last()) move(backwards ? first() : last());
            else if(e->modifiers() & (Qt::ControlModifier|Qt::AltModifier))
                move(backwards ? view.layout.previousCursorPosition(cursor(),QTextLayout::SkipWords)
                               : view.layout.nextCursorPosition(cursor(),QTextLayout::SkipWords));
            else move(left ? view.layout.leftCursorPosition(cursor()) : view.layout.rightCursorPosition(cursor()));
        } else if(e->key()==Qt::Key_Delete || e->key()==Qt::Key_Backspace) {
            const bool backwards=e->key()==Qt::Key_Backspace;
            int a=first(),b=last();
            if(a==b) {
                Line view(text(),font);
                if(matches(QKeySequence::DeleteStartOfWord)) a=view.layout.previousCursorPosition(a,QTextLayout::SkipWords);
                else if(matches(QKeySequence::DeleteEndOfWord)) b=view.layout.nextCursorPosition(b,QTextLayout::SkipWords);
                else if(backwards) a=snap(text(),a-1);
                else b=snap(text(),b+1,true);
            }
            replace(a,b,{});
        } else if(e->key()==Qt::Key_Up || e->key()==Qt::Key_Down) {
            move(e->key()==Qt::Key_Up ? 0 : end());
        } else {
            if(e->text().isEmpty() || !valid(e->text()) ||
               (e->modifiers() & (Qt::ControlModifier|Qt::MetaModifier))) return false;
            replace(first(),last(),e->text());
        }
        return true;
    }

    // Composition is drawn at the insertion point, outside the committed
    // query. IME replacement offsets are relative to the start of preedit.
    void ime(QInputMethodEvent* e) {
        if(!valid(e->preeditString()) || !valid(e->commitString())) { e->ignore(); return; }
        if(!e->commitString().isEmpty() || e->replacementLength()!=0) {
            // Qt measures offsets against the surrounding text after removing
            // any selection. Apply both operations atomically to one snapshot.
            const auto outside=text().left(first()) + text().mid(last());
            const qint64 a=qint64(first())+e->replacementStart();
            const qint64 b=a+e->replacementLength();
            if(a<0 || b<a || b>outside.size()) { e->ignore(); return; }
            const int lo=snap(outside,int(a)),hi=a==b ? lo : snap(outside,int(b),true);
            auto value=outside;
            value.replace(lo,hi-lo,e->commitString());
            if(!apply(std::move(value),lo+int(e->commitString().size()))) { e->ignore(); return; }
        }
        for(const auto& attr:e->attributes())
            if(attr.type==QInputMethodEvent::Selection && attr.start>=0 && attr.start<=end() &&
               attr.length>=-attr.start && attr.length<=end()-attr.start)
                select(attr.start,attr.start+attr.length);
        unmark();
        preedit=e->preeditString();
        preeditCursor=int(preedit.size());
        for(const auto& attr:e->attributes()) {
            if(attr.start<0 || attr.start>preedit.size()) continue;
            if(attr.type==QInputMethodEvent::Cursor) {
                preeditCursor=attr.start;
                hideCursor=attr.length==0;
            } else if(attr.type==QInputMethodEvent::TextFormat &&
                      attr.length>0 && attr.length<=preedit.size()-attr.start)
                marks.append({first()+attr.start,attr.length,attr.value.value<QTextFormat>().toCharFormat()});
        }
        refresh();
        e->accept();
    }

    QVariant query(Qt::InputMethodQuery q) const {
        switch(q) {
        case Qt::ImEnabled: return focused;
        case Qt::ImReadOnly: return false;
        case Qt::ImCursorRectangle: return caretRect(visualCursor());
        case Qt::ImAnchorRectangle: return caretRect(anchor());
        case Qt::ImInputItemClipRectangle: return QRectF(position(),size());
        case Qt::ImFont: return font;
        case Qt::ImAbsolutePosition:
        case Qt::ImCursorPosition: return cursor();
        case Qt::ImAnchorPosition: return anchor();
        case Qt::ImSurroundingText: return text();
        case Qt::ImTextBeforeCursor: return text().left(cursor());
        case Qt::ImTextAfterCursor: return text().mid(cursor());
        case Qt::ImCurrentSelection: return selection();
        case Qt::ImMaximumTextLength: return limit;
        case Qt::ImHints: return int(Qt::ImhNoAutoUppercase);
        case Qt::ImEnterKeyType: return int(Qt::EnterKeySearch);
        default: return {};
        }
    }

    void paint(QPainter* p) override {
        const auto value=displayed();
        const auto placeholder=value.isEmpty();
        Line view(placeholder ? hint : value,font);
        const auto top=origin(view.line);
        p->save();
        p->setClipRect(QRectF(inset,0,width()-2*inset,height()));
        p->setPen(placeholder ? QColor(156,170,188) : QColor(240,244,249));
        auto formats=marks;
        if(!preedit.isEmpty()) {
            QTextCharFormat composing;
            composing.setFontUnderline(true);
            formats.prepend({first(),int(preedit.size()),composing});
        } else if(focused && first()!=last()) {
            QTextCharFormat selected;
            selected.setBackground(QColor(255,194,118));
            selected.setForeground(QColor(19,28,38));
            formats.append({first(),last()-first(),selected});
        }
        view.layout.draw(p,top,formats);
        if(focused && !hideCursor) {
            const auto x=placeholder ? inset : top.x()+view.line.cursorToX(visualCursor());
            p->fillRect(QRectF(x,top.y(),2,view.line.height()),QColor(255,194,118));
        }
        p->restore();
    }
};
