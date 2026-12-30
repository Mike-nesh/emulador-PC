// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_details.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/play_time_manager.h"
#include "qt_common/qt_common.h"
#include "yuzu/karvex/palette.h"

namespace Karvex {
namespace {

QPushButton* MakeButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

LibraryDetails::LibraryDetails(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("KarvexDetails"));
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* body = new QWidget(scroll);
    auto* root = new QVBoxLayout(body);
    root->setContentsMargins(24, 16, 24, 16);

    auto* back = MakeButton(QStringLiteral("Atrás"), body);
    root->addWidget(back, 0, Qt::AlignLeft);

    auto* header = new QHBoxLayout();
    art_ = new QLabel(body);
    art_->setFixedSize(180, 240);
    art_->setScaledContents(true);
    auto* text = new QVBoxLayout();
    title_ = new QLabel(body);
    QFont font = title_->font();
    font.setPixelSize(28);
    font.setBold(true);
    title_->setFont(font);
    meta_ = new QLabel(body);
    meta_->setObjectName(QStringLiteral("KarvexMuted"));
    meta_->setWordWrap(true);
    text->addWidget(title_);
    text->addWidget(meta_);
    text->addStretch();
    header->addWidget(art_);
    header->addLayout(text, 1);
    root->addLayout(header);

    auto* play = MakeButton(QStringLiteral("Jugar"), body);
    play->setObjectName(QStringLiteral("KarvexPrimary"));
    auto* play_global = MakeButton(QStringLiteral("Jugar sin configuración propia"), body);
    auto* configure = MakeButton(QStringLiteral("Configurar juego"), body);
    favorite_ = MakeButton(QStringLiteral("Favorito"), body);
    auto* save = MakeButton(QStringLiteral("Abrir carpeta de partidas"), body);
    auto* mods = MakeButton(QStringLiteral("Abrir carpeta de mods"), body);
    auto* cache = MakeButton(QStringLiteral("Abrir caché de pipelines"), body);
    auto* more = MakeButton(QStringLiteral("Más acciones"), body);

    root->addWidget(play);
    root->addWidget(play_global);
    root->addWidget(configure);
    root->addWidget(favorite_);
    root->addWidget(save);
    root->addWidget(mods);
    root->addWidget(cache);
    root->addWidget(more);
    root->addStretch();
    scroll->setWidget(body);
    outer->addWidget(scroll);

    connect(back, &QPushButton::clicked, this, &LibraryDetails::BackRequested);
    connect(play, &QPushButton::clicked, this, &LibraryDetails::PlayRequested);
    connect(play_global, &QPushButton::clicked, this, &LibraryDetails::PlayGlobalRequested);
    connect(configure, &QPushButton::clicked, this, &LibraryDetails::ConfigureRequested);
    connect(favorite_, &QPushButton::clicked, this, &LibraryDetails::FavoriteRequested);
    connect(save, &QPushButton::clicked, this, &LibraryDetails::OpenSaveRequested);
    connect(mods, &QPushButton::clicked, this, &LibraryDetails::OpenModRequested);
    connect(cache, &QPushButton::clicked, this, &LibraryDetails::OpenCacheRequested);
    connect(more, &QPushButton::clicked, this, &LibraryDetails::ContextRequested);
}

void LibraryDetails::SetGame(const LibraryGame* game) {
    if (game == nullptr) {
        title_->setText(QStringLiteral("Sin juego"));
        meta_->clear();
        art_->clear();
        return;
    }
    title_->setText(game->title);
    const QString play =
        game->play_time > 0
            ? QString::fromStdString(PlayTime::PlayTimeManager::GetReadablePlayTime(game->play_time))
            : QStringLiteral("Nunca jugado");
    meta_->setText(QStringLiteral("Tipo: %1\nTitle ID: %2\nVersión: %3\nTiempo: %4\nTamaño: %5\nRuta: %6")
                       .arg(game->file_type)
                       .arg(game->program_id, 16, 16, QLatin1Char('0'))
                       .arg(game->version, play,
                            game->size_bytes > 0 ? QtCommon::ReadableByteSize(game->size_bytes)
                                                 : QStringLiteral("—"),
                            game->path));
    art_->setPixmap(game->icon);
    favorite_->setText(game->favorite ? QStringLiteral("Quitar de favoritos")
                                      : QStringLiteral("Añadir a favoritos"));
}

} // namespace Karvex
