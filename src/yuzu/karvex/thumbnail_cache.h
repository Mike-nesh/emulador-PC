// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <list>
#include <unordered_map>

#include <QPixmap>
#include <QSize>
#include <QString>

namespace Karvex {

class ThumbnailCache {
public:
    explicit ThumbnailCache(int capacity = 64);

    QPixmap Get(const QString& key, const QPixmap& source, const QSize& size);
    void Clear();
    int Size() const;

private:
    struct Entry {
        QString key;
        QPixmap pixmap;
    };

    int capacity_;
    std::list<Entry> order_;
    std::unordered_map<std::string, std::list<Entry>::iterator> index_;
};

QPixmap MakePlaceholder(const QSize& size, const QString& title);

} // namespace Karvex
