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

#include "logic/clients/find_client.h"

#include <QList>
#include <QWidget>

class QLabel;
class QLineEdit;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace doa {

// Tools > Find Client… (objectName doa_find_client): searches every server I am connected to, and the client database
// for clients seen before. Children: "query", tree "results" (sections "Online" / "Seen before"), label "status".
// Double click on an online row: that server's tab comes to the front and I join the client's channel.
class FindClientWindow : public QWidget {
    Q_OBJECT
  public:
    static void open();

  private:
    explicit FindClientWindow(QWidget* parent);
    void search();
    // By value: results_ (where c comes from) is replaced by the next search, which may run before this is through.
    void join(FoundClient c);
    void joinChannel(const FoundClient& c, uint64 channel);  // c's server tab is in front
    void showMenu(const QPoint& pos);
    static QList<FoundClient> onlineClients();

    QLineEdit* query_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* status_ = nullptr;
    QTimer* debounce_ = nullptr;
    QList<FoundClient> results_;
    QString joinRc_, joinName_;  // the last "Go to Their Channel" request
};

}  // namespace doa
