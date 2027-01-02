// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/settings_controls.h"

#include <cmath>
#include <string>
#include <utility>

#include <QCheckBox>
#include <QHideEvent>
#include <QShowEvent>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

#include "core/core.h"
#include "hid_core/frontend/emulated_controller.h"
#include "hid_core/hid_core.h"
#include "input_common/karvex/device_info.h"

import common;
import common.settings;

namespace Karvex {
namespace {

QString LayoutName(InputCommon::Karvex::FaceLayout layout) {
    switch (layout) {
    case InputCommon::Karvex::FaceLayout::Xbox:
        return QStringLiteral("Xbox");
    case InputCommon::Karvex::FaceLayout::Nintendo:
        return QStringLiteral("Nintendo");
    case InputCommon::Karvex::FaceLayout::PlayStation:
        return QStringLiteral("PlayStation");
    case InputCommon::Karvex::FaceLayout::Unknown:
    default:
        return QStringLiteral("desconocido");
    }
}

int DeadzonePercent(const std::string& analog) {
    const Common::ParamPackage params{analog};
    return static_cast<int>(std::lround(params.Get("deadzone", 0.15f) * 100.0f));
}

void StoreDeadzone(std::string& analog, int percent) {
    if (percent == DeadzonePercent(analog)) {
        return;
    }
    Common::ParamPackage params{analog};
    params.Set("deadzone", static_cast<float>(percent) / 100.0f);
    analog = params.Serialize();
}

} // namespace

SettingsControlsPage::SettingsControlsPage(Core::System& system, QWidget* parent)
    : QWidget(parent), system_(system) {
    auto* root = new QVBoxLayout(this);
    devices_ = new QListWidget(this);
    live_ = new QLabel(QStringLiteral("La prueba de botones solo corre en esta página."), this);
    live_->setWordWrap(true);
    deadzone_l_ = new QSlider(Qt::Horizontal, this);
    deadzone_r_ = new QSlider(Qt::Horizontal, this);
    deadzone_l_->setRange(0, 50);
    deadzone_r_->setRange(0, 50);
    curve_ = new QComboBox(this);
    curve_->addItem(QStringLiteral("Lineal"), 0);
    curve_->addItem(QStringLiteral("Precisa"), 1);
    curve_->addItem(QStringLiteral("Respuesta"), 2);
    vibration_ = new QCheckBox(QStringLiteral("Vibración del jugador 1"), this);
    vibration_strength_ = new QSlider(Qt::Horizontal, this);
    vibration_strength_->setRange(0, 150);

    auto* form = new QFormLayout();
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->addRow(QStringLiteral("Zona muerta stick izquierdo"), deadzone_l_);
    form->addRow(QStringLiteral("Zona muerta stick derecho"), deadzone_r_);
    form->addRow(QStringLiteral("Curva de stick"), curve_);
    form->addRow(vibration_);
    form->addRow(QStringLiteral("Intensidad de vibración"), vibration_strength_);

    auto* remap = new QPushButton(QStringLiteral("Abrir remapeo completo"), this);
    auto* rumble = new QPushButton(QStringLiteral("Abrir prueba de vibración"), this);
    auto* restore = new QPushButton(QStringLiteral("Restaurar controles"), this);

    root->addWidget(new QLabel(QStringLiteral("Dispositivos detectados"), this));
    root->addWidget(devices_);
    root->addWidget(live_);
    root->addLayout(form);
    root->addWidget(remap);
    root->addWidget(rumble);
    root->addWidget(restore);
    root->addStretch();

    poll_timer_ = new QTimer(this);
    poll_timer_->setInterval(50);
    connect(poll_timer_, &QTimer::timeout, this, &SettingsControlsPage::PollButtons);
    connect(remap, &QPushButton::clicked, this, &SettingsControlsPage::OpenRemapRequested);
    connect(rumble, &QPushButton::clicked, this, &SettingsControlsPage::OpenVibrationRequested);
    connect(restore, &QPushButton::clicked, this, &SettingsControlsPage::RestoreDefaults);
    Load();
}

void SettingsControlsPage::Load() {
    RefreshDevices();
    auto& players = Settings::values.players.GetValue();
    deadzone_l_->setValue(DeadzonePercent(players[0].analogs[Settings::NativeAnalog::LStick]));
    deadzone_r_->setValue(DeadzonePercent(players[0].analogs[Settings::NativeAnalog::RStick]));
    const int curve = Settings::values.karvex_stick_curve.GetValue();
    curve_->setCurrentIndex(curve_->findData(curve));
    vibration_->setChecked(players[0].vibration_enabled);
    vibration_strength_->setValue(players[0].vibration_strength);
}

void SettingsControlsPage::Save() {
    auto& players = Settings::values.players.GetValue();
    StoreDeadzone(players[0].analogs[Settings::NativeAnalog::LStick], deadzone_l_->value());
    StoreDeadzone(players[0].analogs[Settings::NativeAnalog::RStick], deadzone_r_->value());
    players[0].vibration_enabled = vibration_->isChecked();
    players[0].vibration_strength = vibration_strength_->value();
    Settings::values.karvex_stick_curve.SetValue(curve_->currentData().toInt());
    emit SettingsChanged();
}

void SettingsControlsPage::SetLiveTestEnabled(bool enabled) {
    live_enabled_ = enabled;
    if (enabled && isVisible()) {
        poll_timer_->start();
    } else {
        poll_timer_->stop();
        live_->setText(QStringLiteral("La prueba de botones solo corre en esta página."));
    }
}

void SettingsControlsPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    RefreshDevices();
    SetLiveTestEnabled(true);
}

