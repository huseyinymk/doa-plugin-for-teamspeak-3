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

#include "logic/new_version.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <functional>

class QNetworkReply;

namespace doa {

struct InstallTarget {
    QString installer;  // TeamSpeak's own package_inst.exe
    QString plugin;     // the DLL of DOA Plugin that TeamSpeak has loaded
    QString folder;     // the package is put here for as long as it is needed
};
InstallTarget installTarget();  // of the TeamSpeak that is running

// Downloads the package of a new version, compares its SHA-256 and has TeamSpeak's installer install it, while TeamSpeak runs.
// It is used after a restart. Deleting the object cancels the download; an installation that has begun is finished.
class UpdateInstaller : public QObject {
    Q_OBJECT
  public:
    UpdateInstaller(InstallTarget target, QObject* parent);
    ~UpdateInstaller() override;
    void start(const QString& version, const ReleasePackage& package, std::function<void(const QString& error)> done);  // "" = installed

  private:
    void install();
    void installerEnded(bool ok);
    void fail(const QString& english, const QString& file = {});  // logged in English, shown in the chosen language
    void finish(const QString& error);
    QString oldPlugin() const { return target_.plugin + QStringLiteral(".old"); }
    QString packageFile() const;

    InstallTarget target_;
    QString version_;
    std::function<void(const QString&)> done_;
    QNetworkAccessManager web_;
    QProcess installer_;
};

// The version that was installed since TeamSpeak was started, "" = none.
QString installedVersion();

// Removes the DLL an installation left behind because TeamSpeak had it loaded.
void removeOldPlugin(const InstallTarget& target);

// The options of TeamSpeak's command line that a restart passes on, quoted (no address: it would connect there again).
QString optionsForRestart(const QStringList& arguments);

// TeamSpeak quits as with its own Quit, and is started again when it is gone. false: nothing was done.
bool restartTeamSpeak();

}  // namespace doa
