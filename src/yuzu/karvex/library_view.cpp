// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/library_view.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFrame>
#include <QHideEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QListView>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShowEvent>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "core/core.h"
#include "hid_core/frontend/emulated_controller.h"
#include "hid_core/hid_core.h"
#include "input_common/karvex/device_info.h"
#include "qt_common/game_list/model.h"
#include "yuzu/karvex/library_chrome.h"
#include "yuzu/karvex/library_details.h"
#include "yuzu/karvex/library_model.h"
#include "yuzu/karvex/palette.h"
#include "yuzu/karvex/settings_hub.h"
#include "yuzu/util/controller_navigation.h"

import common.settings;

namespace Karvex {
namespace {

void LegendsFor(InputCommon::Karvex::FaceLayout layout, QString& confirm, QString& back,
                QString& search, QString& favorite) {
    switch (layout) {
    case InputCommon::Karvex::FaceLayout::PlayStation:
        confirm = QStringLiteral("Cruz");
        back = QStringLiteral("Círculo");
        search = QStringLiteral("Cuadrado");
        favorite = QStringLiteral("Triángulo");
        break;
    case InputCommon::Karvex::FaceLayout::Nintendo:
        confirm = QStringLiteral("A");
        back = QStringLiteral("B");
        search = QStringLiteral("X");
        favorite = QStringLiteral("Y");
        break;
    case InputCommon::Karvex::FaceLayout::Xbox:
        confirm = QStringLiteral("A");
        back = QStringLiteral("B");
        search = QStringLiteral("X");
        favorite = QStringLiteral("Y");
        break;
    case InputCommon::Karvex::FaceLayout::Unknown:
    default:
        confirm = QStringLiteral("Enter");
        back = QStringLiteral("Esc");
        search = QStringLiteral("Ctrl+F");
        favorite = QStringLiteral("F");
        break;
    }
}

} // namespace

KarvexLibrary::KarvexLibrary(GameListModel* model, PlayTime::PlayTimeManager& play_time,
                             Core::System& system, QWidget* parent)
    : QWidget(parent), repository_(model, play_time), system_(system) {
    setObjectName(QStringLiteral("KarvexLibrary"));
    setStyleSheet(LibraryStyleSheet());
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(480, 320);
    state_ = new LibraryState(this);
    list_model_ = new LibraryListModel(state_, &cache_, this);
    delegate_ = new LibraryDelegate(state_, this);
    navigation_ = new ControllerNavigation(system.HIDCore(), this);
    BuildUi();
    ConnectUi();
    connect(model, &GameListModel::PopulatingCompleted, this, &KarvexLibrary::RefreshFromModel);
    connect(model, &GameListModel::PopulatingStarted, this, [this] { empty_->hide(); });
    device_timer_ = new QTimer(this);
    device_timer_->setInterval(1000);
    connect(device_timer_, &QTimer::timeout, this, &KarvexLibrary::UpdateControllerChrome);
    face_timer_ = new QTimer(this);
    face_timer_->setInterval(40);
    connect(face_timer_, &QTimer::timeout, this, &KarvexLibrary::PollFaceButtons);
    RefreshFromModel();
}

KarvexLibrary::~KarvexLibrary() {
    UnloadController();
}

void KarvexLibrary::BuildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    stack_ = new QStackedWidget(this);
    auto* library_scroll = new QScrollArea(this);
    library_scroll->setWidgetResizable(true);
    library_scroll->setFrameShape(QFrame::NoFrame);
    library_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    library_scroll->setFocusPolicy(Qt::NoFocus);
    library_page_ = library_scroll;
    auto* content = new QWidget(library_scroll);
    auto* page = new QVBoxLayout(content);
    page->setContentsMargins(0, 0, 0, 0);
    top_bar_ = new LibraryTopBar(content);
    hero_ = new LibraryHero(content);
    tools_ = new LibraryTools(content);
    grid_ = new QListView(content);
    empty_ = new LibraryEmpty(content);
    footer_ = new LibraryFooter(content);
    details_ = new LibraryDetails(this);
    settings_ = new SettingsHub(system_, this);

    grid_->setModel(list_model_);
    grid_->setItemDelegate(delegate_);
    grid_->setViewMode(QListView::IconMode);
    grid_->setResizeMode(QListView::Adjust);
    grid_->setMovement(QListView::Static);
    grid_->setUniformItemSizes(true);
    grid_->setWrapping(true);
    grid_->setSelectionMode(QAbstractItemView::SingleSelection);
    grid_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    grid_->setContextMenuPolicy(Qt::CustomContextMenu);
    grid_->setSpacing(8);

