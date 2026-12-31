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

#include "logic/chatlog/chat_query.h"

#include <QList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSaveFile;
class QTimer;
class QTreeWidget;

namespace doa {

// Tools > Chat Log… (objectName doa_chat_log); opens without a connection.
// Filters: "server", "kind", "channel", "person", "from"/"to" (minimum date = any), "search", "conversation"
// (a person's private messages, oldest first). Tree "entries"; buttons "loadMore", "clearFilters", "exportTxt",
// "exportHtml" (to the path in "exportPath"; "browse" picks it), "cancelExport"; label "status".
// An existing file is replaced only after a question ("doa_question"). An export is written a part at a time (TeamSpeak
// stays responsive on a big log); closing the window or Cancel discards the unfinished file.
class ChatLogWindow : public QWidget {
    Q_OBJECT
  public:
    static void open();
    ~ChatLogWindow() override;

  private:
    explicit ChatLogWindow(QWidget* parent);
    ChatQuery query() const;
    void reload();
    void loadMore();
    void addRows(const QList<ChatEntry>& rows);
    void exportTo(bool html);
    void startExport(const QString& path, bool html);
    void exportPart();
    void endExport(const QString& status);

    QComboBox* server_ = nullptr;
    QComboBox* kind_ = nullptr;
    QLineEdit* channel_ = nullptr;
    QLineEdit* person_ = nullptr;
    QDateEdit* from_ = nullptr;
    QDateEdit* to_ = nullptr;
    QLineEdit* search_ = nullptr;
    QCheckBox* conversation_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QPushButton* more_ = nullptr;
    QLineEdit* exportPath_ = nullptr;
    QLabel* status_ = nullptr;
    QTimer* debounce_ = nullptr;
    QList<ChatEntry> shown_;

    // the running export
    QPushButton* exportTxt_ = nullptr;
    QPushButton* exportHtml_ = nullptr;
    QPushButton* cancelExport_ = nullptr;
    QTimer* exportTimer_ = nullptr;
    QSaveFile* exportFile_ = nullptr;
    ChatQuery exportQuery_;
    ChatEntry exportLast_;
    bool exportStarted_ = false, exportAsHtml_ = false;
    int exported_ = 0;
};

}  // namespace doa
