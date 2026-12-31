// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026, 2027 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
//
// This file is part of DOA Plugin for TeamSpeak 3.
//
// DOA Plugin for TeamSpeak 3 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3.
//
// DOA Plugin for TeamSpeak 3 is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with DOA Plugin for TeamSpeak 3.  If not, see <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "modules/settings/update_check.h"
#include "modules/settings/update_install.h"

#include <QDialog>

class QLabel;
class QPushButton;

namespace doa {

// "DOA Plugin … is available": what is new, and "Download and Install", "Later" and "Skip This Version" (objectName doa_update;
// buttons "install", "later", "skip"). Nothing is downloaded, installed or restarted without a click. A release whose package
// could not be checked, or that could not be installed, is left to the user: then "install" opens the download page.
class UpdateWindow : public QDialog {
  public:
    UpdateWindow(const NewestVersion& newest, const InstallTarget& target, QWidget* parent);

  private:
    enum class Step { Offered, Working, Failed, Installed };
    void setStep(Step step, const QString& text);
    void next();  // the main button

    NewestVersion newest_;
    UpdateInstaller* installer_;
    Step step_ = Step::Offered;
    QLabel* text_;
    QPushButton* skip_;
    QPushButton* later_;
    QPushButton* install_;
};

// One window at a time. Unasked it does not take the keyboard away.
void showUpdateWindow(const NewestVersion& newest, bool asked, const InstallTarget& target = installTarget());

}  // namespace doa
