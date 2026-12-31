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
#include "modules/backup/channel_backup.h"

#include "core/action_queue.h"
#include "core/crash_guard.h"
#include "core/general_settings.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/backup/recreate_order.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "modules/away/away_module.h"
#include "modules/backup/channel_recreator.h"
#include "modules/mass_actions/common.h"
#include "modules/protection/context.h"
#include "ui/dialogs.h"
#include "ui/recreate_window.h"
#include "ui/settings_window.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <limits>
#include <memory>
#include <optional>

namespace doa {

namespace {
ChannelBackupModule* g_instance = nullptr;
constexpr int kMaxDeleted = 50;
constexpr int kFloodPauseMs = 30000;
constexpr int kLeaveWindowMs = 3000;
constexpr qint64 kSaveGapMs = 60000;
constexpr int kSaveRetryMaxMs = 5 * 60000;
constexpr int kMaxRecreatedIds = 2000;

qint64 nowMs() { return monoMs(); }  // monotonic: rate limits and windows ignore changes of the PC clock
ServerState& st() { return Plugin::instance().state(); }
IServerApi& api() { return Plugin::instance().api(); }

QSet<uint64> idsOf(const QList<ChannelSnapshot>& channels)
{
    QSet<uint64> ids;
    for (const ChannelSnapshot& c : channels)
        ids.insert(c.id);
    return ids;
}

// "Undo Delete All Channels" stays available while channels of that run are left (failed ones can be tried again).
void forgetEmptyBatch(const QList<ChannelSnapshot>& deleted, QString& lastBatch)
{
    if (std::none_of(deleted.cbegin(), deleted.cend(), [&](const ChannelSnapshot& c) { return !lastBatch.isEmpty() && c.batch == lastBatch; }))
        lastBatch.clear();
}

bool isPrimaryTab(uint64 sch) { return !prot::isForeignTab(sch) && prot::myConnections().isPrimary(sch); }

}  // namespace

ChannelBackupModule::ChannelBackupModule()
{
    pump_.setInterval(250);
    onTimeout(pump_, this, [this] { pump(); });
    refresh_.setInterval(30 * 60 * 1000);
    onTimeout(refresh_, this, [this] { refreshCopies(); });
}

void ChannelBackupModule::refreshCopies()
{
    for (auto it = tabs_.begin(); it != tabs_.end(); ++it) {
        const uint64 sch = it.key();
        if (!it->active || !st().connected(sch))
            continue;
        it->permsDenied = it->descriptionDenied = false;  // I may have been given the permission meanwhile
        refreshTree(sch);  // a channel missing from the copy gets one (its answers only update copies that exist)
        for (const ChannelInfo& c : st().channels(sch))
            it->queue.enqueueRefresh(c.id);
    }
    pump_.start();
}

ChannelBackupModule::~ChannelBackupModule()
{
    if (g_instance == this)
        g_instance = nullptr;
}

ChannelBackupModule* ChannelBackupModule::instance() { return g_instance && g_instance->enabled() ? g_instance : nullptr; }

QString ChannelBackupModule::key(const ChannelSnapshot& s) { return QStringLiteral("%1@%2").arg(s.id).arg(s.deletedAt.toMSecsSinceEpoch()); }

void ChannelBackupModule::init()
{
    g_instance = this;
    stopping_ = false;
    refresh_.start();
    // Plugin enabled while connected: back up the open servers too.
    after(2000, [this] {
        uint64* handlers = nullptr;
        if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
            return;
        for (uint64* p = handlers; *p; ++p)
            if (st().connected(*p))
                settle(*p);
        ts3().freeMemory(handlers);
    }, this);
}

void ChannelBackupModule::shutdown()
{
    stopping_ = true;
    // a recreation in progress: what it created so far is kept (nobody would know the new ids of those channels later)
    if (const QPointer<ChannelRecreator> r = recreator_) {
        r->abandon();
        delete r.data();
    }
    pump_.stop();
    refresh_.stop();
    for (QTimer* t : findChildren<QTimer*>())
        t->stop();
    delete deleteAllWait_.data();
    saveAll();
    tabs_.clear();
    g_instance = nullptr;
}

QList<MenuItemSpec> ChannelBackupModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Recreate Deleted Channels…"), I18N_NOOP("Tools"), false,
             [](uint64 sch, uint64) { RecreateWindow::open(sch); }},
            {PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Backup This Channel Now"), QString(), false,
             [this](uint64 sch, uint64 cid) { backupNow(sch, cid); }}};
}

// ---- storage

QString ChannelBackupModule::filePath(const QString& uid) const
{
    QString name = SettingsStore::serverFileName(uid);
    name.chop(5);  // ".json"
    return QDir(dataDir_.isEmpty() ? Plugin::instance().settings().dir() : dataDir_).filePath(QStringLiteral("servers/") + name + QStringLiteral(".channels.json"));
}

ChannelBackupModule::Server& ChannelBackupModule::server(const QString& uid)
{
    Server& s = servers_[uid];
    if (!s.loaded)
        load(uid, s);
    return s;
}

void ChannelBackupModule::load(const QString& uid, Server& s)
{
    s.loaded = true;
    s.file = JsonFile(filePath(uid), JsonFile::Root::Object);
    const QJsonObject o = s.file.load().object();
    if (!s.file.writable()) {
        tell(uid, i18n("The channel backup of this server could not be read: %1. It stays as it is, and channels deleted now are kept "
                       "only until TeamSpeak closes. If this comes every time, the file is damaged: move it away.")
                      .arg(QDir::toNativeSeparators(s.file.path())));
        return;
    }
    read(o, s);
}

void ChannelBackupModule::tell(const QString& uid, const QString& text)
{
    // from the event loop: this may run inside a TeamSpeak callback
    after(0, [this, uid, text] {
        const uint64 tab = activeTabFor(uid);
        tab ? printToTab(tab, text) : printToTab(text);
    }, this);
}

