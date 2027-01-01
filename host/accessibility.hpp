#pragma once
#include <QtGui/QAccessibleObject>
#include <QtGui/QGuiApplication>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <tuple>
#include "desktop.hpp"

// A single Canvas is the entire content of each host window. Quick's default
// window interface omits custom items without QML accessibility attachments.
// Register just these two objects, leaving other application windows alone.
class Accessibility final : public QObject {
    using A = QAccessible;
    using Interface = QAccessibleInterface;
    using Actions = QAccessibleActionInterface;
    using Dispatch = std::function<bool(DesktopKey,int,int)>;
    enum Command { Focus=1, Activate, Increase, Decrease, SetValue, ShowMenu };
    QQuickItem *canvas;
    QQuickWindow *win;
    LineEditor *editor;
    Dispatch dispatch;
    A::Id windowId, canvasId;

    static void notify(QObject *object, A::Event type) {
        QAccessibleEvent event(object,type);
        A::updateAccessibility(&event);
    }
    QRect screen(const QRectF& box) const {
        if(box.isEmpty()) return {};
        // Round shared edges to the same logical pixel. Expanding both
        // sides at a fractional global origin creates overlapping targets
        // and a pane one pixel larger than its window.
        return QRectF(canvas->mapToGlobal(box.topLeft()),canvas->mapToGlobal(box.bottomRight()))
            .normalized().toRect();
    }