    page->addWidget(top_bar_);
    page->addWidget(hero_);
    page->addWidget(tools_);
    page->addWidget(grid_, 1);
    page->addWidget(empty_, 1);
    page->addWidget(footer_);
    library_scroll->setWidget(content);
    stack_->addWidget(library_page_);
    stack_->addWidget(details_);
    stack_->addWidget(settings_);
    root->addWidget(stack_);
}

void KarvexLibrary::ConnectUi() {
    connect(state_, &LibraryState::Changed, this, &KarvexLibrary::ApplyState);
    connect(state_, &LibraryState::SelectionChanged, this, &KarvexLibrary::UpdateHero);
    connect(top_bar_, &LibraryTopBar::SectionChosen, this, [this](int section) {
        state_->SetSection(static_cast<LibrarySection>(section));
        top_bar_->SetSection(section);
        ShowLibraryPage();
    });
    connect(top_bar_, &LibraryTopBar::SettingsChosen, this, &KarvexLibrary::ShowSettings);
    connect(top_bar_, &LibraryTopBar::QueryChanged, this,
            [this](const QString& query) { state_->SetQuery(query); });
    connect(tools_, &LibraryTools::CompactToggled, this, [this](bool compact) {
        state_->SetCompact(compact);
        tools_->SetCompact(compact);
        UpdateCardMetrics();
    });
    connect(tools_, &LibraryTools::SortChanged, this,
            [this](int sort) { state_->SetSort(static_cast<LibrarySort>(sort)); });
    connect(hero_, &LibraryHero::PlayRequested, this,
            [this] { PlaySelected(StartGameType::Normal); });
    connect(hero_, &LibraryHero::OptionsRequested, this, &KarvexLibrary::ShowDetails);
    connect(empty_, &LibraryEmpty::AddFolderRequested, this, &KarvexLibrary::AddDirectory);
    connect(grid_, &QListView::clicked, this, [this](const QModelIndex& index) {
        state_->SelectPath(index.data(LibraryListModel::PathRole).toString());
    });
    connect(grid_, &QListView::activated, this, [this](const QModelIndex& index) {
        state_->SelectPath(index.data(LibraryListModel::PathRole).toString());
        PlaySelected(StartGameType::Normal);
    });
    connect(grid_, &QListView::customContextMenuRequested, this, [this](const QPoint&) {
        OpenContextMenu();
    });
    connect(details_, &LibraryDetails::BackRequested, this, &KarvexLibrary::ShowLibraryPage);
    connect(details_, &LibraryDetails::PlayRequested, this,
            [this] { PlaySelected(StartGameType::Normal); });
    connect(details_, &LibraryDetails::PlayGlobalRequested, this,
            [this] { PlaySelected(StartGameType::Global); });
    connect(details_, &LibraryDetails::ConfigureRequested, this, [this] {
        if (const LibraryGame* game = CurrentGame()) {
            emit OpenPerGameGeneralRequested(game->path.toStdString());
        }
    });
    connect(details_, &LibraryDetails::FavoriteRequested, this, &KarvexLibrary::ToggleFavorite);
    connect(details_, &LibraryDetails::OpenSaveRequested, this, [this] {
        if (const LibraryGame* game = CurrentGame()) {
            emit OpenFolderRequested(game->program_id, GameListOpenTarget::SaveData,
                                     game->path.toStdString());
        }
    });
    connect(details_, &LibraryDetails::OpenModRequested, this, [this] {
        if (const LibraryGame* game = CurrentGame()) {
            emit OpenFolderRequested(game->program_id, GameListOpenTarget::ModData,
                                     game->path.toStdString());
        }
    });
    connect(details_, &LibraryDetails::OpenCacheRequested, this, [this] {
        if (const LibraryGame* game = CurrentGame()) {
            emit OpenTransferableShaderCacheRequested(game->program_id);
        }
    });
    connect(details_, &LibraryDetails::ContextRequested, this, &KarvexLibrary::OpenContextMenu);
    connect(settings_, &SettingsHub::BackRequested, this, &KarvexLibrary::ShowLibraryPage);
    connect(settings_, &SettingsHub::SettingsChanged, this, &KarvexLibrary::SaveConfig);
    connect(settings_, &SettingsHub::LanguageChanged, this, &KarvexLibrary::LanguageChanged);
    connect(settings_, &SettingsHub::ThemeChanged, this, &KarvexLibrary::ThemeChanged);
    connect(settings_, &SettingsHub::ClassicViewRequested, this, [this] {
        ShowLibraryPage();
        emit ClassicViewRequested();
    });
    connect(settings_, &SettingsHub::OpenFullSettingsRequested, this, [this] {
        settings_->Save();
        emit OpenFullSettings();
    });
    connect(settings_, &SettingsHub::AboutRequested, this, &KarvexLibrary::OpenAbout);
    connect(settings_, &SettingsHub::AddFolderRequested, this, &KarvexLibrary::AddDirectory);
    connect(settings_, &SettingsHub::OpenVibrationRequested, this, [this] {
        settings_->Save();
        emit OpenVibration();
        settings_->Load();
    });
    connect(navigation_, &ControllerNavigation::TriggerKeyboardEvent, this,
            &KarvexLibrary::HandleControllerKey);
    connect(navigation_, &ControllerNavigation::TriggerContextMenu, this,
            &KarvexLibrary::OpenContextMenu);
}