void ChannelBackupModule::read(const QJsonObject& o, Server& s)
{
    const QJsonObject channels = o.value(QStringLiteral("channels")).toObject();
    for (auto it = channels.begin(); it != channels.end(); ++it) {
        const ChannelSnapshot c = ChannelSnapshot::fromJson(it.value().toObject());
        if (c.id)
            s.channels.insert(c.id, c);
    }
    for (const QJsonValue& v : o.value(QStringLiteral("deleted")).toArray())
        s.deleted.append(ChannelSnapshot::fromJson(v.toObject()));
    for (const QJsonValue& v : o.value(QStringLiteral("recreatedIds")).toArray()) {
        const QJsonArray pair = v.toArray();
        const uint64 from = pair.at(0).toString().toULongLong(), to = pair.at(1).toString().toULongLong();
        if (from && to)
            s.recreatedIds.append({from, to});
    }
    s.lastBatch = o.value(QStringLiteral("lastDeleteAll")).toString();
    s.deletedInFile = idsOf(s.deleted);
}

bool ChannelBackupModule::takeOver(const QString& uid, Server& s)
{
    if (!s.file.writable() || !s.file.changedOnDisk() || !QFileInfo::exists(s.file.path()))
        return true;
    JsonFile now(s.file.path(), JsonFile::Root::Object);
    const QJsonObject o = now.load().object();
    if (!now.writable() && !now.damaged())
        return false;
    if (o.isEmpty()) {  // spoilt by another program: what this session knows is written again
        if (now.damaged()) {
            const QString kept = setAside(now.path());
            if (kept.isEmpty())
                return false;
            tell(uid, i18n("%1 was damaged while TeamSpeak was running, so it was written again. The damaged file was kept as %2.")
                          .arg(QDir::toNativeSeparators(now.path()), QFileInfo(kept).fileName()));
        }
        saveSoon(uid, true);
        return true;
    }
    Server other;
    read(o, other);
    QSet<uint64> gone = s.removed;  // recreated or removed from the list, maybe before the deletion was in a file at all
    for (const auto& pair : std::as_const(s.recreatedIds))
        if (!other.recreatedIds.contains(pair))
            other.recreatedIds << pair;
    s.recreatedIds = other.recreatedIds;
    for (const auto& pair : std::as_const(s.recreatedIds))
        gone.insert(pair.first);
    QHash<uint64, ChannelSnapshot> mine;  // (a channel id is deleted only once)
    for (const ChannelSnapshot& c : std::as_const(s.deleted))
        mine.insert(c.id, c);
    QList<ChannelSnapshot> all;
    for (const ChannelSnapshot& c : std::as_const(other.deleted)) {
        const auto here = mine.constFind(c.id);
        if (gone.contains(c.id) || (here == mine.cend() && s.deletedInFile.contains(c.id)))
            continue;  // recreated or removed here
        all << (here != mine.cend() && !here->batch.isEmpty() ? *here : c);
        if (here != mine.cend())
            all.last().deletedAt = here->deletedAt;  // open windows know it by that (see key)
    }
    for (const ChannelSnapshot& c : std::as_const(s.deleted))
        if (!other.deletedInFile.contains(c.id) && !s.deletedInFile.contains(c.id) && !gone.contains(c.id))  // else it was recreated or removed there
            all << c;
    std::stable_sort(all.begin(), all.end(), [](const ChannelSnapshot& a, const ChannelSnapshot& b) { return a.deletedAt < b.deletedAt; });
    s.deleted = all;
    s.lastBatch = std::max(s.lastBatch, other.lastBatch);
    forgetEmptyBatch(s.deleted, s.lastBatch);
    trimDeleted(s.deleted, kMaxDeleted, s.lastBatch);
    s.deletedInFile = other.deletedInFile;
    s.file = now;
    return true;
}

void ChannelBackupModule::save(const QString& uid)
{
    auto it = servers_.find(uid);
    if (it == servers_.end() || !it->dirty || !it->file.writable())
        return;
    const bool current = takeOver(uid, it.value());
    const Server& s = it.value();
    QJsonObject channels;
    for (const ChannelSnapshot& c : s.channels)
        channels.insert(QString::number(c.id), c.toJson());
    QJsonArray deleted;
    for (const ChannelSnapshot& c : s.deleted)
        deleted.append(c.toJson());
    QJsonArray recreated;
    for (const auto& [from, to] : s.recreatedIds)
        recreated.append(QJsonArray{QString::number(from), QString::number(to)});
    // "server", not "serverUid": the settings backup reads every servers/*.json that has a serverUid.
    const QJsonObject o{{QStringLiteral("server"), uid}, {QStringLiteral("channels"), channels}, {QStringLiteral("deleted"), deleted},
                        {QStringLiteral("recreatedIds"), recreated}, {QStringLiteral("lastDeleteAll"), s.lastBatch}};
    if (current && it->file.save(QJsonDocument(o), QJsonDocument::Compact)) {
        it->deletedInFile = idsOf(s.deleted);
        it->dirty = false;
        it->lastSaveMs = nowMs();
        it->retryMs = 0;
    } else if (!stopping_) {  // another program holds the file for a moment, or the disk is full: again later, less and less often
        it->retryMs = std::min(std::max(2 * it->retryMs, saveDelayMs_), kSaveRetryMaxMs);
        if (it->saveTimer && it->saveTimer->isActive())
            it->saveTimer->start(it->retryMs);
        else
            it->saveTimer = after(it->retryMs, [this, uid] { save(uid); }, this);
    }
}

void ChannelBackupModule::saveSoon(const QString& uid, bool urgent)
{
    Server& s = server(uid);
    if (!s.file.writable())
        return;
    s.dirty = true;
    qint64 delay = saveDelayMs_;
    if (!urgent)
        delay = std::max<qint64>(saveDelayMs_, s.lastSaveMs + kSaveGapMs - nowMs());
    if (s.saveTimer && s.saveTimer->isActive()) {
        if (s.saveTimer->remainingTime() > delay && (urgent || !s.retryMs))  // (a failing write: only what is urgent hurries it)
            s.saveTimer->start(static_cast<int>(delay));
        return;
    }
    s.saveTimer = after(static_cast<int>(delay), [this, uid] { save(uid); }, this);
}

void ChannelBackupModule::saveAll()
{
    for (auto it = servers_.begin(); it != servers_.end(); ++it)
        save(it.key());
}

// ---- snapshots

ChannelBackupModule::Tab* ChannelBackupModule::activeTab(uint64 sch)
{
    auto it = tabs_.find(sch);
    return it != tabs_.end() && it->active ? &it.value() : nullptr;
}

