// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_chrome.h"

#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>

#include "core/play_time_manager.h"
#include "qt_common/qt_common.h"
#include "yuzu/karvex/logo.h"
#include "yuzu/karvex/palette.h"

namespace Karvex {

LibraryTopBar::LibraryTopBar(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("KarvexTopBar"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(8);
    auto* brand_row = new QHBoxLayout();
    brand_row->setContentsMargins(0, 0, 0, 0);
    auto* tab_row = new QHBoxLayout();
    tab_row->setContentsMargins(0, 0, 0, 0);

    auto* logo = new QLabel(this);
    logo->setPixmap(LogoPixmap(36));
    auto* brand = new QLabel(QStringLiteral("KARVEX"), this);
    QFont brand_font = brand->font();
    brand_font.setBold(true);
    brand_font.setPixelSize(20);
    brand->setFont(brand_font);
    brand->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(kAmber)));

    library_btn_ = new QPushButton(QStringLiteral("Biblioteca"), this);
    favorites_btn_ = new QPushButton(QStringLiteral("Favoritos"), this);
    recents_btn_ = new QPushButton(QStringLiteral("Recientes"), this);
    auto* settings_btn = new QPushButton(QStringLiteral("Ajustes"), this);
    for (QPushButton* button : {library_btn_, favorites_btn_, recents_btn_, settings_btn}) {
        button->setObjectName(QStringLiteral("KarvexNav"));
        button->setCheckable(button != settings_btn);
        button->setCursor(Qt::PointingHandCursor);
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        button->setMinimumWidth(button->sizeHint().width());
    }
    library_btn_->setChecked(true);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText(QStringLiteral("Buscar"));
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(120);
    search_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    controller_ = new QLabel(QStringLiteral("Sin mando"), this);
    controller_->setObjectName(QStringLiteral("KarvexMuted"));

    brand_row->addWidget(logo);
    brand_row->addWidget(brand);
    brand_row->addStretch();
    brand_row->addWidget(controller_);
    tab_row->addWidget(library_btn_);
    tab_row->addWidget(favorites_btn_);
    tab_row->addWidget(recents_btn_);
    tab_row->addWidget(settings_btn);
    tab_row->addStretch();
    layout->addLayout(brand_row);
    layout->addLayout(tab_row);
    layout->addWidget(search_);

    connect(library_btn_, &QPushButton::clicked, this, [this] { emit SectionChosen(0); });
    connect(favorites_btn_, &QPushButton::clicked, this, [this] { emit SectionChosen(1); });
    connect(recents_btn_, &QPushButton::clicked, this, [this] { emit SectionChosen(2); });
    connect(settings_btn, &QPushButton::clicked, this, &LibraryTopBar::SettingsChosen);
    connect(search_, &QLineEdit::textChanged, this, &LibraryTopBar::QueryChanged);
    connect(search_, &QLineEdit::returnPressed, this, &LibraryTopBar::SearchRequested);
}

void LibraryTopBar::SetSection(int section) {
    library_btn_->setChecked(section == 0);
    favorites_btn_->setChecked(section == 1);
    recents_btn_->setChecked(section == 2);
}

void LibraryTopBar::SetControllerText(const QString& text) {
    controller_->setText(text);
}

void LibraryTopBar::FocusSearch() {
    search_->setFocus(Qt::OtherFocusReason);
    search_->selectAll();
}

QString LibraryTopBar::Query() const {
    return search_->text();
}

LibraryHero::LibraryHero(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("KarvexHero"));
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(20, 12, 20, 12);

    art_ = new QLabel(this);
    art_->setFixedSize(92, 92);
    art_->setScaledContents(true);

    auto* text = new QVBoxLayout();
    title_ = new QLabel(QStringLiteral("Ningún juego seleccionado"), this);
    QFont title_font = title_->font();
    title_font.setPixelSize(26);
    title_font.setBold(true);
    title_->setFont(title_font);
    title_->setWordWrap(true);
    meta_ = new QLabel(this);
    meta_->setObjectName(QStringLiteral("KarvexMuted"));
    meta_->setWordWrap(true);
    text->addWidget(title_);
    text->addWidget(meta_);
    text->addStretch();

    auto* buttons = new QVBoxLayout();
    play_ = new QPushButton(QStringLiteral("Jugar"), this);
    play_->setObjectName(QStringLiteral("KarvexPrimary"));
    options_ = new QPushButton(QStringLiteral("Opciones del juego"), this);
    play_->setMinimumWidth(play_->sizeHint().width());
    options_->setMinimumWidth(options_->sizeHint().width());
    buttons->addWidget(play_);
    buttons->addWidget(options_);
    buttons->addStretch();

    layout->addWidget(art_);
    layout->addLayout(text, 1);
    layout->addLayout(buttons);

    connect(play_, &QPushButton::clicked, this, &LibraryHero::PlayRequested);
    connect(options_, &QPushButton::clicked, this, &LibraryHero::OptionsRequested);
}

