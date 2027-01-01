#pragma once
#include <QtGui/QAccessible>
#include <QtCore/QSet>

// Follow the same public tree and actions a Qt accessibility client uses.
// Never start a platform screen reader or move native window focus.
static void exerciseAccessibility(QQuickWindow& win, Canvas& canvas) {
    using A = QAccessible;
    using Actions = QAccessibleActionInterface;
    auto *window=A::queryAccessibleInterface(&win);
    auto *root=A::queryAccessibleInterface(&canvas);
    require(window && root && window->child(0)==root && root->parent()==window &&
            root->role()==A::Pane && root->window()==&win,"window exposes the canvas");
    auto find=[&](const QString& name)->QAccessibleInterface* {
        for(int i=0;i<root->childCount();++i) {
            auto *child=root->child(i);
            require(child && child->isValid() && child->parent()==root &&
                    root->indexOfChild(child)==i,"accessible control ancestry");
            if(child->text(A::Name)==name) return child;
        }
        return nullptr;
    };
    auto get=[&](const QString& name) {
        auto *item=find(name);
        require(item && item->actionInterface(),"accessible control is present");
        return item;
    };
    auto act=[&](const QString& name,const QString& action) {
        auto *actions=get(name)->actionInterface();
        require(actions->actionNames().contains(action),"accessible action advertised");
        actions->doAction(action);
    };
    static QSet<A::Event> events;
    events.clear();
    const auto previous=A::installUpdateHandler([](QAccessibleEvent *event) {
        if(event->accessibleInterface()) events.insert(event->type());
    });

    auto *studio=get("Studio");
    const auto studioId=A::uniqueId(studio);
    require(studio->role()==A::Button && studio->state().hasPopup &&
            get("Cinema")->state().selected,"profile names, selection and popup");
    auto *bar=get("Scroll");
    require(bar->role()==A::ScrollBar && bar->valueInterface() &&
            get("Ambient")->state().offscreen && get("Ambient")->rect().isEmpty(),
            "offscreen profile has no hit rectangle");
    act("Ambient",Actions::setFocusAction());
    require(!get("Ambient")->state().offscreen && root->focusChild()==get("Ambient") &&
            bar->valueInterface()->currentValue().toInt()>0,"focus reveals an offscreen control");
    bar->valueInterface()->setCurrentValue(20);
    auto *cinema=get("Cinema");
    require(cinema->rect().height()>0 && cinema->rect().height()<studio->rect().height() &&
            cinema->rect().top()==bar->rect().top(),"scrolled profile bounds clipped to viewport");
    bar->valueInterface()->setCurrentValue(0);

    auto *field=get("Search profiles");
    auto *text=field->textInterface();
    auto *edit=field->editableTextInterface();
    require(field->role()==A::EditableText && field->state().searchEdit && text && edit &&
            get("Clear search")->state().disabled,"accessible search and disabled clear");
    act("Search profiles",Actions::setFocusAction());
    require(window->focusChild()==root && root->focusChild()==field && field->state().focused,
            "focus path reaches the search field");
    edit->insertText(0,"Stu");
    require(!find("Cinema") && get("Studio")==studio && A::uniqueId(studio)==studioId &&
            !get("Clear search")->state().disabled,"filter keeps surviving identities");
    edit->insertText(3,"dio🛠");
    require(text->characterCount()==8 && text->text(3,8)=="dio🛠" && !find("Studio"),
            "model receives Unicode text in UTF-16 offsets");
    edit->deleteText(7,8);
    require(text->characterCount()==8,"cannot split a surrogate pair");
    text->setSelection(0,6,8);
    int first=-1,end=-1;
    text->selection(0,&first,&end);
    require(text->selectionCount()==1 && first==6 && end==8 && text->cursorPosition()==8,
            "text selection and caret");
    edit->deleteText(6,8);
    const QRect glyph=text->characterRect(1);
    require(field->text(A::Value)=="Studio" && !text->selectionCount() && glyph.isValid() &&
            field->rect().contains(glyph) && text->offsetAtPoint(glyph.center())==1,
            "accessible text geometry maps back to a character");
    studio=get("Studio");
    const auto center=studio->rect().center();
    require(root->childAt(center.x(),center.y())==studio,"screen coordinates hit the correct control");
    act("Studio",Actions::pressAction());
    auto *volume=get("Studio volume");
    auto *range=volume->valueInterface();
    require(volume->role()==A::Slider && range && range->minimumValue().toInt()==0 &&
            range->maximumValue().toInt()==100 && range->currentValue().toInt()==50,
            "slider exposes real range and value");
    range->setCurrentValue(61);
    act("Studio volume",Actions::increaseAction());
    require(range->currentValue().toInt()==62,"slider set and increment");
    auto *toggle=get("Enable Studio");
    require(toggle->role()==A::CheckBox && toggle->state().checked,"enabled profile state");
    act("Enable Studio",Actions::toggleAction());
    range->setCurrentValue(7);
    require(!toggle->state().checked && volume->state().disabled &&
            volume->actionInterface()->actionNames().isEmpty() && range->currentValue().toInt()==62,
            "disabled controls reject assistive actions");
    act("Reset",Actions::pressAction());
    require(toggle->state().checked && range->currentValue().toInt()==50,"accessible reset");
    act("Studio volume",Actions::decreaseAction());
    require(range->currentValue().toInt()==49,"accessible decrement");
    act("Studio",Actions::showMenuAction());
    auto *menu=get("Restore defaults");
    require(menu->role()==A::MenuItem && root->focusChild()==menu,"context menu receives focus");
    act("Restore defaults",Actions::pressAction());
    require(!find("Restore defaults") &&
            get("Studio volume")->valueInterface()->currentValue().toInt()==50,
            "menu command updates the profile and dismisses");
    get("Search profiles")->setText(A::Value,{});
    act("Cinema",Actions::pressAction());
    require(get("Cinema")->state().selected && get("Scroll")->valueInterface()->currentValue().toInt()==0,
            "original profile and scroll position restored");

    // The two-pane layout keeps only the active pane when it narrows.
    // Keep Qt IDs across resize, never borrowed pointers to removed controls.
    auto resize=[&](QSize size) {
        testResize(win,size);
        require(QTest::qWaitFor([&]{ return canvas.size().toSize()==size; },1000) &&
                A::queryAccessibleInterface(&win)==window && window->child(0)==root &&
                A::queryAccessibleInterface(&canvas)==root &&
                root->rect()==QRect(canvas.mapToGlobal(QPointF()).toPoint(),size),
                "window and canvas retain their accessible roots through reflow");
    };
    const QSize wide=canvas.size().toSize();
    const auto rowId=A::uniqueId(get("Cinema"));
    const auto volumeId=A::uniqueId(get("Cinema volume"));
    const auto wideVolume=get("Cinema volume")->rect();
    resize({480,640});
    auto *removed=A::accessibleInterface(rowId);
    require(!find("Cinema") && !find("Search profiles") && (!removed || !removed->isValid()) &&
            A::uniqueId(get("Cinema volume"))==volumeId &&
            get("Cinema volume")->rect()!=wideVolume && root->rect().contains(get("Cinema volume")->rect()),
            "compact editor retains the live slider and retires list controls");
    act("Back to profiles",Actions::pressAction());
    require(!find("Cinema volume") && !find("Back to profiles"),"compact list omits editor controls");
    if(auto *stale=A::accessibleInterface(volumeId)) {
        require(!stale->isValid() && stale->actionInterface()->actionNames().isEmpty(),
                "retired slider immediately rejects assistive actions");
        stale->valueInterface()->setCurrentValue(9);
    }
    cinema=get("Cinema");
    const auto compactId=A::uniqueId(cinema);
    const auto fullRow=cinema->rect();
    bar=get("Scroll");
    bar->valueInterface()->setCurrentValue(13);
    const auto clipped=cinema->rect();
    require(clipped==fullRow.adjusted(0,0,0,-13) && clipped.top()==bar->rect().top() &&
            root->childAt(clipped.center().x(),clipped.top())==cinema &&
            root->childAt(clipped.center().x(),clipped.top()-1)!=cinema,
            "compact row hit testing follows its exact clipped screen bounds");
    bar->valueInterface()->setCurrentValue(0);
    resize(wide);
    require(A::uniqueId(get("Cinema"))==compactId && get("Cinema")->rect().width()!=fullRow.width() &&
            get("Cinema volume")->valueInterface()->currentValue().toInt()==65 &&
            !find("Back to profiles"),"wide reflow restores both panes without applying a stale edit");
    act("Cinema",Actions::pressAction());

    A::installUpdateHandler(previous);
    // Some Qt platform plugins suppress events when accessibility is inactive.
    if(!events.isEmpty() || A::isActive()) {
        require(events.contains(A::Focus) && events.contains(A::StateChanged) &&
                events.contains(A::TextUpdated) && events.contains(A::TextSelectionChanged) &&
                events.contains(A::ValueChanged) && events.contains(A::ObjectReorder) &&
                events.contains(A::ObjectCreated) && events.contains(A::ObjectDestroyed) &&
                events.contains(A::LocationChanged),"accessible Qt notifications");
        qInfo("Qt accessibility notification checks passed");
    } else {
        qInfo("Qt accessibility notification checks skipped because the inactive platform delivered no events");
    }
    qInfo("Accessibility tree, focus, editing, clipped bounds, ranges, menus and live reflow passed");
}