uint64 ChannelBackupModule::activeTabFor(const QString& uid) const
{
    for (auto it = tabs_.cbegin(); it != tabs_.cend(); ++it)
        if (it->active && it->uid == uid)
            return it.key();
    return 0;
}

bool ChannelBackupModule::merge(Server& s, ChannelSnapshot fresh)
{
    const auto it = s.channels.constFind(fresh.id);
    if (it != s.channels.cend()) {
        fresh.perms = it->perms;
        fresh.permsKnown = it->permsKnown;
        if (fresh.description.isEmpty())
            fresh.description = it->description;  // TeamSpeak's cache may not hold it (any more)
        if (sameCopy(*it, fresh))
            return false;
    }
    s.channels.insert(fresh.id, fresh);
    return true;
}

void ChannelBackupModule::setDescription(Tab& t, uint64 channel, const QString& description)
{
    Server& s = server(t.uid);
    const auto it = s.channels.find(channel);
    if (it == s.channels.end() || it->description == description)
        return;
    it->description = description;
    saveSoon(t.uid);
}

void ChannelBackupModule::setPerms(Tab& t, uint64 channel, const QList<ChannelPerm>& perms)
{
    Server& s = server(t.uid);
    const auto it = s.channels.find(channel);
    if (it == s.channels.end() || (it->permsKnown && it->perms == perms))
        return;
    it->perms = perms;
    it->permsKnown = true;
    saveSoon(t.uid);
}

void ChannelBackupModule::dropRequests(Tab& t, uint64 channel)
{
    t.deadline.remove(channel);
    t.permAcc.remove(channel);
    for (auto r = t.requests.begin(); r != t.requests.end();)
        r = r->first == channel ? t.requests.erase(r) : std::next(r);
}

void ChannelBackupModule::settle(uint64 sch)
{
    if (!st().connected(sch))
        return;
    settled_.insert(sch);
    activate(sch);
}

void ChannelBackupModule::activate(uint64 sch)
{
    if (!st().connected(sch) || !isPrimaryTab(sch))
        return;
    const QString uid = st().serverUid(sch);
    if (uid.isEmpty())
        return;
    if (const uint64 other = activeTabFor(uid); other && other != sch)
        return;
    Tab& t = tabs_[sch];
    if (t.active)
        return;
    t.active = true;
    t.uid = uid;
    Server& s = server(uid);
    takeOver(uid, s);
    QHash<uint64, ChannelSnapshot> kept;
    bool changed = false;
    for (const ChannelInfo& c : st().channels(sch)) {
        changed = merge(s, st().snapshot(sch, c.id)) || changed;
        kept.insert(c.id, s.channels.value(c.id));
        t.queue.enqueue(c.id);  // descriptions and permissions may have changed while I was away
    }
    changed = changed || kept.size() != s.channels.size();
    s.channels = kept;  // channels deleted while I was away are not known: their copies go
    if (changed)
        saveSoon(uid);
    logInfo(QStringLiteral("backup"), QStringLiteral("Backing up %1 channels of %2").arg(kept.size()).arg(st().serverName(sch)));
    pump_.start();
}

void ChannelBackupModule::refreshTree(uint64 sch)
{
    Tab* t = activeTab(sch);
    if (!t || !st().connected(sch))
        return;
    Server& s = server(t->uid);
    bool changed = false;
    for (const ChannelInfo& c : st().channels(sch)) {
        if (!s.channels.contains(c.id))
            t->queue.enqueue(c.id);
        changed = merge(s, st().snapshot(sch, c.id)) || changed;
    }
    if (changed)
        saveSoon(t->uid);
    pump_.start();
}

void ChannelBackupModule::scheduleTreeRefresh(uint64 sch)
{
    Tab* t = activeTab(sch);
    if (!t)
        return;
    if (t->treeRefresh)
        t->treeRefresh->start(1000);
    else
        t->treeRefresh = after(1000, [this, sch] { refreshTree(sch); }, this);
}

int ChannelBackupModule::pendingBackups(uint64 sch) const
{
    const auto it = tabs_.constFind(sch);
    return it == tabs_.cend() ? 0 : static_cast<int>(it->queue.needed().size());
}

void ChannelBackupModule::pump()
{
    const qint64 now = nowMs();
    bool busy = false;
    for (auto it = tabs_.begin(); it != tabs_.end(); ++it) {
        const uint64 sch = it.key();
        Tab& t = it.value();
        if (!t.active)
            continue;
        QList<uint64> late;
        for (auto d = t.deadline.cbegin(); d != t.deadline.cend(); ++d)
            if (d.value() <= now)
                late << d.key();
        for (uint64 c : std::as_const(late)) {
            dropRequests(t, c);
            t.queue.unanswered(c);
            if (const uint64 asker = t.notifyWhenDone.take(c))
                tellAsker(asker, i18n("Channel %1 could not be backed up: the server did not answer.").arg(server(t.uid).channels.value(c).name));
        }
        if (now >= t.pauseUntil && st().connected(sch)) {
            while (const auto c = t.queue.next(now)) {
                const QByteArray drc = api().createReturnCode();
                if (api().requestChannelDescription(sch, *c, drc) == ERROR_ok)
                    t.requests.insert(drc, {*c, Req::Description});
                if (!t.permsDenied) {
                    const QByteArray prc = api().createReturnCode();
                    if (api().requestChannelPermList(sch, *c, prc) == ERROR_ok)
                        t.requests.insert(prc, {*c, Req::Perms});
                }
                t.deadline.insert(*c, now + answerTimeoutMs_);
            }
        }
        busy = busy || !t.queue.idle();
    }
    if (!busy)
        pump_.stop();
}

// Says how "Backup This Channel Now" went, on the tab where it was clicked.
void ChannelBackupModule::tellAsker(uint64 asker, const QString& text)
{
    if (st().connected(asker))
        printToTab(asker, text);
}

