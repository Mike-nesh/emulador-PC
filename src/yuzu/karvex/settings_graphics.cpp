// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/settings_graphics.h"

#include <initializer_list>
#include <utility>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVariant>
#include <QVBoxLayout>

#include "yuzu/karvex/library_policy.h"
#include "yuzu/karvex/visual_profile.h"

import common.settings;

namespace Karvex {
namespace {

void FillEnum(QComboBox* box, std::initializer_list<std::pair<int, const char*>> items) {
    box->clear();
    for (const auto& item : items) {
        box->addItem(QString::fromUtf8(item.second), item.first);
    }
}

int ComboValue(const QComboBox* box) {
    const QVariant data = box->currentData();
    if (!data.isValid()) {
        return 0;
    }
    return data.toInt();
}

void SelectValue(QComboBox* box, int value) {
    const int index = box->findData(value);
    if (index >= 0) {
        box->setCurrentIndex(index);
    }
}

QSlider* MakeSlider(QWidget* parent, int min, int max) {
    auto* slider = new QSlider(Qt::Horizontal, parent);
    slider->setRange(min, max);
    return slider;
}

} // namespace

SettingsGraphicsPage::SettingsGraphicsPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    auto* note = new QLabel(
        QStringLiteral("La resolución interna es la del juego. La salida a 720p/1080p/1440p se "
                       "reconstruye: no es 1080p nativo universal. La nitidez CAS no sustituye a "
                       "FSR cuando FSR está activo."),
        this);
    note->setWordWrap(true);
    root->addWidget(note);

    auto* form = new QFormLayout();
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    profile_ = new QComboBox(this);
    profile_->addItem(QStringLiteral("Personalizado"), static_cast<int>(VisualProfile::Custom));
    profile_->addItem(QStringLiteral("Original"), static_cast<int>(VisualProfile::Original));
    profile_->addItem(QStringLiteral("Mejorado"), static_cast<int>(VisualProfile::Enhanced));
    profile_->addItem(QStringLiteral("Ligero"), static_cast<int>(VisualProfile::Light));

    resolution_ = new QComboBox(this);
    FillEnum(resolution_, {{0, "1/4"},
                           {1, "1/2"},
                           {2, "3/4"},
                           {3, "1x"},
                           {4, "5/4"},
                           {5, "3/2"},
                           {6, "2x"},
                           {7, "3x"},
                           {8, "4x"},
                           {9, "5x"},
                           {10, "6x"},
                           {11, "7x"},
                           {12, "8x"}});
    aa_ = new QComboBox(this);
    FillEnum(aa_, {{0, "Ninguno"}, {1, "FXAA"}, {2, "SMAA"}});
    filter_ = new QComboBox(this);
    FillEnum(filter_, {{0, "Vecino más cercano"},
                       {1, "Bilineal"},
                       {2, "Bicúbico"},
                       {3, "Gaussiano"},
                       {4, "Lanczos"},
                       {5, "ScaleForce"},
                       {6, "FSR"},
                       {7, "Área"},
                       {8, "Zero-Tangent"},
                       {9, "B-Spline"},
                       {10, "Mitchell"},
                       {11, "Spline1"},
                       {12, "MMPX"},
                       {13, "SGSR"},
                       {14, "SGSR de bordes"}});
    sharpen_ = MakeSlider(this, 0, 200);
    sharpen_->setInvertedAppearance(true);
    sharpen_label_ = new QLabel(this);
    sharpen_label_->setWordWrap(true);
    anisotropy_ = new QComboBox(this);
    FillEnum(anisotropy_, {{0, "Automática"}, {1, "Predeterminada"}, {2, "2x"}, {3, "4x"}, {4, "8x"},
                           {5, "16x"}});
    astc_decode_ = new QComboBox(this);
    FillEnum(astc_decode_, {{0, "CPU"}, {1, "GPU"}, {2, "CPU asíncrona"}});
    astc_recompress_ = new QComboBox(this);
    FillEnum(astc_recompress_, {{0, "Sin recomprimir"}, {1, "BC1"}, {2, "BC3"}});
    cas_ = MakeSlider(this, 0, 100);
    contrast_ = MakeSlider(this, -20, 20);
    saturation_ = MakeSlider(this, -20, 20);
    exposure_ = MakeSlider(this, -50, 50);
    output_height_ = new QComboBox(this);
    FillEnum(output_height_, {{0, "Tamaño de ventana"}, {720, "720"}, {1080, "1080"}, {1440, "1440"}});
    dynamic_output_ = new QCheckBox(QStringLiteral("Escala de salida dinámica"), this);

