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

#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QString>

#include <functional>

namespace doa {

// JSON settings: <dir>/global.json and <dir>/servers/<base64url(serverUid)>.json. Atomic writes.
class SettingsStore {
  public:
    explicit SettingsStore(QString dir);
    QString dir() const { return dir_; }  // the DOA data folder

    QJsonObject global() const { return global_; }
    void setGlobal(const QJsonObject& g);

    QJsonObject server(const QString& serverUid) const;
    void setServer(const QString& serverUid, const QJsonObject& obj);

    // Writes every changed file; true if all succeeded. When a second TeamSpeak process changed the file meanwhile, only
    // what this one changed is replaced in it (single keys, also inside sections, and single entries of lists).
    bool save();
    bool globalRead() const { return globalRead_; }  // false: these are the defaults, global.json could not be used

    static QString serverFileName(const QString& serverUid);

    enum class BackupResult { Saved, NotRead, NotWritten };  // NotRead: what DOA has are only the defaults
    BackupResult backupTo(const QString& path) const;        // single JSON bundle
    enum class RestoreResult { Restored, NotABackup, NotSaved };
    // Replaces the global settings and the settings of every server in the backup, then saves. A server that is not
    // in the backup (its settings were made after the backup) keeps its file: a restore never deletes settings the
    // backup knows nothing about.
    RestoreResult restoreFrom(const QString& path);

    static constexpr int kSchemaVersion = 1;

  private:
    // settingsFile: one of DOA's own files (an unreadable one is never written later, a corrupt one is set aside);
    // false for a backup being read or written (never changes what DOA saves)
    QJsonObject loadFile(const QString& path, bool settingsFile = true) const;
    bool writeFile(const QString& path, const QJsonObject& obj) const;
    bool saveFile(const QString& path, QJsonObject& obj);  // obj becomes what is in the file now
    void tell(const QString& what, std::function<QString()> text) const;  // in the chat, once for each `what`
    QString serverPath(const QString& serverUid) const;

    QString dir_;
    QJsonObject global_;
    bool globalDirty_ = false;
    mutable QHash<QString, QJsonObject> servers_;
    QSet<QString> dirtyServers_;
    mutable QSet<QString> unreadable_;  // existed but could not be read at load: never overwritten
    struct Disk {
        QJsonObject content;
        FileStamp stamp{-1, -1};
    };
    mutable QHash<QString, Disk> disk_;  // what the files held when they were last read or written here
    mutable QSet<QString> told_;
    bool globalRead_ = true;
};

}  // namespace doa
