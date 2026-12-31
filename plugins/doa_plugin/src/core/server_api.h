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
#include "logic/backup/channel_snapshot.h"
#include "logic/bans/ban_entry.h"

#include <QByteArray>
#include <QString>

namespace doa {

// Actions sent to the server. Return value = local error code (ERROR_ok if the request was queued);
// the server's answer arrives later as ServerErrorEvent with the same return code.
class IServerApi {
  public:
    virtual ~IServerApi() = default;
    virtual QByteArray createReturnCode() = 0;

    virtual unsigned poke(uint64 sch, anyID client, const QString& msg, const QByteArray& rc) = 0;
    virtual unsigned sendPrivate(uint64 sch, anyID client, const QString& msg, const QByteArray& rc) = 0;
    virtual unsigned sendChannel(uint64 sch, uint64 channel, const QString& msg, const QByteArray& rc) = 0;
    virtual unsigned offlineMessage(uint64 sch, const QString& uid, const QString& subject, const QString& msg, const QByteArray& rc) = 0;
    virtual unsigned move(uint64 sch, anyID client, uint64 channel, const QString& password, const QByteArray& rc) = 0;
    virtual unsigned kickChannel(uint64 sch, anyID client, const QString& reason, const QByteArray& rc) = 0;
    virtual unsigned kickServer(uint64 sch, anyID client, const QString& reason, const QByteArray& rc) = 0;
    virtual unsigned ban(uint64 sch, anyID client, uint64 seconds, const QString& reason, const QByteArray& rc) = 0;
    virtual unsigned setChannelGroup(uint64 sch, uint64 channelGroup, uint64 channel, uint64 clientDbId, const QByteArray& rc) = 0;
    virtual unsigned setTalker(uint64 sch, anyID client, bool talker, const QByteArray& rc) = 0;
    virtual unsigned deleteChannel(uint64 sch, uint64 channel, const QByteArray& rc) = 0;
    virtual unsigned serverGroupAdd(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc) = 0;
    virtual unsigned serverGroupDel(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc) = 0;
    virtual unsigned banDelete(uint64 sch, uint64 banId, const QByteArray& rc) = 0;
    // A ban by IP / name (regular expressions), UID and myTeamSpeak ID, for ban.duration seconds (0 = permanent).
    virtual unsigned banAdd(uint64 sch, const BanEntry& ban, const QByteArray& rc) = 0;
    virtual unsigned banDeleteAll(uint64 sch, const QByteArray& rc) = 0;
    virtual unsigned requestChannelDescription(uint64 sch, uint64 channel, const QByteArray& rc) = 0;
    virtual unsigned requestChannelPermList(uint64 sch, uint64 channel, const QByteArray& rc) = 0;
    // Creates a channel with the snapshot's settings under `parent`, shown below `order` (0 = first).
    // An empty password creates it without one.
    virtual unsigned createChannel(uint64 sch, const ChannelSnapshot& s, uint64 parent, uint64 order, const QString& password, const QByteArray& rc) = 0;
    virtual unsigned addChannelPerms(uint64 sch, uint64 channel, const QList<ChannelPerm>& perms, const QByteArray& rc) = 0;
};

class Ts3ServerApi : public IServerApi {
  public:
    QByteArray createReturnCode() override;
    unsigned poke(uint64 sch, anyID client, const QString& msg, const QByteArray& rc) override;
    unsigned sendPrivate(uint64 sch, anyID client, const QString& msg, const QByteArray& rc) override;
    unsigned sendChannel(uint64 sch, uint64 channel, const QString& msg, const QByteArray& rc) override;
    unsigned offlineMessage(uint64 sch, const QString& uid, const QString& subject, const QString& msg, const QByteArray& rc) override;
    unsigned move(uint64 sch, anyID client, uint64 channel, const QString& password, const QByteArray& rc) override;
    unsigned kickChannel(uint64 sch, anyID client, const QString& reason, const QByteArray& rc) override;
    unsigned kickServer(uint64 sch, anyID client, const QString& reason, const QByteArray& rc) override;
    unsigned ban(uint64 sch, anyID client, uint64 seconds, const QString& reason, const QByteArray& rc) override;
    unsigned setChannelGroup(uint64 sch, uint64 channelGroup, uint64 channel, uint64 clientDbId, const QByteArray& rc) override;
    unsigned setTalker(uint64 sch, anyID client, bool talker, const QByteArray& rc) override;
    unsigned deleteChannel(uint64 sch, uint64 channel, const QByteArray& rc) override;
    unsigned serverGroupAdd(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc) override;
    unsigned serverGroupDel(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc) override;
    unsigned banDelete(uint64 sch, uint64 banId, const QByteArray& rc) override;
    unsigned banAdd(uint64 sch, const BanEntry& ban, const QByteArray& rc) override;
    unsigned banDeleteAll(uint64 sch, const QByteArray& rc) override;
    unsigned requestChannelDescription(uint64 sch, uint64 channel, const QByteArray& rc) override;
    unsigned requestChannelPermList(uint64 sch, uint64 channel, const QByteArray& rc) override;
    unsigned createChannel(uint64 sch, const ChannelSnapshot& s, uint64 parent, uint64 order, const QString& password, const QByteArray& rc) override;
    unsigned addChannelPerms(uint64 sch, uint64 channel, const QList<ChannelPerm>& perms, const QByteArray& rc) override;
};

}  // namespace doa
