#pragma once

// Include the generated Blood header defining Op before this file.
#include <QtCore/QCache>
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QString>
#include <QtCore/QtMath>
#include <QtGui/QBrush>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>
#include <QtGui/QRadialGradient>
#include <algorithm>

// Keep radial gradients in device pixels. Qt may round a gradient sample
// differently when a clipping edge changes the start of the scanline.
// The cache also avoids recalculating unchanged glows during dial drags.
using GlowCache = QCache<QByteArray,QImage>;
inline void paintFrame(QPainter& p, const Op* ops, int count, const char* utf8, int capacity,
                       GlowCache* glows=nullptr)
{
    if (!ops || count <= 0)
        return;

    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    QFont font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    font.setStyleHint(QFont::SansSerif);
    QPainterPath path;
    bool pathOpen = false;

    for (int i = 0; i < count; ++i) {
        const Op& op = ops[i];
        const QColor ink = QColor::fromRgba(op.ink);
        const QRectF box(op.x, op.y, op.w, op.h);
        const auto stroke = [&] {
            return QPen(QBrush(ink), op.a, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        };

        switch (op.kind) {
        case 1:
            if (op.a <= 0) {
                p.fillRect(box, ink);
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawRoundedRect(box, op.a, op.a);
            }
            break;
        case 2:
            p.setPen(Qt::NoPen);
            p.setBrush(ink);
            p.drawEllipse(box);
            break;
        case 3:
            p.setPen(stroke());
            p.drawLine(QPointF(op.x, op.y), QPointF(op.w, op.h));
            break;
        case 4:
            // Qt counts sixteenths of a degree counterclockwise.
            p.setPen(stroke());
            p.drawArc(box, qRound(-16 * op.b), qRound(-16 * op.c));
            break;
        case 5: {
            if (!utf8 || op.offset < 0 || op.length <= 0 || op.offset > capacity ||
                op.length > capacity - op.offset)
                break;
            font.setPixelSize(std::max(1, qRound(op.a)));
            font.setWeight(static_cast<QFont::Weight>(std::clamp(qRound(op.b), 100, 900)));
            font.setLetterSpacing(QFont::AbsoluteSpacing, op.c);
            p.setFont(font);
            p.setPen(ink);
            const auto align = op.d == 1 ? Qt::AlignHCenter
                             : op.d == 2 ? Qt::AlignRight : Qt::AlignLeft;
            const int flags = int(align | Qt::AlignVCenter) | Qt::TextSingleLine;
            p.drawText(box, flags, QString::fromUtf8(utf8 + op.offset, op.length));
            break;
        }
        case 6: {
            if (box.isEmpty())
                break;
            const auto bounds=p.transform().mapRect(box);
            const auto r=bounds.toAlignedRect().intersected(QRect(0,0,p.device()->width(),p.device()->height()));
            if(r.isEmpty()) break;
            const qreal values[]={bounds.x(),bounds.y(),bounds.width(),bounds.height(),
                                  qreal(r.x()),qreal(r.y()),qreal(r.width()),qreal(r.height()),qreal(op.ink)};
            const QByteArray key(reinterpret_cast<const char*>(values),sizeof values);
            QImage* cached=glows ? glows->object(key) : nullptr;
            QImage layer;
            if(!cached) {
                layer=QImage(r.size(),QImage::Format_ARGB32_Premultiplied);
                layer.fill(Qt::transparent);
                QPainter g(&layer);
                g.setRenderHint(QPainter::Antialiasing);
                QColor clear=ink, dim=ink;
                clear.setAlpha(0);
                dim.setAlphaF(ink.alphaF()*0.4f);
                QRadialGradient glow(0,0,1);
                glow.setColorAt(0,clear);
                glow.setColorAt(0.68,dim);
                glow.setColorAt(0.87,ink);
                glow.setColorAt(1,clear);
                g.translate(bounds.center()-r.topLeft());
                g.scale(bounds.width()/2,bounds.height()/2);
                g.fillRect(QRectF(-1,-1,2,2),QBrush(glow));
                g.end();
                if(glows && layer.sizeInBytes()<=glows->maxCost())
                    glows->insert(key,new QImage(layer),layer.sizeInBytes());
                cached=&layer;
            }
            p.save();
            p.resetTransform();
            p.drawImage(r.topLeft(),*cached);
            p.restore();
            break;
        }
        case 7:
            path.clear();
            path.moveTo(op.x, op.y);
            pathOpen = true;
            [[fallthrough]];
        case 8:
            if (pathOpen)
                path.cubicTo(op.w, op.h, op.a, op.b, op.c, op.d);
            break;
        case 9:
            if (!pathOpen)
                break;
            if (op.a > 0) {
                p.strokePath(path, stroke());
            } else {
                path.closeSubpath();
                p.fillPath(path, ink);
            }
            pathOpen = false;
            break;
        case 10:
            if (op.length < 0 || op.length > count-i-1)
                qFatal("Invalid clip span");
            if (!box.isEmpty() && op.length) {
                // Preserve both the containing viewport and the current
                // damage rectangle. Children use the original coordinates.
                p.save();
                p.setClipRect(box, Qt::IntersectClip);
                paintFrame(p, ops+i+1, op.length, utf8, capacity, glows);
                p.restore();
            }
            i += op.length;
            break;
        default:
            break;
        }
    }
    p.restore();
}
