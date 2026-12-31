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

#include <QHash>
#include <QPair>

namespace doa {

// Client menu "Add/Remove Server Group by ID…": adds the group if the client is not a member, otherwise removes it.
// Works for groups the TeamSpeak UI does not offer (e.g. ServerQuery groups like "Admin Server Query").
class GroupToggleModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("group_toggle"); }
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    void toggle(uint64 sch, anyID client);
    struct Pending {
        QString success, failure;  // what to say when the server answers
        QString log;               // the same in English, for the log
    };
    QHash<QString, QPair<uint64, Pending>> pending_;  // return code -> (tab, texts)
};

}  // namespace doa
