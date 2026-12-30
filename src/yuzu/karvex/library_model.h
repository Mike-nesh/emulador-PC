// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QAbstractListModel>
#include <QSize>
#include <QStyledItemDelegate>

#include "yuzu/karvex/library_state.h"
#include "yuzu/karvex/thumbnail_cache.h"

namespace Karvex {

class LibraryListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        TitleRole,
        FavoriteRole,
        ProgramIdRole,
    };

    LibraryListModel(LibraryState* state, ThumbnailCache* cache, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    void SetCardSize(const QSize& size);
    void Refresh();

private:
    LibraryState* state_;
    ThumbnailCache* cache_;
    QSize card_size_{160, 220};
};

class LibraryDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit LibraryDelegate(LibraryState* state, QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    LibraryState* state_;
};

} // namespace Karvex
