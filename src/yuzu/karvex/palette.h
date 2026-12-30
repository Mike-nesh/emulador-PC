// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QString>

namespace Karvex {

inline constexpr const char* kGraphite = "#171A1E";
inline constexpr const char* kSurface = "#21252A";
inline constexpr const char* kIvory = "#F3E7D1";
inline constexpr const char* kSecondary = "#B9B2A6";
inline constexpr const char* kAmber = "#FFB454";
inline constexpr const char* kBorder = "#343A42";
inline constexpr const char* kPositive = "#6F9E78";
inline constexpr const char* kError = "#C45C4A";

inline QColor Graphite() {
    return QColor(QLatin1String(kGraphite));
}
inline QColor Surface() {
    return QColor(QLatin1String(kSurface));
}
inline QColor Ivory() {
    return QColor(QLatin1String(kIvory));
}
inline QColor Secondary() {
    return QColor(QLatin1String(kSecondary));
}
inline QColor Amber() {
    return QColor(QLatin1String(kAmber));
}
inline QColor Border() {
    return QColor(QLatin1String(kBorder));
}
inline QColor Positive() {
    return QColor(QLatin1String(kPositive));
}
inline QColor Error() {
    return QColor(QLatin1String(kError));
}

QString LibraryStyleSheet();

} // namespace Karvex
