// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/settings_more.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDirIterator>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "qt_common/config/uisettings.h"
#include "yuzu/karvex/logo.h"

import common.settings;

namespace Karvex {
namespace {

QCheckBox* AddFlag(QVBoxLayout* layout, QWidget* parent, const QString& title, const QString& help) {
    auto* box = new QCheckBox(title, parent);
    auto* note = new QLabel(help, parent);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("KarvexMuted"));
    layout->addWidget(box);
    layout->addWidget(note);
    return box;
}

} // namespace

SettingsExperimentalPage::SettingsExperimentalPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    auto* intro = new QLabel(
        QStringLiteral("Estas opciones no cambian la velocidad del juego. El modo de referencia "
                       "apaga todas las mejoras KARVEX y deja el comportamiento original de Eden."),
        this);
    intro->setWordWrap(true);
    root->addWidget(intro);

    reference_ = AddFlag(root, this, QStringLiteral("Modo de referencia"),
                         QStringLiteral("Fuerza el camino original. Las demás opciones KARVEX no "
                                        "se aplican mientras esté activo."));
    safe_cache_ = AddFlag(root, this, QStringLiteral("Caché endurecida"),
                          QStringLiteral("Valida y regenera cachés dañadas. Activada por defecto."));
    memory_budget_ = AddFlag(root, this, QStringLiteral("Presupuesto de memoria de vídeo"),
                             QStringLiteral("Ajusta los límites de las cachés de GPU al presupuesto real de VRAM."));
    precise_readback_ = AddFlag(root, this, QStringLiteral("Lectura GPU a CPU más precisa"),
                                QStringLiteral("Lee solo texturas modificadas y agrupa la espera a la GPU."));
    cost_textures_ = AddFlag(root, this, QStringLiteral("Desalojo de texturas según coste"),
                             QStringLiteral("Prioriza texturas caras al liberar memoria."));
    safe_recompress_ = AddFlag(root, this, QStringLiteral("Recompresión segura"),
                               QStringLiteral("Con BC1 o BC3, deja sin pérdida las texturas ASTC pequeñas, 3D o lineales."));
    shader_cse_ = AddFlag(root, this, QStringLiteral("CSE extra de shaders"),
                          QStringLiteral("Elimina cálculos repetidos dentro de cada bloque del shader."));
    pipeline_warmup_ = AddFlag(root, this, QStringLiteral("Precalentado de pipelines"),
                               QStringLiteral("Reaprovecha la caché de shaders tras cambiar de driver y quita duplicados."));
    skip_state_ = AddFlag(root, this, QStringLiteral("Omitir estado Vulkan redundante"),
                          QStringLiteral("Evita comandos de estado repetidos."));
    macro_verify_ = AddFlag(root, this, QStringLiteral("Macros de GPU conservadoras"),
                            QStringLiteral("Usa el intérprete en macros dudosas y compila el resto sin atajos."));
    io_readahead_ = AddFlag(root, this, QStringLiteral("Lectura anticipada de archivos"),
                            QStringLiteral("Lee por adelantado con búfer acotado."));
    cpu_tuning_ = AddFlag(root, this, QStringLiteral("Ajuste seguro de CPU"),
                          QStringLiteral("Conserva la página de código en caché cuando no se invalida."));
    short_presses_ = AddFlag(root, this, QStringLiteral("Conservar pulsaciones cortas"),
                             QStringLiteral("Conserva toques que ocurren entre dos lecturas del juego."));

    auto* form = new QFormLayout();
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    lod_bias_ = new QSpinBox(this);
    lod_bias_->setRange(-100, 100);
    pipeline_workers_ = new QSpinBox(this);
    pipeline_workers_->setRange(0, 16);
    frames_in_flight_ = new QSpinBox(this);
    frames_in_flight_->setRange(0, 3);
    form->addRow(QStringLiteral("Sesgo LOD extra (centésimas)"), lod_bias_);
    form->addRow(QStringLiteral("Hilos de pipelines (0 = original)"), pipeline_workers_);
    form->addRow(QStringLiteral("Fotogramas en vuelo (0 = original)"), frames_in_flight_);
    root->addLayout(form);
    root->addStretch();
    Load();
}

void SettingsExperimentalPage::Load() {
    reference_->setChecked(Settings::values.karvex_reference_mode.GetValue());
    safe_cache_->setChecked(Settings::values.karvex_safe_cache.GetValue());
    memory_budget_->setChecked(Settings::values.karvex_memory_budget.GetValue());
    precise_readback_->setChecked(Settings::values.karvex_precise_readback.GetValue());
    cost_textures_->setChecked(Settings::values.karvex_cost_aware_textures.GetValue());
    safe_recompress_->setChecked(Settings::values.karvex_safe_recompression.GetValue());
    lod_bias_->setValue(Settings::values.karvex_lod_bias.GetValue());
    shader_cse_->setChecked(Settings::values.karvex_shader_cse.GetValue());
    pipeline_warmup_->setChecked(Settings::values.karvex_pipeline_warmup.GetValue());
    pipeline_workers_->setValue(Settings::values.karvex_pipeline_workers.GetValue());
    skip_state_->setChecked(Settings::values.karvex_skip_redundant_state.GetValue());
    macro_verify_->setChecked(Settings::values.karvex_macro_verify.GetValue());
    io_readahead_->setChecked(Settings::values.karvex_io_readahead.GetValue());
    cpu_tuning_->setChecked(Settings::values.karvex_cpu_tuning.GetValue());
    short_presses_->setChecked(Settings::values.karvex_keep_short_presses.GetValue());
    frames_in_flight_->setValue(Settings::values.karvex_frames_in_flight.GetValue());
}

