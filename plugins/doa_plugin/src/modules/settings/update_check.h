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

#include "core/module.h"
#include "logic/new_version.h"

#include <QJsonValue>
#include <QTimer>
#include <functional>

namespace doa {

struct NewestVersion {
    QString version;  // empty: no answer
    QString page;     // where it is downloaded, opened by the user
    QString error;    // what went wrong
    QString notes;    // what is new (Markdown)
    ReleasePackage package;
};
// Asks which version of DOA Plugin is the newest, at the address findLink() gave for updatesLink(). Deleting `owner` cancels the
// question. Only the plugin's name and version are sent, and nothing but the answer is downloaded.
void askNewestVersion(QObject* owner, const QString& address, std::function<void(const NewestVersion& newest)> done);

// global.json, "updates": "lookedAt" = the last answer (seconds), "skipped" = the version the user does not want.
void rememberAboutUpdates(const QString& key, const QJsonValue& value);

// Looks for a new version once a day (General Options: on by default) and shows a window (ui/update_window.h) when there is one.
class UpdateCheckModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("update_check"); }
    void init() override;
    void shutdown() override { timer_.stop(); }

    void look();  // asks when it is switched on and the last answer is a day old

  private:
    QTimer timer_;
    bool looking_ = false;  // also while the user is asked about a new address
};

}  // namespace doa
