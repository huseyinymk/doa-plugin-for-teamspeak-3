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

namespace doa {

// A saved ServerQuery login for one server (global key queryConsole.servers[server uid]).
struct QueryLogin {
    QString host, login, password;  // password in clear only in memory (stored DPAPI-protected)
    int queryPort = 0, serverPort = 0;  // 0 = not known
};

// Tools > Query Console…; saves the password TeamSpeak's "ServerQuery Login" creates.
class QueryConsoleModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("query_console"); }
    QList<MenuItemSpec> menuItems() override;
    void onQueryLoginPassword(uint64 sch, const QString& password) override;

    static bool savedLogin(const QString& serverUid, QueryLogin* out);
    static void saveLogin(const QString& serverUid, const QueryLogin& l);
    static void forgetLogin(const QString& serverUid);  // "Remember" turned off
};

}  // namespace doa