    // Each control has a distinct QObject for Qt's cache and event delivery.
    // It only stores value copies from the GUI thread, never a Blood pointer.
    class Item final : public QAccessibleObject, public Actions, public QAccessibleValueInterface,
                       public QAccessibleTextInterface, public QAccessibleEditableTextInterface {
        Accessibility *host;
        bool editable() const { return data.key.role==10; }
        bool ranged() const { return data.key.role==4 || data.key.role==5 || data.key.role==12; }
        bool checkbox() const { return data.key.role==2 || data.key.role==3; }
        bool option() const { return data.key.role==6 || data.key.role==7; }
        bool enabled() const { return isValid() && data.enabled; }
        bool send(Command command, int value=0) {
            return enabled() && host->dispatch(data.key,command,value);
        }
        LineEditor *field() const {
            if(!isValid() || !editable()) return nullptr;
            return host->activeField()==this ? host->editor : nullptr;
        }
        LineEditor *beginEdit() {
            if(!enabled() || !editable()) return nullptr;
            if(!data.focused && !send(Focus)) return nullptr;
            return field();
        }
        bool validOffset(int i) const {
            return i>=0 && i<=data.text.size() &&
                   !(i>0 && i<data.text.size() && data.text[i].isLowSurrogate());
        }
    public:
        DesktopControl data;
        explicit Item(Accessibility *owner,const DesktopControl& entry)
            : QAccessibleObject(new QObject(owner)),host(owner),data(entry) {
            A::registerAccessibleInterface(this);
        }
        void retire() {
            // The action that triggered a filter or a menu dismissal can
            // still be on the stack. Reject it immediately, release later.
            host=nullptr;
            object()->deleteLater();
        }
        bool isValid() const override { return host && QAccessibleObject::isValid(); }
        QWindow *window() const override { return host ? host->win : nullptr; }
        Interface *parent() const override {
            return host ? A::accessibleInterface(host->canvasId) : nullptr;
        }
        int childCount() const override { return 0; }
        Interface *child(int) const override { return nullptr; }
        int indexOfChild(const Interface *) const override { return -1; }
        QRect rect() const override {
            return host && !data.offscreen ? host->screen(data.box) : QRect();
        }
        A::Role role() const override {
            switch(data.key.role) {
            case 2: case 3: return A::CheckBox;
            case 4: return A::Slider;
            case 5: return A::Dial;
            case 6: case 7: return A::RadioButton;
            case 10: return A::EditableText;
            case 11: return A::MenuItem;
            case 12: return A::ScrollBar;
            default: return A::Button;
            }
        }
        A::State state() const override {
            A::State result;
            result.invalid=!isValid();
            result.disabled=!enabled();
            result.focusable=enabled();
            result.focused=enabled() && data.focused;
            result.offscreen=data.offscreen;
            result.checkable=checkbox() || option();
            result.checked=data.checked || (option() && data.selected);
            result.selectable=option() || data.selected;
            result.selected=data.selected;
            result.hasPopup=data.hasMenu;
            result.editable=editable() && enabled();
            result.selectableText=editable();
            result.searchEdit=editable();
            return result;
        }
        QString text(A::Text property) const override {
            if(property==A::Name) return data.name;
            if(property==A::Identifier)
                return QStringLiteral("blooqt.%1.%2.%3").arg(data.key.id).arg(data.key.role).arg(data.key.part);
            if(property==A::Description) return data.placeholder;
            if(property!=A::Value) return {};
            if(ranged()) return data.text.isEmpty() ? currentValue().toString() : data.text;
            if(checkbox() || option()) return state().checked ? "1" : "0";
            return data.text;
        }
        void setText(A::Text property,const QString& value) override {
            if(property!=A::Value) return;
            if(editable()) replaceText(0,characterCount(),value);
            else if(ranged()) setCurrentValue(value);
        }
        void *interface_cast(A::InterfaceType type) override {
            if(type==A::ActionInterface) return static_cast<Actions*>(this);
            if(ranged() && type==A::ValueInterface) return static_cast<QAccessibleValueInterface*>(this);
            if(editable() && type==A::TextInterface) return static_cast<QAccessibleTextInterface*>(this);
            if(editable() && type==A::EditableTextInterface)
                return static_cast<QAccessibleEditableTextInterface*>(this);
            return nullptr;
        }

        QStringList actionNames() const override {
            if(!enabled()) return {};
            QStringList result{setFocusAction()};
            if(ranged()) result << increaseAction() << decreaseAction();
            else if(checkbox()) result << toggleAction() << pressAction();
            else if(!editable()) result << pressAction();
            if(data.hasMenu) result << showMenuAction();
            return result;
        }
        void doAction(const QString& action) override {
            if(!actionNames().contains(action)) return;
            if(action==setFocusAction()) send(Focus);
            else if(action==showMenuAction()) send(ShowMenu);
            else if(action==increaseAction()) send(Increase);
            else if(action==decreaseAction()) send(Decrease);
            else send(Activate);
        }
        QStringList keyBindingsForAction(const QString& action) const override {
            if(!actionNames().contains(action)) return {};
            if(action==showMenuAction()) return {"Shift+F10"};
            if(action==pressAction() || action==toggleAction()) return {"Space","Enter"};
            if(action==increaseAction()) return {"Up","Right"};
            if(action==decreaseAction()) return {"Down","Left"};
            return {};
        }
        QVariant currentValue() const override { return data.value*data.unitStep; }
        QVariant maximumValue() const override { return data.high*data.unitStep; }
        QVariant minimumValue() const override { return data.low*data.unitStep; }
        QVariant minimumStepSize() const override { return data.unitStep; }
        void setCurrentValue(const QVariant& requested) override {
            bool valid=false;
            const double n=requested.toDouble(&valid);
            if(valid && std::isfinite(n) && data.low<=data.high)
                send(SetValue,qRound(std::clamp(n/data.unitStep,double(data.low),double(data.high))));
        }

        // Qt uses UTF-16 offsets. Preedit text is not part of the committed
        // value. Edits use the same field and undo history as keyboard input.
        int characterCount() const override { return int(data.text.size()); }
        QString text(int first,int end) const override {
            if(end==-1) end=characterCount();
            if(!validOffset(first) || !validOffset(end) || first>end) return {};
            return data.text.mid(first,end-first);
        }
        int cursorPosition() const override { auto *e=field(); return e ? e->cursor() : 0; }
        int selectionCount() const override {
            auto *e=field();
            return e && e->anchor()!=e->cursor() ? 1 : 0;
        }
        void selection(int index,int *first,int *end) const override {
            if(!first || !end) return;
            *first=*end=-1;
            if(index!=0 || !selectionCount()) return;
            const auto *e=field();
            *first=std::min(e->anchor(),e->cursor());
            *end=std::max(e->anchor(),e->cursor());
        }
        void setCursorPosition(int pos) override { setSelection(0,pos,pos); }
        void addSelection(int first,int end) override { setSelection(0,first,end); }
        void removeSelection(int index) override {
            if(index==0 && selectionCount()) setCursorPosition(cursorPosition());
        }
        void setSelection(int index,int first,int end) override {
            if(index!=0 || !validOffset(first) || !validOffset(end)) return;
            if(auto *e=beginEdit()) e->select(first,end);
        }
        void deleteText(int first,int end) override { replaceText(first,end,{}); }
        void insertText(int pos,const QString& value) override { replaceText(pos,pos,value); }
        void replaceText(int first,int end,const QString& value) override {
            if(first>end || !validOffset(first) || !validOffset(end)) return;
            if(auto *e=beginEdit()) e->replace(first,end,value);
        }
        QRect characterRect(int pos) const override {
            auto *e=field();
            if(!e || !validOffset(pos)) return {};
            return host->screen(e->rectFor(pos).intersected(data.box));
        }
        int offsetAtPoint(const QPoint& global) const override {
            auto *e=field();
            if(!e || !rect().contains(global)) return -1;
            return e->offsetAt(host->canvas->mapFromGlobal(global));
        }
        void scrollToSubstring(int first,int end) override {
            if(validOffset(first) && validOffset(end) && first<=end) setCursorPosition(end);
        }
        QString attributes(int pos,int *first,int *end) const override {
            if(first) *first=validOffset(pos) ? 0 : -1;
            if(end) *end=validOffset(pos) ? characterCount() : -1;
            return {};
        }
    };

