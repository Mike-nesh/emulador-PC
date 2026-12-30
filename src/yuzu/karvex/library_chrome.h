// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

#include "yuzu/karvex/library_repository.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QComboBox;

namespace Karvex {

class LibraryTopBar : public QWidget {
    Q_OBJECT

public:
    explicit LibraryTopBar(QWidget* parent = nullptr);

    void SetSection(int section);
    void SetControllerText(const QString& text);
    void FocusSearch();
    QString Query() const;

signals:
    void SectionChosen(int section);
    void SettingsChosen();
    void QueryChanged(const QString& query);
    void SearchRequested();

private:
    QPushButton* library_btn_ = nullptr;
    QPushButton* favorites_btn_ = nullptr;
    QPushButton* recents_btn_ = nullptr;
    QLineEdit* search_ = nullptr;
    QLabel* controller_ = nullptr;
};

class LibraryHero : public QWidget {
    Q_OBJECT

public:
    explicit LibraryHero(QWidget* parent = nullptr);
    void SetGame(const LibraryGame* game);

signals:
    void PlayRequested();
    void OptionsRequested();

private:
    QLabel* art_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* meta_ = nullptr;
    QPushButton* play_ = nullptr;
    QPushButton* options_ = nullptr;
};

class LibraryFooter : public QWidget {
    Q_OBJECT

public:
    explicit LibraryFooter(QWidget* parent = nullptr);
    void SetLegends(const QString& confirm, const QString& back, const QString& search,
                    const QString& favorite);

private:
    QLabel* legend_ = nullptr;
};

class LibraryEmpty : public QWidget {
    Q_OBJECT

public:
    explicit LibraryEmpty(QWidget* parent = nullptr);
    void SetCopy(const QString& title, const QString& hint);

signals:
    void AddFolderRequested();

private:
    QLabel* title_ = nullptr;
    QLabel* hint_ = nullptr;
};

class LibraryTools : public QWidget {
    Q_OBJECT

public:
    explicit LibraryTools(QWidget* parent = nullptr);
    void SetCompact(bool compact);
    void SetSort(int sort);

signals:
    void CompactToggled(bool compact);
    void SortChanged(int sort);

private:
    QPushButton* compact_btn_ = nullptr;
    QComboBox* sort_box_ = nullptr;
};

} // namespace Karvex