void ChannelBackupModule::finishChannel(Tab& t, uint64 channel)
{
    t.deadline.remove(channel);
    t.queue.done(channel);
    if (const uint64 asker = t.notifyWhenDone.take(channel)) {
        const ChannelSnapshot s = server(t.uid).channels.value(channel);
        tellAsker(asker, s.permsKnown && !t.permsDenied ? (s.perms.size() == 1 ? i18n("Channel %1 was backed up (%2 permission).") : i18n("Channel %1 was backed up (%2 permissions)."))
                                            .arg(s.name, QString::number(s.perms.size()))
                                      : i18n("Channel %1 was backed up without its permissions (not allowed to read them).").arg(s.name));
    }
}

void ChannelBackupModule::onServerError(const ServerErrorEvent& ev)
{
    if (recreator_ && recreator_->sch() == ev.sch)
        recreator_->onServerError(ev);
    Tab* t = activeTab(ev.sch);
    if (!t)
        return;
    const QByteArray rc = ev.returnCode.toUtf8();
    const auto it = t->requests.find(rc);
    if (it == t->requests.end())
        return;
    const auto [channel, kind] = it.value();
    t->requests.erase(it);
    if (ev.error == ERROR_client_is_flooding) {
        // the rate itself may be too high for this server: pause, then continue at half the rate
        if (nowMs() >= t->pauseUntil) {
            t->queue.slowDown();
            logInfo(QStringLiteral("backup"), QStringLiteral("Flood protection of %1: backup paused, now %2 channel(s)/s").arg(st().serverName(ev.sch), QString::number(t->queue.perSecond())));
        }
        t->pauseUntil = nowMs() + kFloodPauseMs;
        dropRequests(*t, channel);
        t->queue.askAgain(channel);
        return;
    }
    if (kind == Req::Description) {
        if (ev.error == ERROR_ok) {
            char* raw = nullptr;
            QString d;
            if (ts3().getChannelVariableAsString(ev.sch, channel, CHANNEL_DESCRIPTION, &raw) == ERROR_ok && raw) {
                d = QString::fromUtf8(raw);
                ts3().freeMemory(raw);
            }
            setDescription(*t, channel, d);  // asked for it: an empty one is really empty
        } else {
            const QString name = server(t->uid).channels.value(channel).name;
            if (!t->descriptionDenied)  // (logged once)
                logInfo(QStringLiteral("backup"), QStringLiteral("The description of %1 on %2 cannot be read: %3").arg(name, st().serverName(ev.sch), ev.message));
            t->descriptionDenied = t->descriptionDenied || isPermissionError(ev.error, ev.failedPermissionId);
            if (const uint64 asker = t->notifyWhenDone.value(channel))
                tellAsker(asker, i18n("Could not read the description of %1: %2").arg(name, ev.message));
        }
        if (t->permsDenied && !t->permAcc.contains(channel))
            finishChannel(*t, channel);
        return;
    }
    // permission list
    if (ev.error == ERROR_ok)
        return;  // the list itself ends with onChannelPermListFinished
    t->permAcc.remove(channel);
    if (ev.error == ERROR_database_empty_result) {
        setPerms(*t, channel, {});
    } else if (isPermissionError(ev.error, ev.failedPermissionId) && !t->permsDenied) {
        t->permsDenied = true;  // not allowed to read channel permissions here: not asked until the next refresh
        logInfo(QStringLiteral("backup"), QStringLiteral("Channel permissions cannot be read on %1 (%2); backing up without them").arg(st().serverName(ev.sch), ev.message));
    }
    finishChannel(*t, channel);
}

void ChannelBackupModule::onChannelPerm(uint64 sch, uint64 channel, unsigned permId, int value, bool negated, bool skip)
{
    if (Tab* t = activeTab(sch))
        t->permAcc[channel].insert(permId, {permId, value, negated, skip});
}

void ChannelBackupModule::onChannelPermListFinished(uint64 sch, uint64 channel)
{
    Tab* t = activeTab(sch);
    if (!t)
        return;
    setPerms(*t, channel, t->permAcc.take(channel).values());
    for (auto r = t->requests.begin(); r != t->requests.end();)
        r = (r->first == channel && r->second == Req::Perms) ? t->requests.erase(r) : std::next(r);
    finishChannel(*t, channel);
}

void ChannelBackupModule::onChannelDescription(uint64 sch, uint64 channel, const QString& description)
{
    if (Tab* t = activeTab(sch); t && !description.isEmpty())
        setDescription(*t, channel, description);
}

void ChannelBackupModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        if (const auto it = tabs_.find(sch); it != tabs_.end()) {
            const QString uid = it->uid;
            tabs_.erase(it);
            save(uid);
        }
        // Another of my tabs on that server takes over, also when this one closed before it began (the others left it to
        // this one). activate() ignores tabs whose server is taken care of. At once: a channel deleted meanwhile would be
        // lost; and again a moment later, in case this tab still counted as connected.
        settled_.remove(sch);
        for (const uint64 other : std::as_const(settled_))
            for (const int ms : {0, 500})
                after(ms, [this, other] { activate(other); }, this);
        return;
    }
    if (status == STATUS_CONNECTION_ESTABLISHED && !prot::isForeignTab(sch))
        after(1500, [this, sch] { settle(sch); }, this);  // the channel list is complete by then
}

void ChannelBackupModule::onClientMove(const ClientMoveEvent& ev)
{
    if (ev.kind == ClientMoveEvent::Subscription || !ev.oldChannel || ev.newChannel == ev.oldChannel)
        return;
    Tab* t = activeTab(ev.sch);
    if (!t)
        return;
    const QString uid = st().uid(ev.sch, ev.clientId);  // (every move on the server: not the whole client)
    if (uid.isEmpty() || st().isQuery(ev.sch, ev.clientId))
        return;
    QList<Leave>& l = t->leaves[ev.oldChannel];
    const qint64 now = nowMs();
    while (!l.isEmpty() && l.first().at < now - kLeaveWindowMs)
        l.removeFirst();
    l.append({uid, now});
}

void ChannelBackupModule::onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker)
{
    if (recreator_)
        recreator_->onChannelCreated(sch, channel, parent, invoker);
    Tab* t = activeTab(sch);
    if (!t)
        return;
    if (merge(server(t->uid), st().snapshot(sch, channel)))
        saveSoon(t->uid);
    t->queue.enqueue(channel);
    scheduleTreeRefresh(sch);  // the sibling below it now has a new order
    pump_.start();
}

