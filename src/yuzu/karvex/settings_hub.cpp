// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/settings_hub.h"

#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

#include "yuzu/karvex/settings_controls.h"
#include "yuzu/karvex/settings_graphics.h"
#include "yuzu/karvex/settings_more.h"

namespace Karvex {
namespace {

QScrollArea* Wrap(QWidget* page) {
    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(page);
    return scroll;
}

} // namespace

SettingsHub::SettingsHub(Core::System& system, QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("KarvexSettings"));
    auto* root = new QVBoxLayout(this);
    auto* back = new QPushButton(QStringLiteral("Volver a la biblioteca"), this);
    tabs_ = new QTabWidget(this);
    graphics_ = new SettingsGraphicsPage(this);
    controls_ = new SettingsControlsPage(system, this);
    experimental_ = new SettingsExperimentalPage(this);
    general_ = new SettingsGeneralPage(this);
    tabs_->addTab(Wrap(graphics_), QStringLiteral("Gráficos"));
    tabs_->addTab(Wrap(controls_), QStringLiteral("Controles"));
    tabs_->addTab(Wrap(experimental_), QStringLiteral("Experimental"));
    tabs_->addTab(Wrap(general_), QStringLiteral("General"));

    auto* save = new QPushButton(QStringLiteral("Guardar ajustes"), this);
    save->setObjectName(QStringLiteral("KarvexPrimary"));

    root->addWidget(back, 0, Qt::AlignLeft);
    root->addWidget(tabs_, 1);
    root->addWidget(save, 0, Qt::AlignRight);

    connect(back, &QPushButton::clicked, this, [this] {
        Save();
        emit BackRequested();
    });
    connect(save, &QPushButton::clicked, this, &SettingsHub::Save);
    connect(graphics_, &SettingsGraphicsPage::SettingsChanged, this, &SettingsHub::SettingsChanged);
    connect(controls_, &SettingsControlsPage::SettingsChanged, this, &SettingsHub::SettingsChanged);
    connect(controls_, &SettingsControlsPage::OpenRemapRequested, this,
            &SettingsHub::OpenFullSettingsRequested);
    connect(controls_, &SettingsControlsPage::OpenVibrationRequested, this,
            &SettingsHub::OpenVibrationRequested);
    connect(experimental_, &SettingsExperimentalPage::SettingsChanged, this,
            &SettingsHub::SettingsChanged);
    connect(general_, &SettingsGeneralPage::SettingsChanged, this, &SettingsHub::SettingsChanged);
    connect(general_, &SettingsGeneralPage::LanguageChanged, this, &SettingsHub::LanguageChanged);
    connect(general_, &SettingsGeneralPage::ThemeChanged, this, &SettingsHub::ThemeChanged);
    connect(general_, &SettingsGeneralPage::ClassicViewRequested, this,
            &SettingsHub::ClassicViewRequested);
    connect(general_, &SettingsGeneralPage::OpenFullSettingsRequested, this,
            &SettingsHub::OpenFullSettingsRequested);
    connect(general_, &SettingsGeneralPage::AboutRequested, this, &SettingsHub::AboutRequested);
    connect(general_, &SettingsGeneralPage::AddFolderRequested, this,
            &SettingsHub::AddFolderRequested);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
        controls_->SetLiveTestEnabled(index == 1 && isVisible());
    });
}

void SettingsHub::Load() {
    graphics_->Load();
    controls_->Load();
    experimental_->Load();
    general_->Load();
}

void SettingsHub::Save() {
    {
        const QSignalBlocker graphics_blocker(graphics_);
        const QSignalBlocker controls_blocker(controls_);
        const QSignalBlocker experimental_blocker(experimental_);
        const QSignalBlocker general_blocker(general_);
        graphics_->Save();
        controls_->Save();
        experimental_->Save();
        general_->Save();
    }
    emit SettingsChanged();
}

void SettingsHub::RefreshFolders() {
    general_->RefreshFolders();
}

void SettingsHub::StopLiveTest() {
    controls_->SetLiveTestEnabled(false);
}

} // namespace Karvex
