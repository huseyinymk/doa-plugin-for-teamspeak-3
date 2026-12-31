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

#include "core/json_file.h"
#include "core/module.h"
#include "logic/backup/backup_queue.h"
#include "logic/backup/channel_snapshot.h"

#include <QHash>
#include <QMap>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <functional>

namespace doa {

class ChannelRecreator;

// Channel Backup & Recreate. Keeps a copy of every channel of the servers I am connected to (settings,
// description, permissions) in servers/<base64url uid>.channels.json. A deleted channel moves to the "deleted" list
// (last 50), from where Tools > Recreate Deleted Channels… creates it again. Mass Actions > Delete All Channels marks its
// run so "Undo Delete All Channels" can recreate everything it deleted.
// Only the primary tab of a server does this (several of my tabs on one server share the copy).
class ChannelBackupModule : public Module {
    Q_OBJECT
  public:
    ChannelBackupModule();
    ~ChannelBackupModule() override;
    static ChannelBackupModule* instance();  // null before init, after shutdown, and once CrashGuard disabled the module

    QString id() const override { return QStringLiteral("channel_backup"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onServerError(const ServerErrorEvent& ev) override;
    void onChannelDescription(uint64 sch, uint64 channel, const QString& description) override;
    void onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker) override;
    void onChannelDeleted(uint64 sch, uint64 channel, anyID invoker, const QString& invokerName) override;
    void onChannelEdited(uint64 sch, uint64 channel) override;
    void onChannelMoved(uint64 sch, uint64 channel, uint64 newParent) override;
    void onChannelPerm(uint64 sch, uint64 channel, unsigned permId, int value, bool negated, bool skip) override;
    void onChannelPermListFinished(uint64 sch, uint64 channel) override;

    // Deleted channels of a server, oldest first. key() identifies an entry.
    QList<ChannelSnapshot> deleted(const QString& serverUid);
    static QString key(const ChannelSnapshot& s);
    void removeDeleted(const QString& serverUid, const QStringList& keys);
    // Recreates the given deleted entries (plus missing parents and the sub-channels deleted with them). Runs queued
    // (may ask for channel passwords). False if a recreation is running already.
    bool recreate(uint64 sch, const QStringList& keys, bool moveOccupantsBack);
    bool recreating() const;
    void undoDeleteAll(uint64 sch);

    // Delete All Channels: runs `fn` once every channel of this server has a complete copy (at most 60 s later, then the
    // user is asked; at once when no tab keeps a copy of this server, or when permissions cannot be read). If `fn` started
    // the deletion (true), these `channels` and everything below them, as I delete them until it calls `over`, are one run
    // for "Undo Delete All Channels".
    using DeleteAll = std::function<bool(std::function<void()> over)>;
    void beforeDeleteAll(uint64 sch, const QList<uint64>& channels, DeleteAll fn);
    void backupNow(uint64 sch, uint64 channel);
    int pendingBackups(uint64 sch) const;  // channels whose copy is not complete (a refresh of complete ones does not count)
    // Asks again for every channel (permission changes are not announced to clients); every half hour.
    void refreshCopies();

    void setDataDir(const QString& dir) { dataDir_ = dir; }       // tests (there is no settings store)
    void setAnswerTimeoutMs(int ms) { answerTimeoutMs_ = ms; }    // tests
    void setSaveDelayMs(int ms) { saveDelayMs_ = ms; }            // tests
    void setDeleteAllWaitMs(int ms) { deleteAllWaitMs_ = ms; }    // tests
    void setBatchWindowMs(int ms) { batchWindowMs_ = ms; }        // tests

  private:
    struct Server {
        bool loaded = false;
        JsonFile file;  // never written when it could not be read
        QHash<uint64, ChannelSnapshot> channels;
        QList<ChannelSnapshot> deleted;
        QSet<uint64> removed;        // from the list, by the user in this session
        QSet<uint64> deletedInFile;  // the deleted channels the file held when it was last read or written here
        QList<QPair<uint64, uint64>> recreatedIds;  // old id -> new id of every recreation (kept between runs)
        QString lastBatch, currentBatch;
        QSet<uint64> batchChannels;  // what the current run deletes (with everything below)
        qint64 batchUntilMs = 0;     // (its last deletions are announced a moment after it is over)
        bool dirty = false;
        qint64 lastSaveMs = 0;  // (never: long ago, see monoMs)
        QPointer<QTimer> saveTimer;
        int retryMs = 0;  // the last write failed: how long until the next try
    };
    struct Leave {
        QString uid;
        qint64 at = 0;
    };
    enum class Req { Perms, Description };
    struct Tab {
        bool active = false;
        QString uid;
        BackupQueue queue{2};  // 2 channels/s = 4 requests/s (permission list + description)
        QHash<QByteArray, QPair<uint64, Req>> requests;  // return code -> channel, kind
        QHash<uint64, qint64> deadline;                    // outstanding channel -> give up at
        QHash<uint64, QMap<unsigned, ChannelPerm>> permAcc;
        QHash<uint64, uint64> notifyWhenDone;  // "Backup This Channel Now": channel -> the tab that asked
        bool permsDenied = false, descriptionDenied = false;  // I may not read them here (as far as asked since the last refresh)
        qint64 pauseUntil = 0;
        QHash<uint64, QList<Leave>> leaves;  // channel -> clients that just left it
        QPointer<QTimer> treeRefresh;
    };

    Server& server(const QString& uid);
    QString filePath(const QString& uid) const;
    void load(const QString& uid, Server& s);
    static void read(const QJsonObject& o, Server& s);
    // A second TeamSpeak process wrote the file: the deleted channels it added or removed count here too. False: the file
    // cannot be read at the moment (nothing may be written over it).
    bool takeOver(const QString& uid, Server& s);
    void tell(const QString& uid, const QString& text);  // on a tab of that server
    void save(const QString& uid);
    // Written 3 s later, but at most once a minute: the file holds every channel and description, and a long first pass
    // or a bot that keeps renaming a channel would rewrite it all the time. `urgent` (deleted channels, recreations): 3 s
    // in any case. Disconnecting and closing write what is left.
    void saveSoon(const QString& uid, bool urgent = false);
    void saveAll();

    void settle(uint64 sch);  // connected for a while
    void activate(uint64 sch);
    Tab* activeTab(uint64 sch);
    uint64 activeTabFor(const QString& uid) const;
    void refreshTree(uint64 sch);
    bool merge(Server& s, ChannelSnapshot fresh);  // true if the copy changed
    void setDescription(Tab& t, uint64 channel, const QString& description);
    void setPerms(Tab& t, uint64 channel, const QList<ChannelPerm>& perms);
    static void dropRequests(Tab& t, uint64 channel);  // answers that still come for this channel are ignored
    void pump();
    void finishChannel(Tab& t, uint64 channel);
    void tellAsker(uint64 asker, const QString& text);
    void scheduleTreeRefresh(uint64 sch);
    QString incompleteText(uint64 tab);  // what Delete All Channels would keep incompletely (for its question); empty: nothing
    void remapRules(const QString& uid, const QHash<uint64, uint64>& oldToNew);
    void recreationDone(const QString& uid, const QStringList& recreatedKeys, const QList<uint64>& newIds);

    struct Note {
        QStringList names;
        QString by;
        QPointer<QTimer> timer;
    };
    QHash<uint64, Note> notes_;  // chat note about channels deleted together, per tab
    QHash<uint64, Tab> tabs_;
    QSet<uint64> settled_;  // tabs whose channel list is complete: these can take over from another one
    QHash<QString, Server> servers_;
    QTimer pump_{this};
    QTimer refresh_{this};  // permission changes are not announced to clients: every channel is asked again now and then
    QPointer<ChannelRecreator> recreator_;
    QPointer<QObject> deleteAllWait_;  // Delete All Channels waits for the copies (owns what it needs)
    QString dataDir_;
    int answerTimeoutMs_ = 10000;
    int saveDelayMs_ = 3000;
    int batchWindowMs_ = 30000;
    int deleteAllWaitMs_ = 60000;  // how long Delete All Channels waits for the copies before it asks
    bool recreatePending_ = false;  // a recreation is being prepared (password prompts)
    bool stopping_ = false;  // shutdown: no more requests, chat lines or signals to the other modules
};

}  // namespace doa