void ChannelBackupModule::onChannelEdited(uint64 sch, uint64 channel)
{
    Tab* t = activeTab(sch);
    if (!t)
        return;
    if (merge(server(t->uid), st().snapshot(sch, channel)))
        saveSoon(t->uid);
    t->queue.enqueue(channel);  // the description may have changed
    pump_.start();
}

void ChannelBackupModule::onChannelMoved(uint64 sch, uint64, uint64) { scheduleTreeRefresh(sch); }

void ChannelBackupModule::onChannelDeleted(uint64 sch, uint64 channel, anyID invoker, const QString& invokerName)
{
    Tab* t = activeTab(sch);
    if (!t)
        return;
    const QString uid = t->uid;
    Server& s = server(uid);
    if (!s.channels.contains(channel))
        return;  // deleted together with its parent: already kept
    const ChannelSnapshot top = s.channels.value(channel);
    // a deleted channel is not asked about any more (its answers would be errors such as "invalid channel id")
    const auto forget = [t](uint64 id) {
        t->queue.remove(id);
        t->notifyWhenDone.remove(id);
        t->leaves.remove(id);
        dropRequests(*t, id);
    };
    // a temporary channel the server removed because it was empty: nothing to keep
    if (invoker == 0 && !top.permanent && !top.semiPermanent) {
        s.channels.remove(channel);
        forget(channel);
        saveSoon(uid);
        return;
    }
    const auto path = [&s](uint64 id) {
        QStringList parts;
        for (int guard = 0; id && guard < 64; ++guard) {
            const auto it = s.channels.constFind(id);
            if (it == s.channels.cend())
                break;
            parts.prepend(it->name);
            id = it->parent;
        }
        return parts.join(QStringLiteral(" / "));
    };
    // the channel and its sub-channels (as far as the copy knows them)
    QList<uint64> gone{channel};
    for (int i = 0; i < gone.size(); ++i)
        for (const ChannelSnapshot& c : std::as_const(s.channels))
            if (c.parent == gone.at(i) && !gone.contains(c.id))
                gone.append(c.id);

    const qint64 now = nowMs();
    const auto inRun = [&s](uint64 id) {  // one of the channels the run deletes, or below one (announced before it)
        for (int guard = 0; id && guard < 64; ++guard, id = s.channels.value(id).parent)
            if (s.batchChannels.contains(id))
                return true;
        return false;
    };
    QString batch;
    if (!s.currentBatch.isEmpty() && now < s.batchUntilMs && inRun(channel) && prot::myConnections().isMyClient(sch, invoker)) {
        batch = s.currentBatch;
        s.lastBatch = batch;
    }
    const QDateTime when = QDateTime::currentDateTime();
    QList<ChannelSnapshot> moved;
    // who TeamSpeak still shows inside: one cheap read per client (Delete All Channels comes here for every channel)
    QHash<uint64, QStringList> inside;
    anyID* ids = nullptr;
    if (ts3().getClientList(sch, &ids) == ERROR_ok && ids) {
        for (anyID* p = ids; *p; ++p) {
            const uint64 in = st().channelOf(sch, *p);
            if (!gone.contains(in) || st().isQuery(sch, *p))
                continue;
            if (const QString u = st().uid(sch, *p); !u.isEmpty())
                inside[in] << u;
        }
        ts3().freeMemory(ids);
    }
    for (uint64 id : gone) {
        ChannelSnapshot c = s.channels.value(id);
        c.path = path(id);
        c.deletedAt = when;
        c.deletedBy = invokerName.isEmpty() ? I18N_NOOP("the server") : invokerName;  // stored in English
        c.batch = batch;
        QSet<QString> occupants;
        for (const Leave& l : t->leaves.value(id))
            if (l.at >= now - kLeaveWindowMs)
                occupants.insert(l.uid);
        for (const QString& u : inside.value(id))
            occupants.insert(u);
        c.occupants = occupants.values();
        c.occupants.sort();
        moved.append(c);
    }
    for (uint64 id : gone) {
        s.channels.remove(id);
        forget(id);
    }
    s.deleted += moved;
    trimDeleted(s.deleted, kMaxDeleted, s.lastBatch);  // the last Delete All run stays complete
    saveSoon(uid, true);
    emit Hub::instance().channelBackupChanged(uid);
    logInfo(QStringLiteral("backup"), QStringLiteral("Kept a copy of deleted channel %1 (+%2 sub-channels)%3").arg(top.name, QString::number(gone.size() - 1), batch.isEmpty() ? QString() : QStringLiteral(" [Delete All]")));
    if (!batch.isEmpty())
        return;  // Delete All Channels says it once
    // TeamSpeak announces a sub-channel's deletion before its parent's: one chat line for what goes at once.
    Note& note = notes_[sch];
    for (const ChannelSnapshot& c : std::as_const(moved))
        note.names.prepend(c.name);
    note.by = invokerName.isEmpty() ? i18n("the server") : invokerName;
    if (!note.timer)
        note.timer = after(300, [this, sch] {
            const Note n = notes_.take(sch);
            if (n.names.isEmpty())
                return;
            const QString text = n.names.size() == 1 ? i18n("Channel %1 was deleted by %2. A copy was kept: DOA Plugin > Tools > Recreate Deleted Channels…")
                                                     : i18n("Channels %1 were deleted by %2. A copy was kept: DOA Plugin > Tools > Recreate Deleted Channels…");
            printToTab(sch, text.arg(n.names.join(QStringLiteral(", ")), n.by));
        }, this);
}

// ---- deleted list, recreate

QList<ChannelSnapshot> ChannelBackupModule::deleted(const QString& serverUid)
{
    Server& s = server(serverUid);
    takeOver(serverUid, s);
    return s.deleted;
}

void ChannelBackupModule::removeDeleted(const QString& serverUid, const QStringList& keys)
{
    Server& s = server(serverUid);
    const int before = s.deleted.size();
    for (int i = s.deleted.size() - 1; i >= 0; --i)
        if (keys.contains(key(s.deleted.at(i))))
            s.removed.insert(s.deleted.takeAt(i).id);
    if (s.deleted.size() == before)
        return;
    forgetEmptyBatch(s.deleted, s.lastBatch);
    saveSoon(serverUid, true);
    emit Hub::instance().channelBackupChanged(serverUid);
}

