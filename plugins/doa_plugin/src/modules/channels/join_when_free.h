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
#include "logic/channels/join_when_free.h"

#include <QDialog>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QTimer>

namespace doa {

// Join When Free: channel menu "Join When Free…" waits until the channel has room (and, if chosen, until
// its password is removed or my join power is enough) and joins it at once. One waiting request per server tab;
// "Cancel Join When Free", an optional timeout, the channel's deletion or a disconnect end it.
class JoinWhenFreeModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("join_when_free"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onChannelEdited(uint64 sch, uint64 channel) override;
    void onChannelDeleted(uint64 sch, uint64 channel, anyID invoker, const QString& invokerName) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    struct Pending {
        uint64 channel = 0;
        QString channelName, password;
        bool passwordKnown = false, waitPasswordRemoved = false, keepTryingPower = false, powerDenied = false, asking = false;
        WaitSubscriptions subscriptions;  // the channels DOA subscribed to, to see their clients: given back when it ends
        QPointer<QDialog> prompt;     // the password question while it is open
        // times: monotonic milliseconds (monoMs())
        qint64 deadline = 0;  // 0 = no timeout
        QByteArray attemptRc;
        qint64 lastAttempt = 0;
        qint64 backoffMs = 0, notBefore = 0;  // after "full" refusals: next try not before this time
    };
    void start(uint64 sch, uint64 channel);
    void joined(uint64 sch);  // I am in the channel: the wait is over
    void evaluate(uint64 sch);
    void attempt(uint64 sch);
    void finish(uint64 sch, const QString& note);
    JoinTarget targetOf(uint64 sch, const Pending& p) const;
    // The channels whose clients decide whether there is room: the channel, with a family limit also its sub-channels.
    static QSet<uint64> countedChannels(uint64 sch, uint64 channel);
    void subscribe(uint64 sch, Pending& p);  // to the counted channels; what is not counted any more goes back
    void giveBackSubscriptions(uint64 sch, Pending& p);  // the wait ended
    void unsubscribe(uint64 sch, QList<uint64> ids);
    void unsubscribeWhatILeft(uint64 sch, uint64 left);
    static bool inFamily(uint64 sch, uint64 channel, uint64 root);

    QHash<uint64, Pending> pending_;
    // Per tab: the channel I am in whose subscription is still DOA's to give back (TeamSpeak keeps it while I am in it)
    QHash<uint64, uint64> whenILeave_;
    QTimer tick_{this};
};

}  // namespace doa
