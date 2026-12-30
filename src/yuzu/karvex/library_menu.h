// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QWidget;

namespace Karvex {

struct LibraryGame;

enum class GameMenuAction {
    None,
    Play,
    PlayGlobal,
    Favorite,
    Configure,
    OpenSave,
    OpenMod,
    OpenCache,
    RemoveUpdate,
    RemoveDlc,
    RemoveConfig,
    RemoveCacheStorage,
    RemoveGlCache,
    RemoveVkCache,
    RemoveAllCaches,
    RemoveAllContent,
    EditPlayTime,
    RemovePlayTime,
    DumpRomfs,
    DumpRomfsSdmc,
    Verify,
    CopyTid,
    ShortcutDesktop,
    ShortcutMenu,
    LinkRyujinx,
};

GameMenuAction ShowGameMenu(QWidget* parent, const LibraryGame& game);

} // namespace Karvex