void KarvexLibrary::Reload() {
    RefreshFromModel();
}

void KarvexLibrary::ReloadSettings() {
    settings_->Load();
}

void KarvexLibrary::PauseForGame() {
    paused_ = true;
    device_timer_->stop();
    face_timer_->stop();
    settings_->StopLiveTest();
    cache_.Clear();
    list_model_->Refresh();
}

void KarvexLibrary::ResumeAfterGame() {
    paused_ = false;
    RefreshFromModel();
    if (isVisible()) {
        device_timer_->start();
        face_timer_->start();
    }
    const int row = state_->SelectedVisibleIndex();
    if (row >= 0) {
        grid_->setCurrentIndex(list_model_->index(row));
        grid_->scrollTo(list_model_->index(row));
    }
    grid_->setFocus();
}

void KarvexLibrary::FocusSearch() {
    ShowLibraryPage();
    top_bar_->FocusSearch();
}

void KarvexLibrary::GoBack() {
    if (stack_->currentWidget() != library_page_) {
        ShowLibraryPage();
    }
}

void KarvexLibrary::UnloadController() {
    if (navigation_ != nullptr) {
        navigation_->UnloadController();
    }
}

void KarvexLibrary::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    UpdateCardMetrics();
}

void KarvexLibrary::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!paused_) {
        device_timer_->start();
        face_timer_->start();
        UpdateControllerChrome();
    }
}

void KarvexLibrary::hideEvent(QHideEvent* event) {
    device_timer_->stop();
    face_timer_->stop();
    settings_->StopLiveTest();
    QWidget::hideEvent(event);
}

void KarvexLibrary::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        if (stack_->currentWidget() != library_page_) {
            ShowLibraryPage();
            return;
        }
    }
    if (event->matches(QKeySequence::Find) ||
        (event->key() == Qt::Key_F && event->modifiers() == Qt::ControlModifier)) {
        FocusSearch();
        return;
    }
    if (event->key() == Qt::Key_F) {
        ToggleFavorite();
        return;
    }
    QWidget::keyPressEvent(event);
}

void KarvexLibrary::RefreshFromModel() {
    const QString keep = state_->SelectedPath();
    state_->SetGames(repository_.LoadGames());
    if (!keep.isEmpty()) {
        state_->SelectPath(keep);
    }
    settings_->RefreshFolders();
    ApplyState();
}

void KarvexLibrary::ApplyState() {
    list_model_->Refresh();
    const bool empty = state_->Visible().empty();
    if (state_->Games().empty()) {
        empty_->SetCopy(QStringLiteral("No hay juegos en la biblioteca"),
                        QStringLiteral("Añade una carpeta con tus copias locales. KARVEX no "
                                       "descarga carátulas."));
    } else if (!state_->Query().isEmpty()) {
        empty_->SetCopy(QStringLiteral("Ningún juego coincide con la búsqueda"),
                        QStringLiteral("Prueba otro título o ruta. La búsqueda solo usa datos "
                                       "locales."));
    } else if (state_->Section() == LibrarySection::Favorites) {
        empty_->SetCopy(QStringLiteral("No hay favoritos"),
                        QStringLiteral("Marca un juego con Favorito o pulsa Y / F."));
    } else if (state_->Section() == LibrarySection::Recents) {
        empty_->SetCopy(QStringLiteral("No hay juegos recientes"),
                        QStringLiteral("Aquí aparecen los juegos con tiempo de juego registrado."));
    }
    empty_->setVisible(empty);
    grid_->setVisible(!empty);
    const int row = state_->SelectedVisibleIndex();
    if (row >= 0) {
        grid_->setCurrentIndex(list_model_->index(row));
    }
    UpdateHero();
    UpdateCardMetrics();
}

