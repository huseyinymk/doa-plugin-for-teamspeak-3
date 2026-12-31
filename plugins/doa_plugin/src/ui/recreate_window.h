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

#include "teamspeak/public_definitions.h"

#include <QString>
#include <QWidget>

class QCheckBox;
class QLabel;
class QPushButton;
class QTreeWidget;

namespace doa {

// Tools > Recreate Deleted Channels… (objectName doa_recreate_channels) for the server tab it was opened on.
// Children: tree "channels" (Deleted at, Channel, By, Permissions saved; multi-select), check box "moveBack",
// buttons "recreate" (off while channels are being recreated), "remove", "close", label "status".
class RecreateWindow : public QWidget {
    Q_OBJECT
  public:
    static void open(uint64 sch);

  private:
    RecreateWindow(uint64 sch, QWidget* parent);
    void fill();         // the list (the selection stays)
    void updateState();  // status line and Recreate button
    QStringList selectedKeys() const;
    void recreateSelected();
    void removeSelected();

    uint64 sch_ = 0;
    QString serverUid_;
    QTreeWidget* tree_ = nullptr;
    QCheckBox* moveBack_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* recreate_ = nullptr;
};

}  // namespace doa
