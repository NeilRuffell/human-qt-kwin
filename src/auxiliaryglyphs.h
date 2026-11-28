// SPDX-FileCopyrightText: 2021-2024 Paul A McAuley <kde@paulmcauley.com>
// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Grassy's traditional decoration icon renderer.

#pragma once

#include <KDecoration3/DecorationButton>
#include <QPainter>
#include <QPainterPath>

namespace Human
{

inline void auxiliaryGlyph(
    QPainter *p,
    const QRectF &area,
    KDecoration3::DecorationButtonType type,
    bool checked,
    const QColor &color)
{
    using Type = KDecoration3::DecorationButtonType;

    p->save();
    p->translate(area.topLeft());
    p->scale(area.width() / 18, area.height() / 18);

    QPen pen(color, 1.6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);

    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    p->setRenderHint(QPainter::Antialiasing);

    QPainterPath path;

    switch (type) {
    case Type::ApplicationMenu:
        for (int y : {5, 9, 13})
            p->drawLine(QPointF(3, y), QPointF(15, y));
        break;

    case Type::OnAllDesktops:
        p->setPen(Qt::NoPen);
        p->setBrush(color);

        for (int x : {3, 10})
            for (int y : {4, 10})
                p->drawRect(QRectF(x, y, 5, 4));
        break;

    case Type::Shade:
        p->drawLine(QPointF(4, 4.5), QPointF(14, 4.5));
        path.moveTo(4, checked ? 8 : 13);
        path.lineTo(9, checked ? 13 : 8);
        path.lineTo(14, checked ? 8 : 13);
        p->drawPath(path);
        break;

    case Type::KeepAbove:
        p->drawEllipse(QRectF(3, 3, 12, 12));
        p->setPen(Qt::NoPen);
        p->setBrush(color);
        p->drawEllipse(QRectF(7.5, 7.5, 3, 3));
        break;

    case Type::KeepBelow:
        p->drawEllipse(QRectF(3, 3, 12, 12));
        p->drawLine(QPointF(7, 7), QPointF(11, 11));
        p->drawLine(QPointF(11, 7), QPointF(7, 11));
        break;

    case Type::ContextHelp:
        path.arcMoveTo(QRectF(6.5, 3.5, 5.5, 5), 150);
        path.arcTo(QRectF(6.5, 3.5, 5.5, 5), 150, -150);
        path.cubicTo(QPointF(12, 9.5),
                     QPointF(9, 7.5),
                     QPointF(9, 11.5));
        p->drawPath(path);
        p->setPen(Qt::NoPen);
        p->setBrush(color);
        p->drawEllipse(QRectF(8, 14, 2, 2));
        break;

    case Type::ExcludeFromCapture:
        path.moveTo(1, 8);
        path.lineTo(17, 8);
        path.moveTo(3.5, 7.5);
        path.quadTo(3.5, 2.5, 6.5, 2.5);
        path.cubicTo(7, 2.5, 8, 3.5, 9, 4);
        path.cubicTo(10, 3.5, 11, 2.5, 12, 2.5);
        path.quadTo(14.5, 2.5, 14.5, 7.5);
        path.closeSubpath();
        path.addEllipse(QRectF(2.5, 9.5, 5.5, 5.5));
        path.addEllipse(QRectF(10, 9.5, 5.5, 5.5));
        path.moveTo(8, 11.5);
        path.lineTo(10, 11.5);
        p->drawPath(path);
        break;

    default:
        break;
    }

    p->restore();
}

}
