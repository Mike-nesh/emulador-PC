// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QCheckBox;
class QComboBox;
class QSpinBox;
class QListWidget;

namespace Karvex {

class SettingsExperimentalPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsExperimentalPage(QWidget* parent = nullptr);
    void Load();
    void Save();

signals:
    void SettingsChanged();

private:
    QCheckBox* reference_ = nullptr;
    QCheckBox* safe_cache_ = nullptr;
    QCheckBox* memory_budget_ = nullptr;
    QCheckBox* precise_readback_ = nullptr;
    QCheckBox* cost_textures_ = nullptr;
    QCheckBox* safe_recompress_ = nullptr;
    QSpinBox* lod_bias_ = nullptr;
    QCheckBox* shader_cse_ = nullptr;
    QCheckBox* pipeline_warmup_ = nullptr;
    QSpinBox* pipeline_workers_ = nullptr;
    QCheckBox* skip_state_ = nullptr;
    QCheckBox* macro_verify_ = nullptr;
    QCheckBox* io_readahead_ = nullptr;
    QCheckBox* cpu_tuning_ = nullptr;
    QCheckBox* short_presses_ = nullptr;
    QSpinBox* frames_in_flight_ = nullptr;
};

class SettingsGeneralPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsGeneralPage(QWidget* parent = nullptr);
    void Load();
    void Save();
    void RefreshFolders();

signals:
    void SettingsChanged();
    void LanguageChanged(const QString& locale);
    void ThemeChanged();
    void ClassicViewRequested();
    void OpenFullSettingsRequested();
    void AboutRequested();
    void AddFolderRequested();
    void FoldersChanged();

private:
    QComboBox* language_ = nullptr;
    QComboBox* theme_ = nullptr;
    QListWidget* folders_ = nullptr;
};

} // namespace Karvex
