// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QTabWidget;
class QPushButton;

namespace Core {
class System;
}

namespace Karvex {

class SettingsGraphicsPage;
class SettingsControlsPage;
class SettingsExperimentalPage;
class SettingsGeneralPage;

class SettingsHub : public QWidget {
    Q_OBJECT

public:
    explicit SettingsHub(Core::System& system, QWidget* parent = nullptr);

    void Load();
    void Save();
    void RefreshFolders();
    void StopLiveTest();

signals:
    void BackRequested();
    void SettingsChanged();
    void LanguageChanged(const QString& locale);
    void ThemeChanged();
    void ClassicViewRequested();
    void OpenFullSettingsRequested();
    void AboutRequested();
    void AddFolderRequested();
    void OpenVibrationRequested();

private:
    QTabWidget* tabs_ = nullptr;
    SettingsGraphicsPage* graphics_ = nullptr;
    SettingsControlsPage* controls_ = nullptr;
    SettingsExperimentalPage* experimental_ = nullptr;
    SettingsGeneralPage* general_ = nullptr;
};

} // namespace Karvex
