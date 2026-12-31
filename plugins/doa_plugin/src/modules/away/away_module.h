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
#include "logic/away/auto_reply.h"
#include "logic/away/away_logic.h"

#include <QDateTime>
#include <QHash>
#include <QPair>
#include <QSet>
#include <QTimer>

namespace doa {

// Away & Auto Reply.
// Away: "Set Away / Back" (top menu, hotkey) or automatically after N idle minutes / when Windows is locked; sets the
// away status and message, optionally mutes microphone/speakers and moves to the server's AFK channel; coming back
// undoes only what DOA changed. Auto Reply answers private messages and/or pokes (while away or always).
class AwayModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("away"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onChatMessage(const ChatMessage& m) override;
    void onTalkStatusChange(uint64 sch, int status, bool whisper, anyID client) override;
    void onClientUpdated(uint64 sch, anyID client) override;
    void onServerError(const ServerErrorEvent& ev) override;

    static AwayConfig loadAway();
    static AutoReplyConfig loadReply();
    static void save(const AwayConfig& a, const AutoReplyConfig& r);
    static uint64 afkChannel(const QString& serverUid);
    static void setAfkChannel(const QString& serverUid, uint64 channel);
    // Channels were recreated with new ids: the AFK channel follows. true = it was one of them.
    static bool remapAfkChannel(const QString& serverUid, const QHash<uint64, uint64>& oldToNew);

  private:
    void toggle();
    void poll();
    void updatePolling();  // the poll runs only while it has something to do
    void setActive(bool on, bool manual);
    // `carried`: DOA's changes of the tab's last server, when it connected to another one (see carryOver)
    void applyTo(uint64 sch, const AwayChanges& carried = {});
    // Undoes and forgets what DOA changed (the tab must be connected). false: I stay away there, with a message of my own.
    bool restore(uint64 sch);
    void reconnected(uint64 sch);  // a moment after a connection was established
    void trackAway(uint64 sch);    // "once per away": a new away period, also by TeamSpeak's own away
    AwayPeriods::Start nowStart() const;
    void moveMe(uint64 sch, uint64 channel, bool toAfk);
    void moveFailed(uint64 sch, bool toAfk, const QString& why);
    QString awayMessage() const;
    QList<uint64> connectedTabs() const;  // mine
    QList<uint64> tabsInScope() const;

    AwayConfig away_;
    AutoReplyConfig reply_;
    bool active_ = false, manual_ = false;
    QDateTime since_;          // {time}: when I went away (wall clock)
    qint64 sinceMono_ = 0;     // the same moment on the monotonic clock: {duration}
    // Per tab: what DOA changed. While not away only tabs that had no connection when I came back: undone when they
    // reconnect.
    QHash<uint64, AwayChanges> changes_;
    QSet<uint64> reconnecting_;  // tabs with a record that lost their connection, until reconnected()
    AutoReplyGate gate_;
    AwayPeriods periods_;
    QHash<QByteArray, QPair<uint64, bool>> moves_;  // return code -> (tab, to the AFK channel / back)
    QTimer poll_{this};
    // monotonic milliseconds (monoMs())
    qint64 lastMessageUpdate_ = 0;
    qint64 lastTalkMs_ = 0;  // when I last spoke (activity for Auto Away)
};

}  // namespace doa
