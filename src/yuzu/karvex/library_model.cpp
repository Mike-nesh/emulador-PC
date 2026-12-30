// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_model.h"

#include <QPainter>
#include <QPainterPath>
#include <QStyle>

#include "yuzu/karvex/palette.h"

namespace Karvex {

LibraryListModel::LibraryListModel(LibraryState* state, ThumbnailCache* cache, QObject* parent)
    : QAbstractListModel(parent), state_(state), cache_(cache) {}

int LibraryListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid() || state_ == nullptr) {
        return 0;
    }
    return static_cast<int>(state_->Visible().size());
}

QVariant LibraryListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || state_ == nullptr) {
        return {};
    }
    const auto& visible = state_->Visible();
    if (index.row() < 0 || index.row() >= static_cast<int>(visible.size())) {
        return {};
    }
    const LibraryGame& game =
        state_->Games()[static_cast<std::size_t>(visible[static_cast<std::size_t>(index.row())])];
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return game.title;
    case PathRole:
        return game.path;
    case FavoriteRole:
        return game.favorite;
    case ProgramIdRole:
        return QVariant::fromValue(game.program_id);
    case Qt::DecorationRole:
        if (cache_ == nullptr) {
            return game.icon;
        }
        return cache_->Get(game.path, game.icon, card_size_);
    default:
        return {};
    }
}

void LibraryListModel::SetCardSize(const QSize& size) {
    card_size_ = size;
}

void LibraryListModel::Refresh() {
    beginResetModel();
    endResetModel();
}

LibraryDelegate::LibraryDelegate(LibraryState* state, QObject* parent)
    : QStyledItemDelegate(parent), state_(state) {}

void LibraryDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                            const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const QRect rect = option.rect.adjusted(6, 6, -6, -6);
    const bool selected = option.state & QStyle::State_Selected;
    const bool compact = state_ != nullptr && state_->Compact();

    painter->setPen(Qt::NoPen);
    painter->setBrush(Surface());
    painter->drawRoundedRect(rect, 8, 8);

    const QPixmap art = index.data(Qt::DecorationRole).value<QPixmap>();
    if (compact) {
        const QRect art_rect(rect.left() + 8, rect.top() + 6, rect.height() - 12, rect.height() - 12);
        if (!art.isNull()) {
            painter->drawPixmap(art_rect, art);
        }
        painter->setPen(Ivory());
        painter->drawText(rect.adjusted(art_rect.width() + 16, 0, -8, 0),
                          Qt::AlignVCenter | Qt::AlignLeft, index.data(Qt::DisplayRole).toString());
    } else {
        const int art_h = rect.height() - 36;
        const QRect art_rect(rect.left() + 8, rect.top() + 8, rect.width() - 16, art_h);
        if (!art.isNull()) {
            painter->drawPixmap(art_rect, art.scaled(art_rect.size(), Qt::KeepAspectRatio,
                                                     Qt::SmoothTransformation));
        }
        painter->setPen(Ivory());
        painter->drawText(QRect(rect.left() + 8, rect.bottom() - 26, rect.width() - 16, 22),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          painter->fontMetrics().elidedText(index.data(Qt::DisplayRole).toString(),
                                                            Qt::ElideRight, rect.width() - 16));
    }

    if (index.data(LibraryListModel::FavoriteRole).toBool()) {
        painter->setPen(Amber());
        painter->drawText(rect.adjusted(0, 4, -8, 0), Qt::AlignTop | Qt::AlignRight,
                          QStringLiteral("★"));
    }

    QPen border(selected || (option.state & QStyle::State_HasFocus) ? Amber() : Border(),
                selected ? 3 : 1);
    painter->setPen(border);
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(rect, 8, 8);
    painter->restore();
}

QSize LibraryDelegate::sizeHint(const QStyleOptionViewItem& option,
                                const QModelIndex& index) const {
    Q_UNUSED(index);
    if (state_ != nullptr && state_->Compact()) {
        return QSize(option.rect.width() > 0 ? option.rect.width() : 480, 56);
    }
    return QSize(168, 236);
}

} // namespace Karvex
