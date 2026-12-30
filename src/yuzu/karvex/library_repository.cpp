// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_repository.h"

#include <QRegularExpression>
#include <QStandardItem>

#include "core/play_time_manager.h"
#include "qt_common/config/uisettings.h"
#include "qt_common/game_list/game_list_p.h"
#include "qt_common/game_list/model.h"

namespace Karvex {
namespace {

QString VersionFromTooltip(const QString& tooltip) {
    const QRegularExpression labeled{
        QStringLiteral(R"((?:Version|Versión):\s*([0-9]+(?:\.[0-9]+)*))")};
    const auto labeled_match = labeled.match(tooltip);
    if (labeled_match.hasMatch()) {
        return labeled_match.captured(1);
    }
    const QRegularExpression numeric{QStringLiteral(R"(([0-9]+\.[0-9]+(?:\.[0-9]+)*))")};
    const auto numeric_match = numeric.match(tooltip);
    if (numeric_match.hasMatch()) {
        return numeric_match.captured(1);
    }
    return QStringLiteral("1.0.0");
}

void CollectFromItem(const QStandardItem* item, const PlayTime::PlayTimeManager& play_time,
                     std::vector<LibraryGame>& games) {
    if (item == nullptr) {
        return;
    }
    if (item->data(GameListItem::TypeRole).value<GameListItemType>() != GameListItemType::Game) {
        return;
    }
    LibraryGame game;
    game.path = item->data(GameListItemPath::FullPathRole).toString();
    game.title = item->data(GameListItemPath::TitleRole).toString();
    if (game.title.isEmpty()) {
        game.title = item->data(Qt::DisplayRole).toString();
    }
    game.file_type = item->data(GameListItemPath::FileTypeRole).toString();
    game.program_id = item->data(GameListItemPath::ProgramIdRole).toULongLong();
    game.version = VersionFromTooltip(item->data(Qt::ToolTipRole).toString());
    game.icon = item->data(Qt::DecorationRole).value<QPixmap>();
    game.favorite = UISettings::values.favorited_ids.contains(game.program_id);
    game.play_time = play_time.GetPlayTime(game.program_id);
    if (const QStandardItem* parent = item->parent()) {
        if (const QStandardItem* size_item = parent->child(item->row(), GameListModel::COLUMN_SIZE)) {
            game.size_bytes = size_item->data(GameListItemSize::SizeRole).toULongLong();
        }
    } else if (item->model() != nullptr) {
        const QModelIndex size_index =
            item->model()->index(item->row(), GameListModel::COLUMN_SIZE, item->index().parent());
        game.size_bytes = size_index.data(GameListItemSize::SizeRole).toULongLong();
    }
    games.push_back(std::move(game));
}

void Walk(const QStandardItem* parent, const PlayTime::PlayTimeManager& play_time,
          std::vector<LibraryGame>& games, bool skip_favorites) {
    if (parent == nullptr) {
        return;
    }
    for (int row = 0; row < parent->rowCount(); ++row) {
        const QStandardItem* child = parent->child(row, 0);
        if (child == nullptr) {
            continue;
        }
        const auto type = child->data(GameListItem::TypeRole).value<GameListItemType>();
        if (skip_favorites && type == GameListItemType::Favorites) {
            continue;
        }
        if (type == GameListItemType::Game) {
            CollectFromItem(child, play_time, games);
            continue;
        }
        Walk(child, play_time, games, false);
    }
}

} // namespace

LibraryRepository::LibraryRepository(GameListModel* model,
                                     const PlayTime::PlayTimeManager& play_time)
    : model_(model), play_time_(play_time) {}

std::vector<LibraryGame> LibraryRepository::LoadGames() const {
    std::vector<LibraryGame> games;
    if (model_ == nullptr) {
        return games;
    }
    Walk(model_->invisibleRootItem(), play_time_, games, !model_->IsFlat());
    std::vector<LibraryGame> unique;
    unique.reserve(games.size());
    for (LibraryGame& game : games) {
        bool seen = false;
        for (const LibraryGame& existing : unique) {
            if (existing.path == game.path) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            unique.push_back(std::move(game));
        }
    }
    return unique;
}

bool LibraryRepository::HasAnyGame() const {
    return !LoadGames().empty();
}

void LibraryRepository::ToggleFavorite(quint64 program_id) {
    if (model_ != nullptr && program_id != 0) {
        model_->ToggleFavorite(program_id);
    }
}

} // namespace Karvex
