// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

#include "qt_common/qt_common.h"
#include "qt_common/util/game.h"
#include "yuzu/game/game_list.h"
#include "yuzu/karvex/library_menu.h"
#include "yuzu/karvex/library_repository.h"
#include "yuzu/karvex/library_state.h"
#include "yuzu/karvex/thumbnail_cache.h"

class GameList;
class GameListModel;
class ControllerNavigation;
class QHideEvent;
class QKeyEvent;
class QListView;
class QResizeEvent;
class QShowEvent;
class QStackedWidget;
class QTimer;

namespace Core {
class System;
}
namespace PlayTime {
class PlayTimeManager;
}

namespace Karvex {

class LibraryTopBar;
class LibraryHero;
class LibraryFooter;
class LibraryEmpty;
class LibraryTools;
class LibraryDetails;
class SettingsHub;
class LibraryListModel;
class LibraryDelegate;

class KarvexLibrary : public QWidget {
    Q_OBJECT

public:
    KarvexLibrary(GameListModel* model, PlayTime::PlayTimeManager& play_time, Core::System& system,
                  QWidget* parent = nullptr);
    ~KarvexLibrary() override;

    void Reload();
    void ReloadSettings();
    void PauseForGame();
    void ResumeAfterGame();
    void FocusSearch();
    void GoBack();
    void UnloadController();

signals:
    void BootGame(const QString& game_path, StartGameType type);
    void GameChosen(const QString& game_path, const u64 title_id = 0);
    void OpenFolderRequested(u64 program_id, GameListOpenTarget target, const std::string& game_path);
    void OpenTransferableShaderCacheRequested(u64 program_id);
    void RemoveInstalledEntryRequested(u64 program_id, QtCommon::Game::InstalledEntryType type);
    void RemoveFileRequested(u64 program_id, QtCommon::Game::GameListRemoveTarget target,
                             const std::string& game_path);
    void RemovePlayTimeRequested(u64 program_id);
    void SetPlayTimeRequested(u64 program_id);
    void DumpRomFSRequested(u64 program_id, const std::string& game_path, DumpRomFSTarget target);
    void VerifyIntegrityRequested(const std::string& game_path);
    void CopyTIDRequested(u64 program_id);
    void CreateShortcut(u64 program_id, const std::string& game_path,
                        QtCommon::Game::ShortcutTarget target);
    void OpenPerGameGeneralRequested(const std::string& file);
    void LinkToRyujinxRequested(const u64& program_id);
    void AddDirectory();
    void SaveConfig();
    void OpenFullSettings();
    void OpenAbout();
    void OpenVibration();
    void LanguageChanged(const QString& locale);
    void ThemeChanged();
    void ClassicViewRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void BuildUi();
    void ConnectUi();
    void RefreshFromModel();
    void ApplyState();
    void UpdateHero();
    void UpdateCardMetrics();
    void UpdateControllerChrome();
    void ShowLibraryPage();
    void ShowDetails();
    void ShowSettings();
    void PlaySelected(StartGameType type);
    void ToggleFavorite();
    void OpenContextMenu();
    void HandleMenu(GameMenuAction action);
    void HandleControllerKey(Qt::Key key);
    void PollFaceButtons();
    const LibraryGame* CurrentGame() const;

    LibraryRepository repository_;
    LibraryState* state_ = nullptr;
    ThumbnailCache cache_;
    LibraryListModel* list_model_ = nullptr;
    LibraryDelegate* delegate_ = nullptr;
    Core::System& system_;

    QStackedWidget* stack_ = nullptr;
    QWidget* library_page_ = nullptr;
    LibraryTopBar* top_bar_ = nullptr;
    LibraryHero* hero_ = nullptr;
    LibraryTools* tools_ = nullptr;
    QListView* grid_ = nullptr;
    LibraryEmpty* empty_ = nullptr;
    LibraryFooter* footer_ = nullptr;
    LibraryDetails* details_ = nullptr;
    SettingsHub* settings_ = nullptr;
    ControllerNavigation* navigation_ = nullptr;
    QTimer* device_timer_ = nullptr;
    QTimer* face_timer_ = nullptr;
    bool paused_ = false;
    bool face_x_held_ = false;
    bool face_y_held_ = false;
};

} // namespace Karvex
