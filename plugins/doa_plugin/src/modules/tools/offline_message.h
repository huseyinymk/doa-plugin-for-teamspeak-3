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
#include <QPointer>
#include <functional>

class QDialog;

namespace doa {

// The longest subject and message DOA sends.
constexpr int kOfflineSubjectMax = 200;
constexpr int kOfflineMessageMax = 4096;

// Client menu "Send Offline Message…" and Tools > "Send Offline Message by UID…".
class OfflineMessageModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("offline_message"); }
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    // uid empty = the dialog asks for it
    void openDialog(uint64 sch, const QString& uid, const QString& nickname);
    struct Pending {
        QString to;
        QPointer<QDialog> dialog;                     // stays open until the server took the message
        std::function<void(const QString&)> refused;  // shows why in the dialog; it can be sent again
    };
    QHash<QString, QPair<uint64, Pending>> pending_;  // return code -> (tab, what was sent)
};

}  // namespace doa
