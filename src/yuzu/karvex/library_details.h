// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

#include "yuzu/karvex/library_repository.h"

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace Karvex {

class LibraryDetails : public QWidget {
    Q_OBJECT

public:
    explicit LibraryDetails(QWidget* parent = nullptr);
    void SetGame(const LibraryGame* game);

signals:
    void BackRequested();
    void PlayRequested();
    void PlayGlobalRequested();
    void ConfigureRequested();
    void FavoriteRequested();
    void OpenSaveRequested();
    void OpenModRequested();
    void OpenCacheRequested();
    void ContextRequested();

private:
    QLabel* art_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* meta_ = nullptr;
    QPushButton* favorite_ = nullptr;
};

} // namespace Karvex
