// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/logo.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include "yuzu/karvex/palette.h"

namespace Karvex {

QPixmap LogoPixmap(int size) {
    const int side = size < 16 ? 16 : size;
    QPixmap pixmap(side, side);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(side);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Graphite());
    painter.drawRoundedRect(QRectF(0, 0, s, s), s * 0.18, s * 0.18);

    QPolygonF diamond;
    diamond << QPointF(s * 0.50, s * 0.12) << QPointF(s * 0.88, s * 0.50)
            << QPointF(s * 0.50, s * 0.88) << QPointF(s * 0.12, s * 0.50);
    painter.setBrush(Amber());
    painter.drawPolygon(diamond);

    QPolygonF inner;
    inner << QPointF(s * 0.50, s * 0.30) << QPointF(s * 0.70, s * 0.50)
          << QPointF(s * 0.50, s * 0.70) << QPointF(s * 0.30, s * 0.50);
    painter.setBrush(Graphite());
    painter.drawPolygon(inner);

    painter.setBrush(Ivory());
    painter.drawRect(QRectF(s * 0.46, s * 0.46, s * 0.08, s * 0.08));
    return pixmap;
}

} // namespace Karvex
