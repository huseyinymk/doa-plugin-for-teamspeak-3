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

#include "core/chat_log_db.h"
#include "core/module.h"
#include "logic/protection/scope.h"

#include <QJsonObject>
#include <QTimer>

namespace doa {

// Chat Logger settings (global "chatLog").
struct ChatLogConfig {
    bool enabled = true;
    bool logOwn = true;
    qint64 maxRows = 1000000;  // 0 = unlimited
    int maxDays = 0;           // 0 = no age limit
    ServerScope scope;

    static ChatLogConfig load();
    void save() const;
};

// Chat Logger: every server/channel/private message and poke on my servers goes to doa-plugin/chatlog.db;
// Tools > Chat Log… searches it (also without a connection). Settings page "Chat Logger".
// Long work on a big log (pruning, building the search index) runs a part at a time on timers, never all at once.
class ChatLoggerModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("chat_logger"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onChatMessage(const ChatMessage& m) override;

    static ChatLogDb* db();  // null before init / after shutdown
    // The stored settings changed (the settings page, or a restored backup): they apply now. Only lower limits remove
    // anything at once (the hourly prune does the rest): no pass over a big log on every OK.
    static void settingsChanged();

  private:
    static void pruneNow();  // starts pruning to the current limits (in parts)
    QTimer flush_{this}, prune_{this}, pruneStep_{this}, indexStep_{this};
    int pruned_ = 0;
};

}  // namespace doa