void KarvexLibrary::UpdateHero() {
    const LibraryGame* game = CurrentGame();
    hero_->SetGame(game);
    details_->SetGame(game);
}

void KarvexLibrary::UpdateCardMetrics() {
    const int width = grid_->viewport()->width();
    if (state_->Compact()) {
        grid_->setViewMode(QListView::ListMode);
        grid_->setWrapping(false);
        const QSize size(width > 80 ? width - 16 : 320, 56);
        grid_->setGridSize(size);
        list_model_->SetCardSize(QSize(40, 40));
    } else {
        grid_->setViewMode(QListView::IconMode);
        grid_->setWrapping(true);
        int card_w = 168;
        if (width >= 1600) {
            card_w = 200;
        } else if (width < 900) {
            card_w = 140;
        }
        const int card_h = card_w * 14 / 10;
        grid_->setGridSize(QSize(card_w + 12, card_h + 12));
        list_model_->SetCardSize(QSize(card_w - 20, card_h - 48));
    }
    grid_->doItemsLayout();
}

void KarvexLibrary::UpdateControllerChrome() {
    const auto devices = InputCommon::Karvex::ListDevices();
    if (devices.empty()) {
        top_bar_->SetControllerText(QStringLiteral("Sin mando"));
        QString confirm, back, search, favorite;
        LegendsFor(InputCommon::Karvex::FaceLayout::Unknown, confirm, back, search, favorite);
        footer_->SetLegends(confirm, back, search, favorite);
        return;
    }
    top_bar_->SetControllerText(QString::fromStdString(devices.front().name));
    QString confirm, back, search, favorite;
    LegendsFor(devices.front().layout, confirm, back, search, favorite);
    footer_->SetLegends(confirm, back, search, favorite);
}

void KarvexLibrary::ShowLibraryPage() {
    settings_->StopLiveTest();
    stack_->setCurrentWidget(library_page_);
    grid_->setFocus();
}

void KarvexLibrary::ShowDetails() {
    if (CurrentGame() == nullptr) {
        return;
    }
    details_->SetGame(CurrentGame());
    stack_->setCurrentWidget(details_);
    details_->setFocus();
}

void KarvexLibrary::ShowSettings() {
    settings_->Load();
    stack_->setCurrentWidget(settings_);
    settings_->setFocus();
}

void KarvexLibrary::PlaySelected(StartGameType type) {
    const LibraryGame* game = CurrentGame();
    if (game == nullptr || game->path.isEmpty()) {
        return;
    }
    if (type == StartGameType::Global) {
        emit BootGame(game->path, type);
        return;
    }
    emit GameChosen(game->path, game->program_id);
}

void KarvexLibrary::ToggleFavorite() {
    const LibraryGame* game = CurrentGame();
    if (game == nullptr || game->program_id == 0) {
        return;
    }
    repository_.ToggleFavorite(game->program_id);
    emit SaveConfig();
    RefreshFromModel();
}

void KarvexLibrary::OpenContextMenu() {
    const LibraryGame* game = CurrentGame();
    if (game == nullptr) {
        return;
    }
    HandleMenu(ShowGameMenu(this, *game));
}