void SettingsControlsPage::hideEvent(QHideEvent* event) {
    SetLiveTestEnabled(false);
    QWidget::hideEvent(event);
}

void SettingsControlsPage::RefreshDevices() {
    devices_->clear();
    const auto devices = InputCommon::Karvex::ListDevices();
    if (devices.empty()) {
        devices_->addItem(QStringLiteral("Ningún mando detectado. Teclado y ratón siguen activos."));
        return;
    }
    for (const auto& device : devices) {
        devices_->addItem(QStringLiteral("%1  ·  %2  ·  %3  ·  %4%5%6")
                              .arg(QString::fromStdString(device.name),
                                   QString::fromStdString(device.connection),
                                   QString::fromStdString(device.backend), LayoutName(device.layout),
                                   device.has_rumble ? QStringLiteral("  ·  vibración") : QString(),
                                   device.has_motion ? QStringLiteral("  ·  movimiento") : QString()));
    }
}

void SettingsControlsPage::PollButtons() {
    if (!live_enabled_ || !isVisible()) {
        poll_timer_->stop();
        return;
    }
    auto* controller = system_.HIDCore().GetEmulatedController(Core::HID::NpadIdType::Player1);
    if (controller == nullptr) {
        live_->setText(QStringLiteral("Sin controlador emulado."));
        return;
    }
    const auto buttons = controller->GetButtonsValues();
    QString pressed;
    const std::pair<int, const char*> names[] = {
        {Settings::NativeButton::A, "A"}, {Settings::NativeButton::B, "B"},
        {Settings::NativeButton::X, "X"}, {Settings::NativeButton::Y, "Y"},
        {Settings::NativeButton::L, "L"}, {Settings::NativeButton::R, "R"},
    };
    for (const auto& item : names) {
        if (buttons[static_cast<std::size_t>(item.first)].value) {
            if (!pressed.isEmpty()) {
                pressed += QStringLiteral(" ");
            }
            pressed += QLatin1String(item.second);
        }
    }
    live_->setText(pressed.isEmpty() ? QStringLiteral("Ningún botón pulsado")
                                     : QStringLiteral("Pulsado: %1").arg(pressed));
}

void SettingsControlsPage::RestoreDefaults() {
    deadzone_l_->setValue(15);
    deadzone_r_->setValue(15);
    curve_->setCurrentIndex(0);
    vibration_->setChecked(true);
    vibration_strength_->setValue(100);
    Save();
}

} // namespace Karvex