void SettingsExperimentalPage::Save() {
    Settings::values.karvex_reference_mode.SetValue(reference_->isChecked());
    Settings::values.karvex_safe_cache.SetValue(safe_cache_->isChecked());
    Settings::values.karvex_memory_budget.SetValue(memory_budget_->isChecked());
    Settings::values.karvex_precise_readback.SetValue(precise_readback_->isChecked());
    Settings::values.karvex_cost_aware_textures.SetValue(cost_textures_->isChecked());
    Settings::values.karvex_safe_recompression.SetValue(safe_recompress_->isChecked());
    Settings::values.karvex_lod_bias.SetValue(lod_bias_->value());
    Settings::values.karvex_shader_cse.SetValue(shader_cse_->isChecked());
    Settings::values.karvex_pipeline_warmup.SetValue(pipeline_warmup_->isChecked());
    Settings::values.karvex_pipeline_workers.SetValue(pipeline_workers_->value());
    Settings::values.karvex_skip_redundant_state.SetValue(skip_state_->isChecked());
    Settings::values.karvex_macro_verify.SetValue(macro_verify_->isChecked());
    Settings::values.karvex_io_readahead.SetValue(io_readahead_->isChecked());
    Settings::values.karvex_cpu_tuning.SetValue(cpu_tuning_->isChecked());
    Settings::values.karvex_keep_short_presses.SetValue(short_presses_->isChecked());
    Settings::values.karvex_frames_in_flight.SetValue(frames_in_flight_->value());
    emit SettingsChanged();
}

SettingsGeneralPage::SettingsGeneralPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    language_ = new QComboBox(this);
    language_->addItem(QStringLiteral("Sistema"), QString{});
    language_->addItem(QStringLiteral("English"), QStringLiteral("en"));
    QDirIterator it(QStringLiteral(":/languages"), QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        QString locale = it.next();
        locale.truncate(locale.lastIndexOf(QLatin1Char('.')));
        locale.remove(0, locale.lastIndexOf(QLatin1Char('/')) + 1);
        const QString lang = QLocale::languageToString(QLocale(locale).language());
        language_->addItem(lang, locale);
    }
    theme_ = new QComboBox(this);
    for (const auto& theme : UISettings::themes) {
        theme_->addItem(QString::fromUtf8(theme.first), QString::fromUtf8(theme.second));
    }
    folders_ = new QListWidget(this);
    auto* add_folder = new QPushButton(QStringLiteral("Añadir carpeta"), this);
    auto* classic = new QPushButton(QStringLiteral("Usar vista clásica"), this);
    auto* full = new QPushButton(QStringLiteral("Abrir ajustes completos de Eden"), this);
    auto* about = new QPushButton(QStringLiteral("Acerca de"), this);

    auto* about_row = new QHBoxLayout();
    auto* logo = new QLabel(this);
    logo->setPixmap(LogoPixmap(48));
    about_row->addWidget(logo);
    about_row->addWidget(new QLabel(QStringLiteral("KARVEX, basado en Eden"), this));
    about_row->addStretch();

    root->addWidget(new QLabel(QStringLiteral("Idioma"), this));
    root->addWidget(language_);
    root->addWidget(new QLabel(QStringLiteral("Tema"), this));
    root->addWidget(theme_);
    root->addWidget(new QLabel(QStringLiteral("Carpetas de juegos"), this));
    root->addWidget(folders_);
    root->addWidget(add_folder);
    root->addWidget(classic);
    root->addWidget(full);
    root->addLayout(about_row);
    root->addWidget(about);
    root->addStretch();

    connect(add_folder, &QPushButton::clicked, this, &SettingsGeneralPage::AddFolderRequested);
    connect(classic, &QPushButton::clicked, this, &SettingsGeneralPage::ClassicViewRequested);
    connect(full, &QPushButton::clicked, this, &SettingsGeneralPage::OpenFullSettingsRequested);
    connect(about, &QPushButton::clicked, this, &SettingsGeneralPage::AboutRequested);
    connect(language_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        emit LanguageChanged(language_->currentData().toString());
        emit SettingsChanged();
    });
    connect(theme_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        UISettings::values.theme = theme_->currentData().toString().toStdString();
        emit ThemeChanged();
        emit SettingsChanged();
    });
    Load();
}

void SettingsGeneralPage::Load() {
    language_->setCurrentIndex(
        language_->findData(QString::fromStdString(UISettings::values.language.GetValue())));
    theme_->setCurrentIndex(theme_->findData(QString::fromStdString(UISettings::values.theme)));
    RefreshFolders();
}

void SettingsGeneralPage::Save() {
    // Language and theme apply as soon as they are picked.
    emit SettingsChanged();
}

void SettingsGeneralPage::RefreshFolders() {
    folders_->clear();
    for (const auto& dir : UISettings::values.game_dirs) {
        folders_->addItem(QString::fromStdString(dir.path));
    }
    if (folders_->count() == 0) {
        folders_->addItem(QStringLiteral("No hay carpetas autorizadas."));
    }
}

} // namespace Karvex
