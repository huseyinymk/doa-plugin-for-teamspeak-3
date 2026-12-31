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
#include "core/settings_store.h"

#include "core/logger.h"
#include "core/plugin.h"
#include "logic/i18n.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace doa {

namespace {
// What tells the entries of a list apart: people have a uid and themes an id, anything else is its own value.
QJsonValue entryId(const QJsonValue& v)
{
    const QJsonObject o = v.toObject();
    return o.contains(QStringLiteral("uid")) ? o.value(QStringLiteral("uid")) : o.contains(QStringLiteral("id")) ? o.value(QStringLiteral("id")) : v;
}

QJsonValue entryLike(const QJsonArray& list, const QJsonValue& v)  // undefined: none
{
    const auto it = std::find_if(list.begin(), list.end(), [id = entryId(v)](const QJsonValue& e) { return entryId(e) == id; });
    return it == list.end() ? QJsonValue(QJsonValue::Undefined) : QJsonValue(*it);
}

// What this process changed (`known` -> `mine`), put into what another one wrote meanwhile (`disk`).
QJsonValue merged(const QJsonValue& known, const QJsonValue& mine, const QJsonValue& disk)
{
    if (mine == known)
        return disk;
    if (disk == known)
        return mine;
    if (mine.isObject() && disk.isObject() && !mine.toObject().contains(QStringLiteral("password"))) {  // (a login is one value)
        const QJsonObject k = known.toObject(), m = mine.toObject();
        QJsonObject out = disk.toObject();
        for (const QString& key : k.keys() + m.keys())
            if (const QJsonValue v = merged(k.value(key), m.value(key), disk.toObject().value(key)); v.isUndefined())
                out.remove(key);
            else
                out[key] = v;
        return out;
    }
    if (mine.isArray() && disk.isArray()) {
        const QJsonArray k = known.toArray(), m = mine.toArray(), d = disk.toArray();
        QJsonArray out;
        const auto add = [&](const QJsonValue& v) {
            if (const QJsonValue now = merged(entryLike(k, v), entryLike(m, v), entryLike(d, v)); !now.isUndefined())
                out.append(now);
        };
        for (const QJsonValue& v : d)
            add(v);
        for (const QJsonValue& v : m)
            if (entryLike(d, v).isUndefined())
                add(v);
        return out;
    }
    return mine;
}
}  // namespace

SettingsStore::SettingsStore(QString dir) : dir_(std::move(dir))
{
    QDir().mkpath(dir_);
    global_ = loadFile(QDir(dir_).filePath(QStringLiteral("global.json")));
    globalRead_ = told_.isEmpty();
}

QString SettingsStore::serverFileName(const QString& serverUid)
{
    return QString::fromLatin1(serverUid.toUtf8().toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals)) + QStringLiteral(".json");
}

QString SettingsStore::serverPath(const QString& serverUid) const
{
    return QDir(dir_).filePath(QStringLiteral("servers/") + serverFileName(serverUid));
}

void SettingsStore::tell(const QString& what, std::function<QString()> text) const
{
    if (told_.contains(what))
        return;
    told_.insert(what);
    // (not during TeamSpeak's start or one of its callbacks; the language is set after global.json was read)
    after(0, [text = std::move(text)] { printToTab(text()); });
}