    form->addRow(QStringLiteral("Perfil"), profile_);
    form->addRow(QStringLiteral("Resolución interna"), resolution_);
    form->addRow(QStringLiteral("Antialiasing"), aa_);
    form->addRow(QStringLiteral("Filtro"), filter_);
    form->addRow(QStringLiteral("Nitidez FSR"), sharpen_);
    form->addRow(QString(), sharpen_label_);
    form->addRow(QStringLiteral("Anisotropía"), anisotropy_);
    form->addRow(QStringLiteral("Decodificación ASTC"), astc_decode_);
    form->addRow(QStringLiteral("Recompresión ASTC"), astc_recompress_);
    form->addRow(QStringLiteral("Nitidez CAS"), cas_);
    form->addRow(QStringLiteral("Contraste"), contrast_);
    form->addRow(QStringLiteral("Saturación"), saturation_);
    form->addRow(QStringLiteral("Exposición"), exposure_);
    form->addRow(QStringLiteral("Altura de salida reconstruida"), output_height_);
    form->addRow(QString(), dynamic_output_);
    root->addLayout(form);

    auto* reset = new QPushButton(QStringLiteral("Restablecer al original"), this);
    root->addWidget(reset);
    root->addStretch();

    connect(profile_, QOverload<int>::of(&QComboBox::activated), this,
            [this](int) { ApplyProfileFromCombo(); });
    connect(sharpen_, &QSlider::valueChanged, this, [this](int) { UpdateSharpenLabel(); });
    connect(reset, &QPushButton::clicked, this, [this] {
        ResetVisualOptions();
        Load();
        emit SettingsChanged();
    });
    Load();
}

void SettingsGraphicsPage::Load() {
    SelectValue(resolution_, static_cast<int>(Settings::values.resolution_setup.GetValue()));
    SelectValue(aa_, static_cast<int>(Settings::values.anti_aliasing.GetValue()));
    SelectValue(filter_, static_cast<int>(Settings::values.scaling_filter.GetValue()));
    sharpen_->setValue(Settings::values.fsr_sharpening_slider.GetValue());
    UpdateSharpenLabel();
    SelectValue(anisotropy_, static_cast<int>(Settings::values.max_anisotropy.GetValue()));
    SelectValue(astc_decode_, static_cast<int>(Settings::values.accelerate_astc.GetValue()));
    SelectValue(astc_recompress_, static_cast<int>(Settings::values.astc_recompression.GetValue()));
    cas_->setValue(Settings::values.karvex_cas_sharpness.GetValue());
    contrast_->setValue(Settings::values.karvex_contrast.GetValue());
    saturation_->setValue(Settings::values.karvex_saturation.GetValue());
    exposure_->setValue(Settings::values.karvex_exposure.GetValue());
    SelectValue(output_height_, Settings::values.karvex_output_height.GetValue());
    dynamic_output_->setChecked(Settings::values.karvex_dynamic_output.GetValue());
    SyncProfileCombo();
}

void SettingsGraphicsPage::Save() {
    Settings::values.resolution_setup.SetValue(
        static_cast<Settings::ResolutionSetup>(ComboValue(resolution_)));
    Settings::values.anti_aliasing.SetValue(static_cast<Settings::AntiAliasing>(ComboValue(aa_)));
    Settings::values.scaling_filter.SetValue(
        static_cast<Settings::ScalingFilter>(ComboValue(filter_)));
    Settings::values.fsr_sharpening_slider.SetValue(sharpen_->value());
    Settings::values.max_anisotropy.SetValue(
        static_cast<Settings::AnisotropyMode>(ComboValue(anisotropy_)));
    Settings::values.accelerate_astc.SetValue(
        static_cast<Settings::AstcDecodeMode>(ComboValue(astc_decode_)));
    Settings::values.astc_recompression.SetValue(
        static_cast<Settings::AstcRecompression>(ComboValue(astc_recompress_)));
    Settings::values.karvex_cas_sharpness.SetValue(cas_->value());
    Settings::values.karvex_contrast.SetValue(contrast_->value());
    Settings::values.karvex_saturation.SetValue(saturation_->value());
    Settings::values.karvex_exposure.SetValue(exposure_->value());
    Settings::values.karvex_output_height.SetValue(ComboValue(output_height_));
    Settings::values.karvex_dynamic_output.SetValue(dynamic_output_->isChecked());
    emit SettingsChanged();
}

void SettingsGraphicsPage::ApplyProfileFromCombo() {
    const auto profile = static_cast<VisualProfile>(ComboValue(profile_));
    if (profile == VisualProfile::Custom) {
        return;
    }
    ApplyVisualProfile(profile);
    Load();
    emit SettingsChanged();
}

void SettingsGraphicsPage::SyncProfileCombo() {
    SelectValue(profile_, static_cast<int>(CurrentVisualProfile()));
}

void SettingsGraphicsPage::UpdateSharpenLabel() {
    sharpen_label_->setText(
        QStringLiteral("%1%  (más a la derecha, más nitidez; el valor interno de Eden va invertido)")
            .arg(FsrDisplayPercent(sharpen_->value())));
}

} // namespace Karvex