void LibraryHero::SetGame(const LibraryGame* game) {
    const bool has_game = game != nullptr;
    play_->setEnabled(has_game);
    options_->setEnabled(has_game);
    if (!has_game) {
        title_->setText(QStringLiteral("Ningún juego seleccionado"));
        meta_->setText(QStringLiteral("Elige una carátula de la biblioteca local."));
        art_->clear();
        return;
    }
    title_->setText(game->title);
    const QString play =
        game->play_time > 0
            ? QString::fromStdString(PlayTime::PlayTimeManager::GetReadablePlayTime(game->play_time))
            : QStringLiteral("Nunca jugado");
    const QString size =
        game->size_bytes > 0 ? QtCommon::ReadableByteSize(game->size_bytes) : QStringLiteral("—");
    meta_->setText(QStringLiteral("%1  ·  %2  ·  Versión %3  ·  Tiempo %4  ·  %5")
                       .arg(game->file_type, QStringLiteral("%1").arg(game->program_id, 16, 16,
                                                                      QLatin1Char('0')),
                            game->version, play, size));
    art_->setPixmap(game->icon);
}

LibraryFooter::LibraryFooter(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("KarvexFooter"));
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 8, 16, 8);
    legend_ = new QLabel(this);
    legend_->setObjectName(QStringLiteral("KarvexMuted"));
    layout->addWidget(legend_);
}

void LibraryFooter::SetLegends(const QString& confirm, const QString& back, const QString& search,
                               const QString& favorite) {
    legend_->setText(QStringLiteral("%1 Jugar    %2 Atrás    %3 Buscar    %4 Favorito")
                         .arg(confirm, back, search, favorite));
}

LibraryEmpty::LibraryEmpty(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(180);
    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    title_ = new QLabel(QStringLiteral("No hay juegos en la biblioteca"), this);
    hint_ = new QLabel(
        QStringLiteral("Añade una carpeta con tus copias locales. KARVEX no descarga carátulas."),
        this);
    hint_->setObjectName(QStringLiteral("KarvexMuted"));
    hint_->setWordWrap(true);
    auto* button = new QPushButton(QStringLiteral("Añadir carpeta"), this);
    button->setObjectName(QStringLiteral("KarvexPrimary"));
    layout->addWidget(title_, 0, Qt::AlignCenter);
    layout->addWidget(hint_, 0, Qt::AlignCenter);
    layout->addWidget(button, 0, Qt::AlignCenter);
    connect(button, &QPushButton::clicked, this, &LibraryEmpty::AddFolderRequested);
}

void LibraryEmpty::SetCopy(const QString& title, const QString& hint) {
    title_->setText(title);
    hint_->setText(hint);
}

LibraryTools::LibraryTools(QWidget* parent) : QWidget(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 4, 16, 4);
    compact_btn_ = new QPushButton(QStringLiteral("Vista lista"), this);
    compact_btn_->setCheckable(true);
    sort_box_ = new QComboBox(this);
    sort_box_->addItem(QStringLiteral("Orden alfabético"), 0);
    sort_box_->addItem(QStringLiteral("Recientes"), 1);
    layout->addWidget(compact_btn_);
    layout->addWidget(sort_box_);
    layout->addStretch();
    connect(compact_btn_, &QPushButton::toggled, this, &LibraryTools::CompactToggled);
    connect(sort_box_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { emit SortChanged(sort_box_->currentData().toInt()); });
}

void LibraryTools::SetCompact(bool compact) {
    compact_btn_->setChecked(compact);
    compact_btn_->setText(compact ? QStringLiteral("Vista cuadrícula") : QStringLiteral("Vista lista"));
}

void LibraryTools::SetSort(int sort) {
    sort_box_->setCurrentIndex(sort_box_->findData(sort));
}

} // namespace Karvex
