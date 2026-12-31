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

class QLabel;
class QTreeWidget;

namespace doa {

// Client menu "Nickname History…" (objectName doa_nickname_history): every nickname of that client (UID) with first
// and last seen and the server. Children: label "uid", tree "names", buttons "copyUid", "notes", "close".
class NicknameHistoryWindow : public QWidget {
    Q_OBJECT
  public:
    static void open(uint64 sch, anyID client);
    static void openUid(const QString& uid, const QString& nickname);  // e.g. from Find Client (no connection needed)

  private:
    NicknameHistoryWindow(const QString& uid, const QString& nickname, QWidget* parent);
    void fill();

    QString uid_, nickname_;
    QLabel* uidLabel_ = nullptr;
    QTreeWidget* tree_ = nullptr;
};

}  // namespace doa
