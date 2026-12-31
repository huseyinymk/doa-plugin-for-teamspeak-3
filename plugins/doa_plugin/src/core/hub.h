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

#include <QObject>

namespace doa {

// Qt signal hub for UI objects (dialogs) that need TeamSpeak events; emitted on the GUI thread.
class Hub : public QObject {
    Q_OBJECT
  public:
    static Hub& instance()
    {
        static Hub h;
        return h;
    }
  signals:
    void clientMoved(const doa::ClientMoveEvent& ev);
    void clientUpdated(uint64 sch);  // a client there changed (nickname, …)
    void connectStatusChanged(uint64 sch, int status);
    void serverError(const doa::ServerErrorEvent& ev);
    void cancelRequested();  // "Cancel Running Action" / "/doa cancel"
    void protectionSettingsChanged();  // a protection settings page was applied
    void trustedClientChanged(const QString& uid, const QString& nickname, bool trusted);  // Trusted List: added / removed
    void spamBlocked();                // Spam Blocker blocked a message (recent list changed)
    void historyChanged();             // Connection History changed (connect, resolved address, delete)
    void channelBackupChanged(const QString& serverUid);  // the deleted-channels list of a server changed
    void eventLogged(uint64 sch, const QString& type, const QString& text);  // Event Log line (only while one is open)
};

}  // namespace doa
