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

#include "core/plugin.h"
#include "core/settings_store.h"

#include <QList>
#include <QPair>
#include <QString>

namespace doa {

struct ClientIdentity {
    QString uid;
    QList<uint64> serverGroups;
    uint64 channelGroup = 0;
};

// Trusted List view over SettingsStore: clients (by UID, all servers) in global.json["trusted"],
// server/channel groups (per server) in the server file ["trusted"]. Every change is saved immediately.
class TrustedList {
  public:
    explicit TrustedList(SettingsStore& store) : store_(store) {}

    bool isTrusted(const QString& serverUid, const ClientIdentity& c) const;

    bool containsClient(const QString& uid) const;
    void addClient(const QString& uid, const QString& nickname);
    void removeClient(const QString& uid);
    bool toggleClient(const QString& uid, const QString& nickname);  // true if trusted afterwards
    QList<QPair<QString, QString>> clients() const;                  // (uid, last nickname)

    QList<uint64> serverGroups(const QString& serverUid) const;
    void setServerGroups(const QString& serverUid, const QList<uint64>& ids);
    QList<uint64> channelGroups(const QString& serverUid) const;
    void setChannelGroups(const QString& serverUid, const QList<uint64>& ids);

  private:
    QList<uint64> groups(const QString& serverUid, const char* key) const;
    void setGroups(const QString& serverUid, const char* key, const QList<uint64>& ids);
    SettingsStore& store_;
};

}  // namespace doa
