// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QSlider;
class QCheckBox;
class QLabel;

namespace Karvex {

class SettingsGraphicsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsGraphicsPage(QWidget* parent = nullptr);
    void Load();
    void Save();

signals:
    void SettingsChanged();

private:
    void ApplyProfileFromCombo();
    void SyncProfileCombo();
    void UpdateSharpenLabel();

    QComboBox* profile_ = nullptr;
    QComboBox* resolution_ = nullptr;
    QComboBox* aa_ = nullptr;
    QComboBox* filter_ = nullptr;
    QSlider* sharpen_ = nullptr;
    QLabel* sharpen_label_ = nullptr;
    QComboBox* anisotropy_ = nullptr;
    QComboBox* astc_decode_ = nullptr;
    QComboBox* astc_recompress_ = nullptr;
    QSlider* cas_ = nullptr;
    QSlider* contrast_ = nullptr;
    QSlider* saturation_ = nullptr;
    QSlider* exposure_ = nullptr;
    QComboBox* output_height_ = nullptr;
    QCheckBox* dynamic_output_ = nullptr;
};

} // namespace Karvex