bool ChannelBackupModule::recreating() const { return recreatePending_ || !recreator_.isNull(); }

bool ChannelBackupModule::recreate(uint64 sch, const QStringList& keys, bool moveOccupantsBack)
{
    if (recreating()) {
        printToTab(sch, i18n("Channels are being recreated already; wait until it finishes."));
        return false;
    }
    if (!st().connected(sch) || keys.isEmpty() || mass::refuseWhileBusy(sch))
        return false;
    const auto place = std::make_shared<mass::Reservation>(sch, QString());  // no mass action runs into it
    recreatePending_ = true;  // set now: a second request during the password prompts must not start a second run
    const QString uid = st().serverUid(sch);
    // Queued: never open dialogs (passwords) inside a TeamSpeak callback.
    after(0, [this, sch, uid, keys, moveOccupantsBack, place] {
        emit Hub::instance().channelBackupChanged(uid);  // an open window shows that a run started
        // whatever way this ends, an open window must not stay on "Recreating…"
        struct Preparing {
            ChannelBackupModule* m;
            QString uid;
            ~Preparing()
            {
                m->recreatePending_ = false;
                emit Hub::instance().channelBackupChanged(uid);
            }
        } preparing{this, uid};
        if (recreator_ || !mass::onServer(sch, uid))
            return;
        const QList<ChannelSnapshot> all = server(uid).deleted;
        QSet<uint64> existing;
        for (const ChannelInfo& c : st().channels(sch))
            existing.insert(c.id);
        QList<int> picked;
        for (int i = 0; i < all.size(); ++i)
            if (keys.contains(key(all.at(i))))
                picked << i;
        const QList<int> rows = expandSelection(all, picked, existing);
        // one entry per old channel id (the newest), in creation order
        QHash<uint64, int> byId;
        for (int i : rows)
            if (!byId.contains(all.at(i).id) || all.at(byId.value(all.at(i).id)).deletedAt < all.at(i).deletedAt)
                byId.insert(all.at(i).id, i);
        QList<ChannelSnapshot> chosen;
        // the newest first: of two that stood below the same channel, the one deleted first stood above the other
        for (auto i = rows.crbegin(); i != rows.crend(); ++i)
            if (byId.value(all.at(*i).id) == *i)
                chosen << all.at(*i);
        // where the channels were: a gone predecessor or parent is looked up here (the newest entry of an id wins)
        RecreateContext context;
        for (const ChannelSnapshot& c : all)
            context.known.insert(c.id, {c.parent, c.order});
        for (const auto& [from, to] : std::as_const(server(uid).recreatedIds))
            context.newIds.insert(from, to);
        const QList<uint64> order = recreationOrder(chosen, existing, context.known);
        QList<ChannelRecreator::Item> items;
        QSet<uint64> temporary;  // they become semi-permanent
        QHash<uint64, QString> passwords;  // by old id: moving the occupants back needs them too
        for (uint64 id : order) {
            const int i = byId.value(id);
            ChannelRecreator::Item item{forRecreation(all.at(i)), key(all.at(i)), QString()};
            if (!all.at(i).permanent && !all.at(i).semiPermanent)
                temporary.insert(id);
            if (item.s.password) {
                const std::optional<QString> pw = askPassword(mainWindowWidget(), item.s.name,
                                                              i18n("Channel \"%1\" had a password (TeamSpeak does not give it to plugins).\n"
                                                                             "Enter the password for the recreated channel; leave it empty or cancel to create it without one:"));
                if (stopping_ || !mass::onServer(sch, uid))
                    return;  // disconnected, or the tab is on another server now: never create these channels there
                if (place->cancelled()) {  // "Cancel Running Action" (its hotkey works while the question is open)
                    printToTab(sch, i18n("Cancelled."));
                    return;
                }
                item.password = pw.value_or(QString());
                passwords.insert(id, item.password);
            }
            items << item;
        }
        if (items.isEmpty()) {
            printToTab(sch, i18n("Nothing to recreate."));
            return;
        }
        printToTab(sch, (items.size() == 1 ? i18n("Recreating %1 channel…") : i18n("Recreating %1 channels…")).arg(items.size()));
        auto* r = new ChannelRecreator(sch, uid, items, context, [this, sch, uid, moveOccupantsBack, temporary, passwords, place](const ChannelRecreator::Result& res) {
            // the run is over (the recreator deletes itself later): windows refreshed below must not show it running
            recreator_.clear();
            Server& srv = server(uid);
            rememberRecreated(srv.recreatedIds, res.oldToNew, kMaxRecreatedIds);  // a later run finds parents and siblings by it
            recreationDone(uid, res.recreatedKeys, res.oldToNew.values());
            // summary
            const int made = res.recreatedKeys.size();
            QString text = res.withoutPassword ? (made == 1 ? i18n("Recreated %1 channel (%2 without its password).")
                                                            : i18n("Recreated %1 channels (%2 without their password)."))
                                                     .arg(made)
                                                     .arg(res.withoutPassword)
                                               : (made == 1 ? i18n("Recreated %1 channel.") : i18n("Recreated %1 channels.")).arg(made);
            const auto add = [&text](const QString& sentence) { text += QLatin1Char(' ') + sentence; };
            if (!res.failures.isEmpty())
                add(i18n("Could not recreate: %1.").arg(res.failures.join(QStringLiteral(", "))));
            if (res.permFailures)
                add((res.permFailures == 1 ? i18n("%1 permission could not be restored.") : i18n("%1 permissions could not be restored."))
                        .arg(res.permFailures));
            if (res.noPerms)
                add((res.noPerms == 1 ? i18n("%1 channel had no saved permissions (default permissions).")
                                      : i18n("%1 channels had no saved permissions (default permissions)."))
                        .arg(res.noPerms));
            if (!res.topLevel.isEmpty())
                add(i18n("Created at the top level (parent gone): %1.").arg(res.topLevel.join(QStringLiteral(", "))));
            QStringList madeSemi;
            for (const ChannelSnapshot& c : res.recreated)
                if (temporary.contains(c.id))
                    madeSemi << c.name;
            if (!madeSemi.isEmpty())
                add(i18n("Created as semi-permanent (they were temporary): %1.").arg(madeSemi.join(QStringLiteral(", "))));
            if (stopping_)
                logInfo(QStringLiteral("backup"), QStringLiteral("Stopped: %1 channels recreated, %2 not").arg(made).arg(res.failures.size()));
            else
                printToTab(sch, text);
            if (Plugin::instance().ready())  // (no settings in unit tests)
                remapRules(uid, res.oldToNew);
            if (moveOccupantsBack && !stopping_ && !place->cancelled() && mass::onServer(sch, uid)) {
                QList<ActionStep> steps;
                const QList<ClientInfo> clients = st().clients(sch);
                for (const ChannelSnapshot& c : res.recreated) {
                    const uint64 target = res.oldToNew.value(c.id);
                    const QString password = passwords.value(c.id);
                    for (const QString& occupant : c.occupants)
                        for (const ClientInfo& ci : clients)
                            if (ci.uid == occupant && !ci.isQuery && ci.channel != target) {
                                const anyID id = ci.id;
                                steps.append({ci.nickname, [sch, id, target, occupant, password](const QByteArray& rc) {
                                                  if (!mass::stillSameClient(sch, id, occupant))
                                                      return kStepSkipped;
                                                  return api().move(sch, id, target, password, rc);
                                              }});
                            }
                }
                place->release();
                if (!steps.isEmpty())
                    mass::runSteps(sch, i18n("Move Previous Occupants Back"), steps, 0);
            }
        }, this);
        if (Plugin::instance().ready()) {  // (no settings in unit tests)
            const GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
            r->setRequestGapMs(g.floodProtection ? g.floodIntervalMs : 0);
        }
        connect(&Hub::instance(), &Hub::cancelRequested, r, &ChannelRecreator::cancel);
        recreator_ = r;
        recreatePending_ = false;  // recreator_ says it from here: start() may end the run at once (everything refused)
        r->start();
    }, this);
    return true;
}