static void checkControlTree(Canvas& canvas,const QString& app) {
    using A=QAccessible;
    auto *pane=A::queryAccessibleInterface(&canvas);
    require(pane && pane->childCount()>0 && pane->childCount()==canvas.controls().size(),
            "every registered control is accessible");
    QSet<QString> keys;
    bool driver=false,fan=false;
    for(int i=0;i<pane->childCount();++i) {
        auto *item=pane->child(i);
        const auto id=item->text(A::Identifier);
        const auto name=item->text(A::Name);
        require(!name.isEmpty() && !id.isEmpty() && !keys.contains(id) &&
                item->actionInterface() && item->state().disabled==item->actionInterface()->actionNames().isEmpty(),
                "distinct named controls with actions only when enabled");
        keys.insert(id);
        if(app!="cabin") continue;
        if(item->role()==A::Dial && name=="Driver") {
            auto *v=item->valueInterface();
            driver=v && v->minimumValue().toDouble()==16 && v->maximumValue().toDouble()==30 &&
                   v->currentValue().toDouble()==20.5 && v->minimumStepSize().toDouble()==.5 &&
                   item->text(A::Value)=="20.5 °C";
        }
        if(name=="Fan speed 3") fan=item->role()==A::RadioButton && item->state().checked;
    }
    if(app=="cabin") require(driver && fan,"driver units and selected fan level");
}
