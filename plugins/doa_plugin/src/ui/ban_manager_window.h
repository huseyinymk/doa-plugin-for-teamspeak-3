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

#include "logic/bans/ban_entry.h"

#include <QHash>
#include <QList>
#include <QPointer>
#include <QStringList>
#include <QWidget>

#include <functional>

class QCloseEvent;
class QLabel;
class QLineEdit;
class QTimer;
class QTreeWidget;

namespace doa {

struct ServerErrorEvent;

// Tools > Ban List Manager… (objectName doa_ban_manager) for the server tab it was opened on.
// Children: tree "bans", "search", buttons "refresh", "add", "edit", "remove", "removeAll", "copy", "exportBans",
// "importBans", "history", label "status". Dialogs: doa_ban_add (fields ip, name, uid, mytsid, reason, duration),
// doa_ban_history.
// Many bans at once (Delete Selected, Import) go through the mass-action queue (Flood Protection); single changes are
// sent directly and each change keeps its own bookkeeping (answers, errors, a time limit).
class BanManagerWindow : public QWidget {
    Q_OBJECT
  public:
    static void open(uint64 sch);

  protected:
    void closeEvent(QCloseEvent* ev) override;

  private:
    explicit BanManagerWindow(uint64 sch, QWidget* parent);
    void refresh(const QString& doneText = QString());
    void fill(const QString& doneText);
    void applyFilter();
    void applyTypedFilter();     // the search typed last counts at once (before an action on what it shows)
    QList<BanEntry> selected();  // without rows the search hides
    QList<BanEntry> shown();

    // One change of the list (add, edit, delete all): its requests, their errors and what to say when it is done.
    struct Change {
        QString doneText;
        QStringList errors;
        int open = 0;  // requests without an answer
        QPointer<QTimer> timeout;
    };
    struct What {
        QString name;    // "ban Spammer"
        QString failed;  // "Could not ban Spammer"
    };
    struct Request {
        int change = 0;
        What what;
        std::function<void()> afterOk;  // next step once the server accepted it
    };
    int beginChange(const QString& doneText);
    // The tab is still connected to the server this list is from: ban ids and the list itself mean nothing elsewhere.
    bool sameServer() const;
    // Sends one request of a change; false (and the error noted) when it could not be sent.
    bool send(int change, const What& what, const std::function<unsigned(const QByteArray& rc)>& fn, std::function<void()> afterOk = {});
    void sent(int change);  // every request of the change is out: wait for the answers (or report at once)
    void finishChange(int change);
    void onServerError(const ServerErrorEvent& ev);
    // Many requests through the mass-action queue; the list is reloaded when it finished.
    void runBatch(const QString& title, const QList<BanEntry>& bans, bool remove, const QString& doneText);

    void addNew();
    void editSelected();
    void removeSelected();
    void removeAll();
    void copySelected();
    void exportBans();
    void importBans();
    void banFromHistory();

    uint64 sch_ = 0;
    QString serverUid_, serverName_;
    QList<BanEntry> bans_;
    QStringList searchTexts_;  // banSearchText of each ban
    QString listError_;  // non-empty: bans_ is not the whole list
    bool filled_ = false;  // the list was shown once: keep the user's sort column
    QHash<int, Change> changes_;
    QHash<QString, Request> requests_;  // return code -> its request
    int nextChange_ = 0;
    bool batch_ = false;  // a mass action of this window is running
    bool closing_ = false;  // closed by the user while a change is not finished: hidden until it is
    QLineEdit* search_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* status_ = nullptr;
    QTimer* filterDelay_ = nullptr;
};

}  // namespace doa
