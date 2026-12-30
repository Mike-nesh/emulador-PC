// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/thumbnail_cache.h"

#include <QImage>
#include <QPainter>

#include "yuzu/karvex/palette.h"

namespace Karvex {
namespace {

bool PixmapMissing(const QPixmap& pixmap) {
    if (pixmap.isNull() || pixmap.width() <= 0 || pixmap.height() <= 0) {
        return true;
    }
    const QImage image = pixmap.toImage();
    if (image.isNull()) {
        return true;
    }
    const int step_x = image.width() > 8 ? image.width() / 8 : 1;
    const int step_y = image.height() > 8 ? image.height() / 8 : 1;
    for (int y = 0; y < image.height(); y += step_y) {
        for (int x = 0; x < image.width(); x += step_x) {
            if (qAlpha(image.pixel(x, y)) > 8) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

QPixmap MakePlaceholder(const QSize& size, const QString& title) {
    QPixmap pixmap(size);
    pixmap.fill(Surface());
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(Border(), 2));
    painter.drawRoundedRect(QRect(1, 1, size.width() - 2, size.height() - 2), 6, 6);
    painter.setPen(Amber());
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(size.height() / 8);
    painter.setFont(font);
    const QString letter = title.isEmpty() ? QStringLiteral("?") : title.left(1).toUpper();
    painter.drawText(pixmap.rect(), Qt::AlignCenter, letter);
    return pixmap;
}

ThumbnailCache::ThumbnailCache(int capacity) : capacity_(capacity < 8 ? 8 : capacity) {}

QPixmap ThumbnailCache::Get(const QString& key, const QPixmap& source, const QSize& size) {
    const QString composed = key + QLatin1Char('#') + QString::number(size.width()) +
                             QLatin1Char('x') + QString::number(size.height());
    const std::string map_key = composed.toStdString();
    const auto found = index_.find(map_key);
    if (found != index_.end()) {
        order_.splice(order_.begin(), order_, found->second);
        return found->second->pixmap;
    }

    QPixmap scaled;
    if (PixmapMissing(source)) {
        scaled = MakePlaceholder(size, key);
    } else {
        scaled = source.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (scaled.size() != size) {
            QPixmap canvas(size);
            canvas.fill(Graphite());
            QPainter painter(&canvas);
            const int x = (size.width() - scaled.width()) / 2;
            const int y = (size.height() - scaled.height()) / 2;
            painter.drawPixmap(x, y, scaled);
            scaled = canvas;
        }
    }

    order_.push_front(Entry{QString::fromStdString(map_key), scaled});
    index_[map_key] = order_.begin();
    while (static_cast<int>(order_.size()) > capacity_) {
        index_.erase(order_.back().key.toStdString());
        order_.pop_back();
    }
    return scaled;
}

void ThumbnailCache::Clear() {
    order_.clear();
    index_.clear();
}

int ThumbnailCache::Size() const {
    return static_cast<int>(order_.size());
}

} // namespace Karvex
