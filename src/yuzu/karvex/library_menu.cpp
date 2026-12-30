// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_menu.h"

#include <QCursor>
#include <QMenu>

#include "yuzu/karvex/library_repository.h"

namespace Karvex {

GameMenuAction ShowGameMenu(QWidget* parent, const LibraryGame& game) {
    QMenu menu(parent);
    QAction* favorite = menu.addAction(game.favorite ? QStringLiteral("Quitar de favoritos")
                                                     : QStringLiteral("Añadir a favoritos"));
    menu.addSeparator();
    QAction* play = menu.addAction(QStringLiteral("Iniciar juego"));
    QAction* play_global = menu.addAction(QStringLiteral("Iniciar sin configuración propia"));
    menu.addSeparator();
    QAction* save = menu.addAction(QStringLiteral("Abrir carpeta de partidas"));
    QAction* mods = menu.addAction(QStringLiteral("Abrir carpeta de mods"));
    QAction* cache = menu.addAction(QStringLiteral("Abrir caché de pipelines transferible"));
    QAction* ryujinx = menu.addAction(QStringLiteral("Vincular con Ryujinx"));
    menu.addSeparator();
    QMenu* remove = menu.addMenu(QStringLiteral("Eliminar"));
    QAction* remove_update = remove->addAction(QStringLiteral("Eliminar actualización instalada"));
    QAction* remove_dlc = remove->addAction(QStringLiteral("Eliminar todos los DLC instalados"));
    QAction* remove_config = remove->addAction(QStringLiteral("Eliminar configuración propia"));
    QAction* remove_storage = remove->addAction(QStringLiteral("Eliminar almacenamiento de caché"));
    QAction* remove_gl = remove->addAction(QStringLiteral("Eliminar caché OpenGL"));
    QAction* remove_vk = remove->addAction(QStringLiteral("Eliminar caché Vulkan"));
    remove->addSeparator();
    QAction* remove_caches = remove->addAction(QStringLiteral("Eliminar todas las cachés"));
    QAction* remove_all = remove->addAction(QStringLiteral("Eliminar todo el contenido instalado"));
    QMenu* play_time = menu.addMenu(QStringLiteral("Tiempo de juego"));
    QAction* edit_time = play_time->addAction(QStringLiteral("Editar tiempo"));
    QAction* clear_time = play_time->addAction(QStringLiteral("Borrar tiempo"));
    QMenu* dump = menu.addMenu(QStringLiteral("Volcar RomFS"));
    QAction* dump_normal = dump->addAction(QStringLiteral("Volcar RomFS"));
    QAction* dump_sdmc = dump->addAction(QStringLiteral("Volcar RomFS a SDMC"));
    QAction* verify = menu.addAction(QStringLiteral("Verificar integridad"));
    QAction* copy_tid = menu.addAction(QStringLiteral("Copiar Title ID"));
#ifndef __APPLE__
    QMenu* shortcut = menu.addMenu(QStringLiteral("Crear acceso directo"));
    QAction* desktop = shortcut->addAction(QStringLiteral("Añadir al escritorio"));
    QAction* apps = shortcut->addAction(QStringLiteral("Añadir al menú de aplicaciones"));
#endif
    menu.addSeparator();
    QAction* configure = menu.addAction(QStringLiteral("Configurar juego"));

    const bool has_id = game.program_id != 0;
    favorite->setVisible(has_id);
    save->setVisible(has_id);
    mods->setVisible(has_id);
    cache->setVisible(has_id);
    remove_update->setVisible(has_id);
    remove_dlc->setVisible(has_id);
    remove_gl->setVisible(has_id);
    remove_vk->setVisible(has_id);
    remove_caches->setVisible(has_id);
    remove_all->setVisible(has_id);

    QAction* chosen = menu.exec(QCursor::pos());
    if (chosen == play) {
        return GameMenuAction::Play;
    }
    if (chosen == play_global) {
        return GameMenuAction::PlayGlobal;
    }
    if (chosen == favorite) {
        return GameMenuAction::Favorite;
    }
    if (chosen == configure) {
        return GameMenuAction::Configure;
    }
    if (chosen == save) {
        return GameMenuAction::OpenSave;
    }
    if (chosen == mods) {
        return GameMenuAction::OpenMod;
    }
    if (chosen == cache) {
        return GameMenuAction::OpenCache;
    }
    if (chosen == remove_update) {
        return GameMenuAction::RemoveUpdate;
    }
    if (chosen == remove_dlc) {
        return GameMenuAction::RemoveDlc;
    }
    if (chosen == remove_config) {
        return GameMenuAction::RemoveConfig;
    }
    if (chosen == remove_storage) {
        return GameMenuAction::RemoveCacheStorage;
    }
    if (chosen == remove_gl) {
        return GameMenuAction::RemoveGlCache;
    }
    if (chosen == remove_vk) {
        return GameMenuAction::RemoveVkCache;
    }
    if (chosen == remove_caches) {
        return GameMenuAction::RemoveAllCaches;
    }
    if (chosen == remove_all) {
        return GameMenuAction::RemoveAllContent;
    }
    if (chosen == edit_time) {
        return GameMenuAction::EditPlayTime;
    }
    if (chosen == clear_time) {
        return GameMenuAction::RemovePlayTime;
    }
    if (chosen == dump_normal) {
        return GameMenuAction::DumpRomfs;
    }
    if (chosen == dump_sdmc) {
        return GameMenuAction::DumpRomfsSdmc;
    }
    if (chosen == verify) {
        return GameMenuAction::Verify;
    }
    if (chosen == copy_tid) {
        return GameMenuAction::CopyTid;
    }
#ifndef __APPLE__
    if (chosen == desktop) {
        return GameMenuAction::ShortcutDesktop;
    }
    if (chosen == apps) {
        return GameMenuAction::ShortcutMenu;
    }
#endif
    if (chosen == ryujinx) {
        return GameMenuAction::LinkRyujinx;
    }
    return GameMenuAction::None;
}

} // namespace Karvex