    QVector<Item*> controls;
    Item *activeField() const {
        Item *first=nullptr;
        for(auto *item:controls) {
            if(item->data.key.role!=10 || item->data.offscreen) continue;
            if(item->data.focused) return item;
            if(!first) first=item;
        }
        return first;
    }

    class Surface final : public QAccessibleObject {
        Accessibility& host;
        bool top() const { return object()==host.win; }
        Interface *canvasRoot() const { return A::accessibleInterface(host.canvasId); }
    public:
        Surface(Accessibility& bridge, QObject *object) : QAccessibleObject(object),host(bridge) {}
        QWindow *window() const override { return host.win; }
        Interface *parent() const override {
            return top() ? A::queryAccessibleInterface(qGuiApp) : A::accessibleInterface(host.windowId);
        }
        int childCount() const override { return top() ? 1 : int(host.controls.size()); }
        Interface *child(int i) const override {
            if(i<0 || i>=childCount()) return nullptr;
            return top() ? canvasRoot() : host.controls[i];
        }
        int indexOfChild(const Interface *item) const override {
            for(int i=0;i<childCount();++i) if(child(i)==item) return i;
            return -1;
        }
        Interface *childAt(int x,int y) const override {
            if(!rect().contains(x,y)) return nullptr;
            for(int i=childCount()-1;i>=0;--i) {
                auto *item=child(i);
                if(item && item->rect().contains(x,y)) return item;
            }
            return nullptr;
        }
        Interface *focusChild() const override {
            for(auto *item:host.controls)
                if(item->data.focused) return top() ? canvasRoot() : item;
            return nullptr;
        }
        QString text(A::Text t) const override { return t==A::Name ? host.win->title() : QString(); }
        A::Role role() const override { return top() ? A::Window : A::Pane; }
        A::State state() const override {
            A::State s;
            s.active=host.win->isActive();
            return s;
        }
        QRect rect() const override { return host.screen(host.canvas->boundingRect()); }
    };
    A::Id attach(QObject *object) {
        if(auto *previous=A::queryAccessibleInterface(object))
            A::deleteAccessibleInterface(A::uniqueId(previous));
        return A::registerAccessibleInterface(new Surface(*this,object));
    }

