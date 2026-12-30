// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

#include <QObject>
#include <QString>

#include "yuzu/karvex/library_policy.h"
#include "yuzu/karvex/library_repository.h"

namespace Karvex {

class LibraryState : public QObject {
    Q_OBJECT

public:
    explicit LibraryState(QObject* parent = nullptr);

    void SetGames(std::vector<LibraryGame> games);
    void SetSection(LibrarySection section);
    void SetSort(LibrarySort sort);
    void SetQuery(const QString& query);
    void SetCompact(bool compact);
    void SelectPath(const QString& path);

    const std::vector<LibraryGame>& Games() const;
    const std::vector<int>& Visible() const;
    const LibraryGame* Selected() const;
    LibrarySection Section() const;
    LibrarySort Sort() const;
    QString Query() const;
    bool Compact() const;
    QString SelectedPath() const;
    int SelectedVisibleIndex() const;

signals:
    void Changed();
    void SelectionChanged();

private:
    void Rebuild();

    std::vector<LibraryGame> games_;
    std::vector<int> visible_;
    LibrarySection section_ = LibrarySection::All;
    LibrarySort sort_ = LibrarySort::Alphabetical;
    QString query_;
    QString selected_path_;
    bool compact_ = false;
};

} // namespace Karvex