QJsonObject SettingsStore::loadFile(const QString& path, bool settingsFile) const
{
    const FileStamp stamp = fileStamp(path);
    if (!QFileInfo::exists(path))
        return {};
    // it exists but cannot be read (or a corrupt one cannot be set aside): never write it this session, or everything in
    // it that is not changed now is lost
    const auto unreadable = [&](const QString& why) {
        if (settingsFile) {
            unreadable_.insert(path);
            logError(QStringLiteral("settings"), QStringLiteral("Cannot read %1 (%2): changes to it are not saved this session.").arg(path, why));
            tell(path, [path] {
                return i18n("%1 could not be read: DOA Plugin uses its default settings instead, and changes are not saved before TeamSpeak starts again.")
                    .arg(QDir::toNativeSeparators(path));
            });
        }
        return QJsonObject();
    };
    QByteArray data;
    if (QString why; !readWholeFile(path, &data, &why))
        return unreadable(why);
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        if (!settingsFile)
            return {};  // a backup that is not JSON: not ours to rename
        const QString kept = setAside(path);
        if (kept.isEmpty())
            return unreadable(QStringLiteral("corrupt: %1; it could not be renamed").arg(err.errorString()));
        logWarning(QStringLiteral("settings"), QStringLiteral("Corrupt settings file %1 (%2); kept as %3, using defaults.").arg(path, err.errorString(), kept));
        tell(path, [path, kept] {
            return i18n("%1 was damaged: DOA Plugin uses its default settings instead. The damaged file was kept as %2.")
                .arg(QDir::toNativeSeparators(path), QFileInfo(kept).fileName());
        });
        return {};
    }
    if (settingsFile)
        disk_[path] = {doc.object(), stamp};
    return doc.object();
}

bool SettingsStore::writeFile(const QString& path, const QJsonObject& obj) const
{
    QString why;
    if (writeWholeFile(path, QJsonDocument(obj).toJson(QJsonDocument::Indented), &why))
        return true;
    logError(QStringLiteral("settings"), QStringLiteral("Could not write %1: %2").arg(path, why));
    return false;
}

bool SettingsStore::saveFile(const QString& path, QJsonObject& obj)
{
    if (unreadable_.contains(path)) {
        logWarning(QStringLiteral("settings"), QStringLiteral("Not saving %1: it could not be read at start.").arg(path));
        return false;
    }
    Disk& known = disk_[path];
    bool ok = true;
    if (known.stamp != fileStamp(path) && QFileInfo::exists(path)) {
        QByteArray data;
        QString why;
        ok = readWholeFile(path, &data, &why);  // else: tried again by the next save
        if (!ok)
            logError(QStringLiteral("settings"), QStringLiteral("Could not read %1 again: %2").arg(path, why));
        if (const QJsonDocument doc = QJsonDocument::fromJson(data); doc.isObject()) {
            obj = merged(known.content, obj, doc.object()).toObject();
            known.content = doc.object();  // also when the write below fails: what is new in it is not my doing
        } else if (ok) {  // damaged meanwhile, maybe while it was edited by hand: kept
            const QString kept = setAside(path);
            ok = !kept.isEmpty();
            logWarning(QStringLiteral("settings"), ok ? QStringLiteral("Corrupt settings file %1 kept as %2 and written again.").arg(path, kept)
                                                      : QStringLiteral("Not saving %1: it is corrupt and could not be renamed.").arg(path));
            if (ok)
                tell(kept, [path, kept] {
                    return i18n("%1 was damaged while TeamSpeak was running, so it was written again. The damaged file was kept as %2.")
                        .arg(QDir::toNativeSeparators(path), QFileInfo(kept).fileName());
                });
        }
    }
    obj[QStringLiteral("schemaVersion")] = kSchemaVersion;
    const QString notSaved = QLatin1String("not saved: ") + path;
    if (!ok || !writeFile(path, obj)) {
        tell(notSaved, [path] {
            return i18n("%1 could not be saved (see the DOA Plugin log). It is tried again at the next change and when TeamSpeak closes.").arg(QDir::toNativeSeparators(path));
        });
        return false;
    }
    told_.remove(notSaved);  // the next failure is a new one
    known = {obj, fileStamp(path)};
    return true;
}

void SettingsStore::setGlobal(const QJsonObject& g)
{
    global_ = g;
    globalDirty_ = true;
}

QJsonObject SettingsStore::server(const QString& serverUid) const
{
    auto it = servers_.find(serverUid);
    if (it == servers_.end())
        it = servers_.insert(serverUid, loadFile(serverPath(serverUid)));
    return it.value();
}