    DesktopKey lastField;
    int lastAnchor=0, lastCursor=0;
public:
    Accessibility(QQuickItem *item,LineEditor *edit,Dispatch send)
        : canvas(item),win(item->window()),editor(edit),dispatch(std::move(send)) {
        windowId=attach(win);
        canvasId=attach(canvas);
    }
    ~Accessibility() override {
        A::deleteAccessibleInterface(canvasId);
        A::deleteAccessibleInterface(windowId);
    }

    void selectionChanged() {
        auto *item=activeField();
        if(!item || !editor || editor->text()!=item->data.text) return;
        const int anchor=editor->anchor(), cursor=editor->cursor();
        if(lastField==item->data.key && lastAnchor==anchor && lastCursor==cursor) return;
        const bool selected=anchor!=cursor || lastAnchor!=lastCursor;
        lastField=item->data.key;
        lastAnchor=anchor;
        lastCursor=cursor;
        if(selected) {
            QAccessibleTextSelectionEvent event(item->object(),std::min(anchor,cursor),std::max(anchor,cursor));
            event.setCursorPosition(cursor);
            A::updateAccessibility(&event);
        } else {
            QAccessibleTextCursorEvent event(item->object(),cursor);
            A::updateAccessibility(&event);
        }
    }

    void sync(const QVector<DesktopControl>& items) {
        // Only reconstruct the order when the key sequence changes. Qt's
        // interface IDs survive scrolling, reorders, filtering and reflow.
        bool reordered=controls.size()!=items.size();
        for(int i=0;!reordered && i<items.size();++i) reordered=controls[i]->data.key!=items[i].key;
        QVector<Item*> added;
        if(reordered) {
            auto key=[](DesktopKey k){ return std::make_tuple(k.id,k.role,k.part); };
            std::multimap<std::tuple<int,int,int>,Item*> old;
            for(auto *item:controls) old.emplace(key(item->data.key),item);
            controls.clear();
            for(const auto& data:items) {
                auto pos=old.find(key(data.key));
                if(pos==old.end()) {
                    auto *item=new Item(this,data);
                    controls.push_back(item);
                    added.push_back(item);
                } else {
                    controls.push_back(pos->second);
                    old.erase(pos);
                }
            }
            for(const auto& entry:old) {
                notify(entry.second->object(),A::ObjectDestroyed);
                entry.second->retire();
            }
        }
        // Commit the complete snapshot before emitting synchronous Qt events.
        QVector<DesktopControl> previous;
        previous.reserve(items.size());
        for(int i=0;i<items.size();++i) {
            previous.push_back(std::move(controls[i]->data));
            controls[i]->data=items[i];
        }
        if(reordered) {
            for(auto *item:added) notify(item->object(),A::ObjectCreated);
            notify(canvas,A::ObjectReorder);
        }
        for(int i=0;i<items.size();++i) {
            const auto& was=previous[i];
            const auto& now=items[i];
            auto *object=controls[i]->object();
            if(was.name!=now.name) notify(object,A::NameChanged);
            if(was.box!=now.box) notify(object,A::LocationChanged);
            if(was.value!=now.value || was.unitStep!=now.unitStep) {
                QAccessibleValueChangeEvent event(object,now.value*now.unitStep);
                A::updateAccessibility(&event);
            }
            if(was.text!=now.text && now.key.role==10) {
                QAccessibleTextUpdateEvent event(object,0,was.text,now.text);
                event.setCursorPosition(controls[i]->cursorPosition());
                A::updateAccessibility(&event);
            }
            A::State changed;
            changed.checked=was.checked!=now.checked;
            changed.disabled=was.enabled!=now.enabled;
            changed.focused=was.focused!=now.focused;
            changed.selected=was.selected!=now.selected;
            changed.offscreen=was.offscreen!=now.offscreen;
            changed.hasPopup=was.hasMenu!=now.hasMenu;
            if(!(changed==A::State{})) {
                QAccessibleStateChangeEvent event(object,changed);
                A::updateAccessibility(&event);
            }
            if(now.focused && (!was.focused || added.contains(controls[i]))) notify(object,A::Focus);
        }
        selectionChanged();
    }
};
