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
#include <QTimer>

namespace doa {

// Copy Channel Name / Copy Channel Description (channel menu), Copy Unique ID (client menu).
class CopyToolsModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("copy_tools"); }
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onServerError(const ServerErrorEvent& ev) override;
    void onChannelDescription(uint64 sch, uint64 channel, const QString& description) override;

  private:
    struct Waiting {
        QPointer<QTimer> timeout;  // 5 s
        QString channelName, rc;
    };
    void copyDescription(uint64 sch, uint64 channel);
    QString answered(QPair<uint64, uint64> key);           // nothing is waited for any more; the channel's name
    QHash<QPair<uint64, uint64>, Waiting> waiting_;  // (tab, channel)
};

}  // namespace doa
