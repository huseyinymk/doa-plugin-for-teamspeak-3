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
#include "logic/protection/rate_limiter.h"
#include "logic/protection/spam_filter.h"

#include <QDateTime>
#include <QJsonObject>
#include <QList>

namespace doa {

// Blocks spam pokes and messages before TeamSpeak shows them (global key spamBlocker).
class SpamBlockerModule : public Module {
    Q_OBJECT
  public:
    struct Blocked {
        QDateTime time;
        QString server, type, nick, uid, reason, text;
        quint64 id = 0;  // unique in this session (keeps the selection in the list)
    };

    QString id() const override { return QStringLiteral("spam_blocker"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
    bool filterPoke(uint64 sch, anyID from, const QString& fromName, const QString& fromUid, const QString& msg) override;
    bool filterText(uint64 sch, anyID targetMode, anyID from, const QString& fromName, const QString& fromUid, const QString& msg) override;

    static SpamConfig config();
    static void saveConfig(const SpamConfig& c);
    static QList<Blocked> recentlyBlocked();  // newest first, at most 50 (memory only)
    static void clearRecentlyBlocked();

  private:
    bool check(uint64 sch, MsgType type, anyID from, const QString& fromName, const QString& fromUid, const QString& msg);

    SpamFilter filter_;
    QJsonObject section_;  // the stored settings filter_ has (read again only when they change)
    RateLimiter replyLimit_{30000};
};

}  // namespace doa
