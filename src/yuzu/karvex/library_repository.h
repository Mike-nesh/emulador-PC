// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

#include <QPixmap>
#include <QString>

class GameListModel;

namespace PlayTime {
class PlayTimeManager;
}

namespace Karvex {

struct LibraryGame {
    QString title;
    QString path;
    QString file_type;
    QString version;
    quint64 program_id = 0;
    quint64 play_time = 0;
    quint64 size_bytes = 0;
    bool favorite = false;
    QPixmap icon;
};

class LibraryRepository {
public:
    LibraryRepository(GameListModel* model, const PlayTime::PlayTimeManager& play_time);

    std::vector<LibraryGame> LoadGames() const;
    bool HasAnyGame() const;
    void ToggleFavorite(quint64 program_id);

private:
    GameListModel* model_;
    const PlayTime::PlayTimeManager& play_time_;
};

} // namespace Karvex
