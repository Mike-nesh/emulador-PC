// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2018 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QIcon>
#include <format>

#include "ui_aboutdialog.h"
#include "yuzu/about_dialog.h"
#include "yuzu/karvex/logo.h"

import common.scm;

AboutDialog::AboutDialog(QWidget* parent)
    : QDialog(parent), ui{std::make_unique<Ui::AboutDialog>()} {
    static const std::string build_id = std::string{Common::g_build_id};
    static const std::string yuzu_build =
        std::format("{} | {} | {}", std::string{Common::g_build_name},
                    std::string{Common::g_build_version}, std::string{Common::g_compiler_id});

    const auto override_build = std::vformat(std::string_view(Common::g_title_bar_format_idle),
                                             std::make_format_args(build_id));
    const auto yuzu_build_version = override_build.empty() ? yuzu_build : override_build;

    ui->setupUi(this);
    ui->labelLogo->setPixmap(Karvex::LogoPixmap(200));
    ui->labelAbout->setText(
        QStringLiteral("<html><body><p>KARVEX, basado en Eden. Eden es un emulador experimental "
                       "de código abierto para Nintendo Switch, con licencia GPLv3 o posterior. "
                       "Eden se basa en el emulador yuzu, cuyo desarrollo terminó en marzo de "
                       "2024.<br/><br/>Este software no debe usarse para jugar títulos que no "
                       "hayas obtenido legalmente.</p></body></html>"));
    ui->labelBuildInfo->setText(
        ui->labelBuildInfo->text().arg(QString::fromStdString(yuzu_build_version),
                                       QString::fromUtf8(Common::g_build_date).left(10)));
}

AboutDialog::~AboutDialog() = default;
