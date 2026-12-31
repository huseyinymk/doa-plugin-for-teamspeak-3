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

#include <QWidget>

class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;

namespace doa {

struct HistoryEntry;

// Tools > Connection History… (objectName doa_connection_history; tree "history", search "search").
class ConnectionHistoryWindow : public QWidget {
    Q_OBJECT
  public:
    static void open();

  private:
    explicit ConnectionHistoryWindow(QWidget* parent);
    void refresh();
    void applyFilter();
    struct Target {
        QString address, label, nickname, ipPort;
    };
    static Target targetOf(const QTreeWidgetItem* item);
    void connectTo(const Target& t, bool newTab);
    void showMenu(const QPoint& pos);

    QLineEdit* search_ = nullptr;
    QTreeWidget* tree_ = nullptr;
};

}  // namespace doa
