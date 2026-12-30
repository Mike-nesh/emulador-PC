// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QSlider;
class QComboBox;
class QCheckBox;
class QHideEvent;
class QShowEvent;
class QTimer;

namespace Core {
class System;
}

namespace Karvex {

class SettingsControlsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsControlsPage(Core::System& system, QWidget* parent = nullptr);
    void Load();
    void Save();
    void SetLiveTestEnabled(bool enabled);

signals:
    void SettingsChanged();
    void OpenRemapRequested();
    void OpenVibrationRequested();

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void RefreshDevices();
    void PollButtons();
    void RestoreDefaults();

    Core::System& system_;
    QListWidget* devices_ = nullptr;
    QLabel* live_ = nullptr;
    QSlider* deadzone_l_ = nullptr;
    QSlider* deadzone_r_ = nullptr;
    QComboBox* curve_ = nullptr;
    QCheckBox* vibration_ = nullptr;
    QSlider* vibration_strength_ = nullptr;
    QTimer* poll_timer_ = nullptr;
    bool live_enabled_ = false;
};

} // namespace Karvex
