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
// DEV ONLY test driver. Reads "<id> <command> ..." lines from <config>/doa-testkit/cmd.txt and
// answers "OK <id> ..." / "FAIL <id> ..." in out.log. Also logs "CMD <id> ..." for every command it reads and
// "EVENT ..." lines for its own connections (tester, bots, "connect" tabs).
#pragma once

#include "teamspeak/public_definitions.h"
#include "teamspeak/public_errors.h"
#include "teamspeak/public_rare_definitions.h"
#include "plugin_definitions.h"
#include "ts3_functions.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <functional>

class QTreeView;

namespace tk {

extern TS3Functions g_ts3;

class Driver : public QObject {
    Q_OBJECT
  public:
    static Driver& instance();
    static inline int waitDivisor = 1;  // unit tests only: shorter polls and waits (a fake TeamSpeak needs no time)
    void start(const QString& dir);
    void stop();
    void setPluginId(const QString& id) { pluginId_ = id; }

    // TeamSpeak events forwarded from exports
    void onConnectStatus(uint64 sch, int status, unsigned err);
    void onNewChannelCreated(uint64 sch, uint64 cid, const QString& name);
    // an answer of the server to a request; true if it carried one of the testkit's return codes
    bool onServerError(uint64 sch, unsigned error, const QString& message, const QString& returnCode, const QString& extra = {});
    void event(const QString& line);  // writes "EVENT <line>" (one line: line breaks are escaped)
    // a tab the testkit opened (tester, bots, "connect" tabs) that is still open, also after its connection is gone:
    // the only tabs it logs, types into or closes
    bool isTestTab(uint64 sch) const { return tabs_.contains(sch); }

    bool eventFilter(QObject* obj, QEvent* ev) override;

  private:
    void poll();
    void run(const QString& id, const QString& raw);
    // Every command gets exactly one answer: a second one is not written, and stop() answers the rest.
    void ok(const QString& id, const QString& payload = {});
    void fail(const QString& id, const QString& why);
    void writeOut(const QString& line);

    // Runs fn after ms on the GUI thread. The timer is a child of runtime_, which stop() deletes: no timer may call
    // into this DLL after TeamSpeak unloads it (QTimer::singleShot timers would outlive the plugin).
    void after(int ms, std::function<void()> fn);
    // Lets TeamSpeak finish a tab switch. Nothing of the testkit runs meanwhile: a queued action that opens a modal
    // window would keep the caller (poll() or a tab scan) on the stack until that window closes.
    void settle();
    // Runs action on a fresh event-loop turn and answers with result() once it returns. The action may open a modal
    // dialog (a nested event loop that returns only when the dialog closes): then "OK <id> modal" comes after 300 ms.
    void runDeferred(const QString& id, std::function<void()> action, std::function<void()> result);
    // A return code for a server request of command id: the command is answered when the server answers (or FAIL
    // after 10 s). done, if given, decides the answer itself.
    QByteArray returnCode(const QString& id, const QString& okPayload = {}, std::function<void(unsigned, const QString&)> done = {});
    // after sending a request with rc: FAIL at once if it was not sent; without a return code, OK at once
    void sent(const QString& id, const QByteArray& rc, unsigned sendError, const QString& okPayload = {});

    void cmdUp(const QString& id, const QString& count);
    void cmdDown(const QString& id);
    void finishDown();
    void cmdQuit(const QString& id, bool force);
    void quitWhenClear(const QString& id, bool force, int tries, int ownFrames);
    void cmdState(const QString& id);
    void cmdMkChannel(const QString& id, const QStringList& args);
    void cmdCtxMenu(const QString& id, const QString& kind, const QString& name, const QString& menuText, bool dumpOnly);
    void cmdTopMenu(const QString& id, const QString& path);
    void cmdTsMenu(const QString& id, const QString& path);
    void cmdDialog(const QString& id, const QString& rest);
    void cmdShot(const QString& id, const QString& name);
    void cmdMenuShot(const QString& id, const QString& name, const QString& submenu);
    void cmdDoaInfo(const QString& id, const QString& kind, const QString& name);
    void cmdChat(const QString& id, const QString& text);
    void cmdChatText(const QString& id, int lines);
    void cmdTab(const QString& id);
    void cmdTreeSelect(const QString& id, const QString& names);
    void cmdTreeClick(const QString& id, const QString& kind, const QString& name, bool ctrl);
    void cmdTreePos(const QString& id, const QString& kind, const QString& name);
    void cmdFile(const QString& id, bool copy, const QString& rest);

    QString nickOf(uint64 sch) const;
    QTreeView* testerTree();
    bool activateTesterTab();
    bool isRealServer(uint64 sch) const;
    // opens a tab that connects to address and keeps it in tabs_; 0 and the error when TeamSpeak refuses
    uint64 connectTab(const char* label, const QString& address, const QString& nick, const QString& identity, int role, bool foreign, unsigned* error);
    void closeTabs(const QSet<uint64>& which);  // finds each tab at the moment it is closed: tabs may have moved
    void forgetClosedTabs();
    void forgetTab(uint64 sch);
    bool mayClose(uint64 sch) const;  // not while someone uses a leftover tab for another connection
    void finishUpIfReady();
    void failUp(const QString& why);
    // "<dir>/shots/<name>.png" with only the file name part of name (no folders), or empty if name has none
    QString shotPath(const QString& name) const;

    QString dir_;
    QString configDir_;  // TeamSpeak's config folder (%APPDATA%\TS3Client)
    QString pluginId_;
    qint64 offset_ = 0;
    QTimer timer_;
    QString tokenPath_;
    QObject* runtime_ = nullptr;  // parent of every pending timer; deleted in stop()

    QSet<QString> pending_;  // commands without an answer yet
    int running_ = 0;        // after() callbacks on the stack (one stays there under a modal window's event loop)
    bool settling_ = false;  // inside settle()
    bool quitting_ = false;  // TeamSpeak's Quit is queued: nothing of the testkit may be on the stack when it runs

    // Every tab the testkit opened, until it is closed. "up" and "down" close the tabs whose connection is gone, and DOA
    // keeps seeing the bots' tabs as other people's (should TeamSpeak reconnect one by itself).
    static constexpr int kTester = 0, kExtra = -1;
    struct Tab {
        int role = kExtra;     // kTester, the bot's number (1..) or kExtra ("connect")
        bool live = true;      // connected or connecting to the test server
        bool foreign = false;  // someone else's connection for DOA
        bool listed = false;   // TeamSpeak has listed it: when it does not any more, the tab was closed
    };
    QHash<uint64, Tab> tabs_;
    uint64 tester_ = 0;  // connected or connecting
    QSet<uint64> bots_;  // likewise
    void publishForeignTabs();
    QSet<uint64> established_;
    QHash<uint64, QString> connectError_;  // what the server said to a tab that is not connected (why it refuses a bot)
    QString upId_;
    bool upFailing_ = false;  // a connection of this "up" was lost: it fails once the server's reason had time to arrive
    int upWanted_ = 0;
    QTimer upTimeout_;

    // "down": waiting for these tabs to disconnect, then their tabs are closed
    QString downId_;
    QSet<uint64> downWaiting_;

    // pending context-menu action
    QString menuId_, menuText_;
    bool menuDump_ = false;
    bool menuShot_ = false;
    QHash<QString, QString> pendingChannels_;  // channel name -> command id

    struct PendingRequest {
        QString id;
        QString okPayload;
        std::function<void(unsigned, const QString&)> done;
    };
    QHash<QString, PendingRequest> requests_;  // return code -> command
};

}  // namespace tk