void KarvexLibrary::HandleMenu(GameMenuAction action) {
    const LibraryGame* game = CurrentGame();
    if (game == nullptr) {
        return;
    }
    const std::string path = game->path.toStdString();
    switch (action) {
    case GameMenuAction::Play:
        PlaySelected(StartGameType::Normal);
        break;
    case GameMenuAction::PlayGlobal:
        PlaySelected(StartGameType::Global);
        break;
    case GameMenuAction::Favorite:
        ToggleFavorite();
        break;
    case GameMenuAction::Configure:
        emit OpenPerGameGeneralRequested(path);
        break;
    case GameMenuAction::OpenSave:
        emit OpenFolderRequested(game->program_id, GameListOpenTarget::SaveData, path);
        break;
    case GameMenuAction::OpenMod:
        emit OpenFolderRequested(game->program_id, GameListOpenTarget::ModData, path);
        break;
    case GameMenuAction::OpenCache:
        emit OpenTransferableShaderCacheRequested(game->program_id);
        break;
    case GameMenuAction::RemoveUpdate:
        emit RemoveInstalledEntryRequested(game->program_id,
                                           QtCommon::Game::InstalledEntryType::Update);
        break;
    case GameMenuAction::RemoveDlc:
        emit RemoveInstalledEntryRequested(game->program_id,
                                           QtCommon::Game::InstalledEntryType::AddOnContent);
        break;
    case GameMenuAction::RemoveConfig:
        emit RemoveFileRequested(game->program_id,
                                 QtCommon::Game::GameListRemoveTarget::CustomConfiguration, path);
        break;
    case GameMenuAction::RemoveCacheStorage:
        emit RemoveFileRequested(game->program_id, QtCommon::Game::GameListRemoveTarget::CacheStorage,
                                 path);
        break;
    case GameMenuAction::RemoveGlCache:
        emit RemoveFileRequested(game->program_id, QtCommon::Game::GameListRemoveTarget::GlShaderCache,
                                 path);
        break;
    case GameMenuAction::RemoveVkCache:
        emit RemoveFileRequested(game->program_id, QtCommon::Game::GameListRemoveTarget::VkShaderCache,
                                 path);
        break;
    case GameMenuAction::RemoveAllCaches:
        emit RemoveFileRequested(game->program_id,
                                 QtCommon::Game::GameListRemoveTarget::AllShaderCache, path);
        break;
    case GameMenuAction::RemoveAllContent:
        emit RemoveInstalledEntryRequested(game->program_id, QtCommon::Game::InstalledEntryType::Game);
        break;
    case GameMenuAction::EditPlayTime:
        emit SetPlayTimeRequested(game->program_id);
        break;
    case GameMenuAction::RemovePlayTime:
        emit RemovePlayTimeRequested(game->program_id);
        break;
    case GameMenuAction::DumpRomfs:
        emit DumpRomFSRequested(game->program_id, path, DumpRomFSTarget::Normal);
        break;
    case GameMenuAction::DumpRomfsSdmc:
        emit DumpRomFSRequested(game->program_id, path, DumpRomFSTarget::SDMC);
        break;
    case GameMenuAction::Verify:
        emit VerifyIntegrityRequested(path);
        break;
    case GameMenuAction::CopyTid:
        emit CopyTIDRequested(game->program_id);
        break;
    case GameMenuAction::ShortcutDesktop:
        emit CreateShortcut(game->program_id, path, QtCommon::Game::ShortcutTarget::Desktop);
        break;
    case GameMenuAction::ShortcutMenu:
        emit CreateShortcut(game->program_id, path, QtCommon::Game::ShortcutTarget::Applications);
        break;
    case GameMenuAction::LinkRyujinx:
        emit LinkToRyujinxRequested(game->program_id);
        break;
    case GameMenuAction::None:
    default:
        break;
    }
}

void KarvexLibrary::HandleControllerKey(Qt::Key key) {
    if (paused_ || system_.IsPoweredOn() || !isVisible()) {
        return;
    }
    if (QApplication::activePopupWidget() || QApplication::activeModalWidget()) {
        return;
    }
    if (key == Qt::Key_Escape && stack_->currentWidget() != library_page_) {
        ShowLibraryPage();
        return;
    }
    QWidget* target = stack_->currentWidget() == library_page_ ? static_cast<QWidget*>(grid_)
                                                               : stack_->currentWidget();
    QCoreApplication::postEvent(target, new QKeyEvent(QEvent::KeyPress, key, Qt::NoModifier));
    QCoreApplication::postEvent(target, new QKeyEvent(QEvent::KeyRelease, key, Qt::NoModifier));
}

void KarvexLibrary::PollFaceButtons() {
    if (paused_ || !isVisible() || system_.IsPoweredOn()) {
        return;
    }
    auto* controller = system_.HIDCore().GetEmulatedController(Core::HID::NpadIdType::Player1);
    if (controller == nullptr) {
        return;
    }
    const auto buttons = controller->GetButtonsValues();
    const bool x = buttons[Settings::NativeButton::X].value;
    const bool y = buttons[Settings::NativeButton::Y].value;
    if (x && !face_x_held_) {
        FocusSearch();
    }
    if (y && !face_y_held_) {
        ToggleFavorite();
    }
    face_x_held_ = x;
    face_y_held_ = y;
}

const LibraryGame* KarvexLibrary::CurrentGame() const {
    return state_->Selected();
}

} // namespace Karvex