void ChannelBackupModule::recreationDone(const QString& uid, const QStringList& recreatedKeys, const QList<uint64>& newIds)
{
    Server& s = server(uid);
    for (int i = s.deleted.size() - 1; i >= 0; --i)
        if (recreatedKeys.contains(key(s.deleted.at(i))))
            s.deleted.removeAt(i);
    forgetEmptyBatch(s.deleted, s.lastBatch);
    saveSoon(uid, true);
    emit Hub::instance().channelBackupChanged(uid);
    // copy the new channels again now that their permissions are set (the tab that keeps the copy; the run may have used another)
    if (Tab* t = activeTab(activeTabFor(uid))) {
        for (uint64 id : newIds)
            t->queue.enqueue(id);
        pump_.start();
    }
}

// Every place that stores a channel id: Anti Channel Join and Channel Notifier (rules by channel, and the target of "Move
// to chosen channel"), Anti Move's allowed channels, the AFK channel; then the same on the open settings pages.
void ChannelBackupModule::remapRules(const QString& uid, const QHash<uint64, uint64>& oldToNew)
{
    if (oldToNew.isEmpty())
        return;
    bool changed = false;
    for (const QString& section : {QStringLiteral("antiChannelJoin"), QStringLiteral("notifier")}) {
        QJsonObject o = prot::serverSection(uid, section);
        const QJsonObject rules = o.value(QStringLiteral("rules")).toObject();
        const QJsonObject remapped = remapChannelIds(rules, oldToNew);
        if (remapped != rules) {
            o[QStringLiteral("rules")] = remapped;
            prot::saveServerSection(uid, section, o, false);
            changed = true;
        }
    }
    QJsonObject am = prot::serverSection(uid, QStringLiteral("antiMove"));
    const QJsonArray allowed = am.value(QStringLiteral("allowedChannels")).toArray();
    const QJsonArray remapped = remapIdArray(allowed, oldToNew);
    if (remapped != allowed) {
        am[QStringLiteral("allowedChannels")] = remapped;
        prot::saveServerSection(uid, QStringLiteral("antiMove"), am, false);
        changed = true;
    }
    changed = AwayModule::remapAfkChannel(uid, oldToNew) || changed;
    // an open page holds the ids it read (its OK would write the old ones back), and edits nobody has stored yet
    SettingsWindow::channelsRecreated(uid, oldToNew);
    if (changed) {
        logInfo(QStringLiteral("backup"), QStringLiteral("Protection rules now use the recreated channels' new ids"));
        if (!stopping_)  // (the others have stopped already: nothing is to be set up again)
            emit Hub::instance().protectionSettingsChanged();
    }
}

