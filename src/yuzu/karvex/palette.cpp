// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/palette.h"

namespace Karvex {

QString LibraryStyleSheet() {
    return QStringLiteral(
               "QWidget#KarvexLibrary { background-color: %1; color: %3; }"
               "QWidget#KarvexTopBar, QWidget#KarvexFooter, QWidget#KarvexHero,"
               "QWidget#KarvexDetails, QWidget#KarvexSettings { background-color: %2; }"
               "QLabel { color: %3; background: transparent; }"
               "QLabel#KarvexMuted { color: %4; }"
               "QPushButton { color: %3; background-color: %1; border: 1px solid %6;"
               " border-radius: 4px; padding: 6px 12px; min-width: 0px; }"
               "QPushButton:hover, QPushButton:focus { border: 1px solid %5; }"
               "QPushButton#KarvexPrimary { background-color: %5; color: %1; border: 1px solid %5; }"
               "QPushButton#KarvexNav { background: transparent; border: none; padding: 6px 10px; }"
               "QPushButton#KarvexNav:checked { color: %5; border-bottom: 2px solid %5; }"
               "QLineEdit { background-color: %1; color: %3; border: 1px solid %6;"
               " border-radius: 4px; padding: 4px 8px; }"
               "QComboBox, QSpinBox, QSlider { background-color: %1; color: %3; }"
               "QListView { background-color: %1; border: none; }"
               "QScrollArea { background: transparent; border: none; }")
        .arg(QLatin1String(kGraphite), QLatin1String(kSurface), QLatin1String(kIvory),
             QLatin1String(kSecondary), QLatin1String(kAmber), QLatin1String(kBorder));
}

} // namespace Karvex
