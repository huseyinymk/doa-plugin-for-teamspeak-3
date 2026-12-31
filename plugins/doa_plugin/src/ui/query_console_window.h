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

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTcpSocket;
class QTimer;

namespace doa {

// Tools > Query Console… (objectName doa_query_console): raw ServerQuery over TCP.
// Children: host, queryPort, serverPort, login, password, remember, connect, output, command, send.
class QueryConsoleWindow : public QWidget {
    Q_OBJECT
  public:
    static void open(uint64 sch);
    static void loginSaved(const QString& serverUid);  // TeamSpeak made a login: an open window of that server takes it

  protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;

  private:
    explicit QueryConsoleWindow(QWidget* parent);
    ~QueryConsoleWindow() override;
    void prefill(uint64 sch);
    void takeSavedLogin();
    void toggleConnection();
    // What the server's next "error id=…" line answers: the login (saved only when it succeeded), a normal command,
    // the silent keep-alive (its answer is not printed) or "help" (plain text, printed as it is).
    enum class Answer { Normal, Login, Silent, Help };
    void sendLine(const QString& line, bool echo = true, Answer kind = Answer::Normal);
    void sendCommand();  // each line of the command field
    void sendOne(const QString& command);
    void onData();
    enum class Color { Text, Hint, Command, Ok, Error, Notify };
    void print(const QString& text, Color color = Color::Text);
    enum class Link { Off, Connecting, On };
    void setLink(Link link);  // button text, which fields can be used

    QLineEdit* host_ = nullptr;
    QSpinBox* queryPort_ = nullptr;
    QSpinBox* serverPort_ = nullptr;
    QLineEdit* login_ = nullptr;
    QLineEdit* password_ = nullptr;
    QCheckBox* remember_ = nullptr;
    QPushButton* connect_ = nullptr;
    QPlainTextEdit* output_ = nullptr;
    QLineEdit* command_ = nullptr;
    QPushButton* send_ = nullptr;
    QTcpSocket* socket_ = nullptr;
    QTimer* keepAlive_ = nullptr;
    QByteArray buffer_;
    QStringList history_;
    int historyPos_ = 0;
    QString serverUid_;
    QList<Answer> pending_;  // one per command sent, in order
};

}  // namespace doa
