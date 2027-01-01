#pragma once
#include <QtCore/QRectF>
#include <QtCore/QString>
#include <QtCore/QVector>

struct DesktopKey {
    int id=0, role=0, part=0;
    bool operator==(const DesktopKey& other) const {
        return id==other.id && role==other.role && part==other.part;
    }
    bool operator!=(const DesktopKey& other) const { return !(*this==other); }
};

struct DesktopControl {
    DesktopKey key;
    QRectF box;
    QString name, text, placeholder;
    int value=0, low=0, high=0;
    bool enabled=false, focused=false, checked=false, selected=false, offscreen=false, hasMenu=false;
    double unitStep=1.;
};
