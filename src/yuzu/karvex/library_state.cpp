// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_state.h"

namespace Karvex {

LibraryState::LibraryState(QObject* parent) : QObject(parent) {}

void LibraryState::SetGames(std::vector<LibraryGame> games) {
    games_ = std::move(games);
    Rebuild();
}

void LibraryState::SetSection(LibrarySection section) {
    section_ = section;
    Rebuild();
}

void LibraryState::SetSort(LibrarySort sort) {
    sort_ = sort;
    Rebuild();
}

void LibraryState::SetQuery(const QString& query) {
    query_ = query;
    Rebuild();
}

void LibraryState::SetCompact(bool compact) {
    compact_ = compact;
    emit Changed();
}

void LibraryState::SelectPath(const QString& path) {
    selected_path_ = path;
    emit SelectionChanged();
}

const std::vector<LibraryGame>& LibraryState::Games() const {
    return games_;
}

const std::vector<int>& LibraryState::Visible() const {
    return visible_;
}

const LibraryGame* LibraryState::Selected() const {
    for (const LibraryGame& game : games_) {
        if (game.path == selected_path_) {
            return &game;
        }
    }
    if (!visible_.empty()) {
        return &games_[static_cast<std::size_t>(visible_.front())];
    }
    return nullptr;
}

LibrarySection LibraryState::Section() const {
    return section_;
}

LibrarySort LibraryState::Sort() const {
    return sort_;
}

QString LibraryState::Query() const {
    return query_;
}

bool LibraryState::Compact() const {
    return compact_;
}

QString LibraryState::SelectedPath() const {
    return selected_path_;
}

int LibraryState::SelectedVisibleIndex() const {
    for (int i = 0; i < static_cast<int>(visible_.size()); ++i) {
        if (games_[static_cast<std::size_t>(visible_[static_cast<std::size_t>(i)])].path ==
            selected_path_) {
            return i;
        }
    }
    return visible_.empty() ? -1 : 0;
}

void LibraryState::Rebuild() {
    std::vector<PolicyGame> policy;
    policy.reserve(games_.size());
    for (const LibraryGame& game : games_) {
        PolicyGame item;
        item.title = game.title.toStdString();
        item.path = game.path.toStdString();
        item.program_id = game.program_id;
        item.play_time = game.play_time;
        item.favorite = game.favorite;
        policy.push_back(std::move(item));
    }
    const auto indices = FilterAndSort(policy, section_, sort_, query_.toStdString());
    visible_.clear();
    visible_.reserve(indices.size());
    for (std::size_t index : indices) {
        visible_.push_back(static_cast<int>(index));
    }
    if (Selected() == nullptr && !visible_.empty()) {
        selected_path_ = games_[static_cast<std::size_t>(visible_.front())].path;
    }
    emit Changed();
    emit SelectionChanged();
}

} // namespace Karvex