void SettingsStore::setServer(const QString& serverUid, const QJsonObject& obj)
{
    server(serverUid);  // read the file first: save() must know what this changes in it
    servers_[serverUid] = obj;
    dirtyServers_.insert(serverUid);
}

bool SettingsStore::save()
{
    bool ok = true;
    // a file stays dirty until it was written: a failed write is tried again by the next save (and at shutdown)
    if (globalDirty_) {
        globalDirty_ = !saveFile(QDir(dir_).filePath(QStringLiteral("global.json")), global_);
        ok = !globalDirty_;
    }
    for (auto it = dirtyServers_.begin(); it != dirtyServers_.end();) {
        QJsonObject& obj = servers_[*it];
        obj[QStringLiteral("serverUid")] = *it;  // readable mapping file name -> server
        if (saveFile(serverPath(*it), obj)) {
            it = dirtyServers_.erase(it);
        } else {
            ok = false;
            ++it;
        }
    }
    return ok;
}

SettingsStore::BackupResult SettingsStore::backupTo(const QString& path) const
{
    const QString globalPath = QDir(dir_).filePath(QStringLiteral("global.json"));
    if (unreadable_.contains(globalPath)) {
        // what DOA has now are defaults: restoring a backup of them would reset every setting
        logError(QStringLiteral("settings"), QStringLiteral("No backup made: %1 could not be read when DOA Plugin started.").arg(globalPath));
        return BackupResult::NotRead;
    }
    // what is in the files (a second TeamSpeak process may have written them), and what could not be saved yet
    QJsonObject global = globalDirty_ ? QJsonObject() : loadFile(globalPath, false);
    if (global.isEmpty())
        global = global_;
    QJsonObject servers;
    const QDir sdir(QDir(dir_).filePath(QStringLiteral("servers")));
    for (const QString& name : sdir.entryList({QStringLiteral("*.json")}, QDir::Files)) {
        const QJsonObject obj = loadFile(sdir.filePath(name), false);
        const QString uid = obj.value(QStringLiteral("serverUid")).toString();
        if (!uid.isEmpty())
            servers[uid] = obj;
        else if (obj.isEmpty())
            logWarning(QStringLiteral("settings"), QStringLiteral("%1 could not be read: it is not in the backup.").arg(sdir.filePath(name)));
    }
    for (auto it = servers_.cbegin(); it != servers_.cend(); ++it) {
        const bool known = !it.value().isEmpty() && !unreadable_.contains(serverPath(it.key()));  // (else little more than defaults)
        if (known && (dirtyServers_.contains(it.key()) || !servers.contains(it.key())))
            servers[it.key()] = it.value();
    }
    const QJsonObject bundle{{QStringLiteral("schemaVersion"), kSchemaVersion}, {QStringLiteral("doaBackup"), true}, {QStringLiteral("global"), global}, {QStringLiteral("servers"), servers}};
    return writeFile(path, bundle) ? BackupResult::Saved : BackupResult::NotWritten;
}

SettingsStore::RestoreResult SettingsStore::restoreFrom(const QString& path)
{
    const QJsonObject bundle = loadFile(path, false);
    if (!bundle.value(QStringLiteral("doaBackup")).toBool())
        return RestoreResult::NotABackup;
    // nothing of what a second TeamSpeak process wrote meanwhile stays: the files count as known, so they are replaced
    const auto replaces = [this](const QString& file) { disk_[file].stamp = fileStamp(file); };
    setGlobal(bundle.value(QStringLiteral("global")).toObject());
    replaces(QDir(dir_).filePath(QStringLiteral("global.json")));
    const QJsonObject servers = bundle.value(QStringLiteral("servers")).toObject();
    for (auto it = servers.begin(); it != servers.end(); ++it) {
        setServer(it.key(), it.value().toObject());
        replaces(serverPath(it.key()));
    }
    return save() ? RestoreResult::Restored : RestoreResult::NotSaved;
}

}  // namespace doa