void ChannelBackupModule::undoDeleteAll(uint64 sch)
{
    if (!st().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    if (mass::refuseWhileBusy(sch))
        return;
    const QString uid = st().serverUid(sch);
    Server& s = server(uid);
    takeOver(uid, s);
    QStringList keys;
    if (!s.lastBatch.isEmpty())
        for (const ChannelSnapshot& c : std::as_const(s.deleted))
            if (c.batch == s.lastBatch)
                keys << key(c);
    if (keys.isEmpty()) {
        printToTab(sch, i18n("Nothing to undo: no Delete All Channels run was recorded on this server."));
        return;
    }
    int people = 0;
    QDateTime when;
    for (const ChannelSnapshot& c : std::as_const(s.deleted))
        if (c.batch == s.lastBatch) {
            people += c.occupants.size();
            when = c.deletedAt;
        }
    const int channels = keys.size();
    // asked from the event loop: the menu click is a TeamSpeak callback
    after(0, [this, sch, uid, keys, channels, people, when] {
        QString text = (channels == 1 ? i18n("Recreate the %1 channel deleted by Delete All Channels on %2?")
                                      : i18n("Recreate the %1 channels deleted by Delete All Channels on %2?"))
                           .arg(QString::number(channels), when.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
        if (people)
            text += QStringLiteral("\n\n") + (people == 1 ? i18n("%1 client who was inside will be moved back if they are online.")
                                                          : i18n("%1 clients who were inside will be moved back if they are online."))
                                                 .arg(people);
        if (askYesNo(mainWindowWidget(), text, true) && mass::onServer(sch, uid))
            recreate(sch, keys, true);
    }, this);
}

QString ChannelBackupModule::incompleteText(uint64 tab)
{
    Tab* t = activeTab(tab);
    if (!t)
        return i18n("The channel backup of this server is not running: channels deleted now could not be recreated.");
    const Server& s = server(t->uid);
    // never read completely, maybe because I may not / read before (an earlier connection, before a change, or before I
    // lost the permission)
    int missing = 0, old = 0;
    const QSet<uint64>& needed = t->queue.needed();
    for (const ChannelSnapshot& c : s.channels)
        if (!c.permsKnown)
            ++missing;
        else if (t->permsDenied || t->descriptionDenied || needed.contains(c.id))
            ++old;
    for (uint64 id : needed)
        if (!s.channels.contains(id))
            ++missing;
    QStringList parts;
    if (missing)
        parts << (missing == 1 ? i18n("The channel backup is not complete: %1 channel would be kept with some settings or permissions missing.")
                               : i18n("The channel backup is not complete: %1 channels would be kept with some settings or permissions missing."))
                     .arg(missing);
    if (old)
        parts << (old == 1 ? i18n("%1 channel could not be read again since you connected or since a change: the copy may miss the latest changes.")
                           : i18n("%1 channels could not be read again since you connected or since a change: the copy may miss the latest changes."))
                     .arg(old);
    return parts.join(QStringLiteral("\n\n"));
}

void ChannelBackupModule::beforeDeleteAll(uint64 sch, const QList<uint64>& channels, DeleteAll fn)
{
    activate(sch);
    const QString uid = st().serverUid(sch);
    const uint64 tab = activeTabFor(uid);
    const auto start = [this, sch, uid, channels, fn](bool complete) {
        const QString batch = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
        const auto over = [self = QPointer<ChannelBackupModule>(this), uid, batch] {
            if (!self || self->stopping_)
                return;
            if (Server& s = self->server(uid); s.currentBatch == batch)
                s.batchUntilMs = nowMs() + self->batchWindowMs_;
        };
        if (!fn(over))
            return;  // it did not start: channels deleted by hand in the next moments are not part of a run
        Server& s = server(uid);  // (the deletions are announced later, from the event loop)
        s.currentBatch = batch;
        s.batchChannels = QSet<uint64>(channels.cbegin(), channels.cend());
        s.batchUntilMs = std::numeric_limits<qint64>::max();
        if (complete)
            printToTab(sch, i18n("A copy of every channel is kept: Mass Actions > Undo Delete All Channels recreates them."));
    };
    const auto cancelledNote = [sch] { printToTab(sch, i18n("Delete All Channels was cancelled; nothing was deleted.")); };
    // (called from a menu click or a timer, never inside a TeamSpeak callback: a dialog may open here)
    const auto ask = [this, sch, uid, start, cancelledNote](uint64 keeper) {
        if (askYesNo(mainWindowWidget(), incompleteText(keeper) + QStringLiteral("\n\n") + i18n("Delete all channels anyway?")) && mass::onServer(sch, uid))
            start(false);
        else
            cancelledNote();
    };
    // nothing to wait for: asks when permissions could not be read
    const auto proceed = [this, start, ask](uint64 keeper) { incompleteText(keeper).isEmpty() ? start(true) : ask(keeper); };
    if (!tab) {
        ask(0);
        return;
    }
    if (pendingBackups(tab) == 0) {
        proceed(tab);
        return;
    }
    activeTab(tab)->queue.retryNeeded();  // also the ones that did not answer before
    pump_.start();
    const int left = pendingBackups(tab);
    printToTab(sch, (left == 1 ? i18n("Waiting for the channel backup to finish before deleting (%1 channel left)… Mass Actions > Cancel Running Action stops it.")
                               : i18n("Waiting for the channel backup to finish before deleting (%1 channels left)… Mass Actions > Cancel Running Action stops it."))
                        .arg(left));
    const qint64 deadline = nowMs() + deleteAllWaitMs_;
    auto cancelled = std::make_shared<bool>(false);
    // Owns the poll timer and the cancel connection; deleted when the wait is over, and what the poll captured goes with it.
    // The timer is not the module's own: a module CrashGuard disables must still end the wait.
    auto* wait = new QObject(this);
    deleteAllWait_ = wait;
    connect(&Hub::instance(), &Hub::cancelRequested, wait, [cancelled] { *cancelled = true; });
    auto* poll = new QTimer(wait);
    poll->setInterval(500);
    const auto step = [this, sch, uid, deadline, proceed, cancelled, poll, ask, cancelledNote] {  // true: the wait is over
        // the tab that keeps the copy may have been closed meanwhile: another one of mine takes over, with its own pass
        const uint64 keeper = activeTabFor(uid);
        // (the channel ids to delete belong to this server: the tab may have reconnected elsewhere)
        const bool stop = *cancelled || !mass::onServer(sch, uid) || !enabled();
        const GateStep gate = deleteAllGate(keeper ? pendingBackups(keeper) : 1, nowMs(), deadline, stop);
        if (gate == GateStep::Wait)
            return false;
        poll->stop();  // (the question runs an event loop of its own)
        if (gate == GateStep::Proceed)
            proceed(keeper);
        else if (gate == GateStep::Ask)
            ask(keeper);
        else
            cancelledNote();
        return true;
    };
    connect(poll, &QTimer::timeout, wait, [step, wait = QPointer<QObject>(wait)] {
        bool over = true;  // also after an error
        CrashGuard::run(nullptr, "wait for the channel backup", [&] { over = step(); });
        if (over && wait)
            wait->deleteLater();
    });
    poll->start();
}

void ChannelBackupModule::backupNow(uint64 sch, uint64 channel)
{
    if (!st().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    activate(sch);
    const uint64 tab = activeTabFor(st().serverUid(sch));
    Tab* t = activeTab(tab);
    if (!t) {
        printToTab(sch, i18n("Channel backup is not running on this tab."));
        return;
    }
    if (!prot::channelExists(tab, channel)) {  // deleted between the right click and the menu click
        printToTab(sch, i18n("That channel does not exist any more."));
        return;
    }
    if (merge(server(t->uid), st().snapshot(tab, channel)))
        saveSoon(t->uid);
    t->notifyWhenDone.insert(channel, sch);
    t->queue.enqueueFirst(channel);
    pump_.start();
}

}  // namespace doa
