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
#include "test_registry.h"

#include "core/plugin.h"
#include "core/settings_store.h"
#include "core/trusted_list.h"
#include "logic/friends/friend_list.h"
#include "logic/i18n.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <thread>

#include <windows.h>

class SettingsTests : public QObject {
    Q_OBJECT
  private slots:
    void serverFileNameIsBase64Url() { QCOMPARE(doa::SettingsStore::serverFileName("ab/c+d="), QString("YWIvYytkPQ.json")); }

    void saveAndReloadRoundTrip()
    {
        QTemporaryDir dir;
        {
            doa::SettingsStore s(dir.path());
            QJsonObject g = s.global();
            g["floodProtection"] = true;
            s.setGlobal(g);
            QJsonObject srv;
            srv["channelBanGroupId"] = 9;
            s.setServer("uid/1", srv);
            QVERIFY(s.save());
        }
        doa::SettingsStore s2(dir.path());
        QCOMPARE(s2.global()["floodProtection"].toBool(), true);
        QCOMPARE(s2.global()["schemaVersion"].toInt(), 1);
        QCOMPARE(s2.server("uid/1")["channelBanGroupId"].toInt(), 9);
        QVERIFY(s2.server("unknown").isEmpty());
    }

    void failedWriteStaysDirty()
    {
        // a write that fails (file locked by a virus scanner, sync tool...) is tried again by the next save
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        const QString path = QDir(dir.path()).filePath("global.json");
        QVERIFY(QDir().mkpath(path));  // a folder where the file goes: every write fails
        QJsonObject g = s.global();
        g["floodProtection"] = true;
        s.setGlobal(g);
        QVERIFY(!s.save());
        QVERIFY(QDir().rmdir(path));
        QVERIFY(s.save());
        QCOMPARE(doa::SettingsStore(dir.path()).global()["floodProtection"].toBool(), true);
    }

    void fileHeldForAMomentIsWritten()
    {
        // a virus scanner that reads the file DOA has just written keeps the next write from replacing it for an instant
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath("global.json");
        doa::SettingsStore s(dir.path());
        s.setGlobal({{"x", 1}});
        QVERIFY(s.save());
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        std::thread scanner([held] {
            Sleep(40);
            CloseHandle(held);
        });
        s.setGlobal({{"x", 2}});
        const bool saved = s.save();
        scanner.join();
        QVERIFY(saved);
        QCOMPARE(doa::SettingsStore(dir.path()).global()["x"].toInt(), 2);
    }

    void unreadableFileIsNeverOverwritten()
    {
        // global.json exists but cannot be read at start: DOA must not replace it with only this session's changes
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath("global.json");
        QVERIFY(QDir().mkpath(path));  // exists, cannot be opened as a file
        doa::SettingsStore s(dir.path());
        QVERIFY(QDir().rmdir(path));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"keep":1})");
        f.close();
        QJsonObject g = s.global();
        g["x"] = 1;
        s.setGlobal(g);
        QVERIFY(!s.save());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("keep"));
    }

    void corruptFileFallsBackToDefaultsAndKeepsBackup()
    {
        QTemporaryDir dir;
        QFile f(QDir(dir.path()).filePath("global.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ this is not json");
        f.close();
        doa::SettingsStore s(dir.path());
        QVERIFY(s.global().value("floodProtection").isUndefined());
        const QStringList kept = QDir(dir.path()).entryList({"global.json.corrupt-*"}, QDir::Files);
        QCOMPARE(kept.size(), 1);
    }

    void corruptFileThatCannotBeSetAsideStays()
    {
        // another program has the damaged file open: it cannot be renamed, so the next save must not replace it with the
        // defaults plus one change (what could be repaired in it by hand would be gone)
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath("global.json");
        const QByteArray damaged = "{ \"keep\": 1, \"cut off";
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(damaged);
        f.close();
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                  OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        doa::SettingsStore s(dir.path());
        CloseHandle(held);
        s.setGlobal({{"x", 1}});
        QVERIFY(!s.save());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), damaged);
    }

    void partlyReadFileIsNotCorrupt()
    {
        // another program holds a lock on the file's content: opening works, reading does not
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath("global.json");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"keep\":1}");
        f.close();
        HANDLE other = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(other != INVALID_HANDLE_VALUE);
        OVERLAPPED at{};
        QVERIFY(LockFileEx(other, LOCKFILE_EXCLUSIVE_LOCK, 0, 100, 0, &at));
        doa::SettingsStore s(dir.path());
        CloseHandle(other);
        QVERIFY(QDir(dir.path()).entryList({"global.json.corrupt-*"}, QDir::Files).isEmpty());  // nothing wrong with it
        s.setGlobal({{"x", 1}});
        QVERIFY(!s.save());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("{\"keep\":1}"));
    }

    void twoProcessesKeepEachOthersChanges()
    {
        // TeamSpeak started twice: both read the files at their start, each changes something else
        QTemporaryDir dir;
        {
            doa::SettingsStore s(dir.path());
            s.setGlobal({{"theme", "dark"}, {"old", 1}});
            s.setServer("S1", {{"rules", 1}});
            QVERIFY(s.save());
        }
        doa::SettingsStore a(dir.path()), b(dir.path());
        QCOMPARE(b.server("S1").value("rules").toInt(), 1);
        QJsonObject g = a.global();
        g["trusted"] = "Ahmet";
        g.remove("old");
        a.setGlobal(g);
        a.setServer("S1", {{"rules", 1}, {"allowed", 2}});
        QVERIFY(a.save());
        g = b.global();
        g["theme"] = "light";
        b.setGlobal(g);
        b.setServer("S1", {{"rules", 3}});
        QVERIFY(b.save());
        doa::SettingsStore c(dir.path());
        QCOMPARE(c.global().value("trusted").toString(), QString("Ahmet"));
        QCOMPARE(c.global().value("theme").toString(), QString("light"));
        QVERIFY(!c.global().contains("old"));
        QCOMPARE(c.server("S1").value("rules").toInt(), 3);
        QCOMPARE(c.server("S1").value("allowed").toInt(), 2);
        QCOMPARE(b.global().value("trusted").toString(), QString("Ahmet"));  // and this one knows it from now on
    }

    void twoProcessesKeepEachOthersPeople()
    {
        // both add somebody to the same list: nobody may get lost, or a mass kick would tick a trusted person
        QTemporaryDir dir;
        const auto friends = [](const QStringList& uids) {
            QJsonArray list;
            for (const QString& uid : uids)
                list.append(QJsonObject{{"uid", uid}, {"label", ""}});
            return QJsonObject{{"list", list}, {"sound", true}};
        };
        {
            doa::SettingsStore s(dir.path());
            doa::TrustedList(s).addClient("OLD=", "Old");
            QJsonObject g = s.global();
            g["friends"] = friends({"F1=", "F2="});
            s.setGlobal(g);
            QVERIFY(s.save());
        }
        doa::SettingsStore a(dir.path()), b(dir.path());
        doa::TrustedList(a).addClient("AHMET=", "Ahmet");
        doa::TrustedList(b).addClient("MEHMET=", "Mehmet");
        doa::TrustedList(a).removeClient("OLD=");
        QJsonObject g = a.global();
        g["friends"] = friends({"F1=", "F2=", "F3="});
        a.setGlobal(g);
        QVERIFY(a.save());
        g = b.global();
        g["friends"] = friends({"F2=", "F4="});  // F1 removed, F4 added
        b.setGlobal(g);
        QVERIFY(b.save());
        doa::SettingsStore c(dir.path());
        const doa::TrustedList trusted(c);
        QVERIFY(trusted.containsClient("AHMET="));
        QVERIFY(trusted.containsClient("MEHMET="));
        QVERIFY(!trusted.containsClient("OLD="));
        QStringList uids;
        for (const doa::Friend& f : doa::FriendsConfig::fromJson(c.global().value("friends").toObject()).friends)
            uids << f.uid;
        QCOMPARE(uids, (QStringList{"F2=", "F3=", "F4="}));
    }

    void twoProcessesEditTheSameEntry()
    {
        // one entry per person or theme, whoever changed what of it; an entry removed here stays removed
        QTemporaryDir dir;
        const auto entry = [](const char* key, const char* value) { return QJsonObject{{key, value}, {"label", "old"}, {"color", "old"}}; };
        const auto with = [](QJsonObject o, const char* key, const char* value) {
            o[key] = value;
            return o;
        };
        const QJsonObject f1 = entry("uid", "F1="), f2 = entry("uid", "F2="), theme = entry("id", "u1");
        const auto all = [](const QJsonArray& friends, const QJsonArray& themes) { return QJsonObject{{"friends", friends}, {"themes", themes}}; };
        {
            doa::SettingsStore s(dir.path());
            s.setGlobal(all({f1, f2}, {theme}));
            QVERIFY(s.save());
        }
        doa::SettingsStore a(dir.path()), b(dir.path());
        a.setGlobal(all({with(f1, "label", "theirs"), with(f2, "label", "theirs")}, {with(theme, "color", "theirs")}));
        QVERIFY(a.save());
        b.setGlobal(all({with(f1, "label", "mine")}, {with(theme, "label", "mine")}));
        QVERIFY(b.save());
        const QJsonObject now = doa::SettingsStore(dir.path()).global();
        QCOMPARE(now.value("friends").toArray(), (QJsonArray{with(f1, "label", "mine")}));
        QCOMPARE(now.value("themes").toArray(), (QJsonArray{with(with(theme, "label", "mine"), "color", "theirs")}));
    }

    void twoProcessesNeverMixALogin()
    {
        QTemporaryDir dir;
        const auto login = [](const char* name, const char* password) {
            return QJsonObject{{"queryConsole", QJsonObject{{"servers", QJsonObject{{"S1", QJsonObject{{"host", "h"}, {"login", name}, {"password", password}}}}}}}};
        };
        {
            doa::SettingsStore s(dir.path());
            s.setGlobal(login("a", "a1"));
            QVERIFY(s.save());
        }
        doa::SettingsStore a(dir.path()), b(dir.path());
        b.setGlobal(login("b", "b1"));
        QVERIFY(b.save());
        a.setGlobal(login("a", "a2"));
        QVERIFY(a.save());
        QCOMPARE(doa::SettingsStore(dir.path()).global().value("queryConsole"), login("a", "a2").value("queryConsole"));
    }

    void aFailedSaveBringsNothingBack()
    {
        // the other process added somebody and removed them again; in between a save of this one failed
        QTemporaryDir dir;
        {
            doa::SettingsStore s(dir.path());
            s.setGlobal({{"theme", "dark"}});
            QVERIFY(s.save());
        }
        doa::SettingsStore a(dir.path()), b(dir.path());
        doa::TrustedList(b).addClient("X=", "X");
        QJsonObject g = a.global();
        g["theme"] = "light";
        a.setGlobal(g);
        const QString path = QDir::toNativeSeparators(dir.filePath("global.json"));
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(path.utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        QVERIFY(!a.save());
        CloseHandle(held);
        doa::TrustedList(b).removeClient("X=");
        QVERIFY(a.save());
        doa::SettingsStore now(dir.path());
        QCOMPARE(now.global().value("theme").toString(), QString("light"));
        QVERIFY(!doa::TrustedList(now).containsClient("X="));
    }

    void fileDamagedWhileRunningIsKept()
    {
        // edited by hand while TeamSpeak runs, with a comma missing: the next save must not throw that work away
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        s.setGlobal({{"theme", "dark"}});
        QVERIFY(s.save());
        QFile f(dir.filePath("global.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ \"typed\": 1, broken");
        f.close();
        s.setGlobal({{"theme", "light"}});
        QVERIFY(s.save());
        const QStringList kept = QDir(dir.path()).entryList({"global.json.corrupt-*"}, QDir::Files);
        QCOMPARE(kept.size(), 1);
        QFile old(dir.filePath(kept.first()));
        QVERIFY(old.open(QIODevice::ReadOnly));
        QVERIFY(old.readAll().contains("typed"));
        QCOMPARE(doa::SettingsStore(dir.path()).global().value("theme").toString(), QString("light"));
    }

    void restoreReplacesAServerNotUsedYet()
    {
        // the server's file was not read in this session: it becomes what the backup holds, not a mixture
        QTemporaryDir dir;
        const QString backup = dir.filePath("backup.json");
        {
            doa::SettingsStore s(dir.path());
            s.setServer("S1", {{"rules", 1}});
            QVERIFY(s.save());
            QCOMPARE(s.backupTo(backup), doa::SettingsStore::BackupResult::Saved);
            s.setServer("S1", {{"rules", 2}, {"later", 3}});
            QVERIFY(s.save());
        }
        {
            doa::SettingsStore s(dir.path());
            QCOMPARE(s.restoreFrom(backup), doa::SettingsStore::RestoreResult::Restored);
        }
        const QJsonObject now = doa::SettingsStore(dir.path()).server("S1");
        QCOMPARE(now.value("rules").toInt(), 1);
        QVERIFY(!now.contains("later"));
    }

    void restoreWinsOverAnotherProcess()
    {
        QTemporaryDir dir;
        const QString backup = dir.filePath("backup.json");
        doa::SettingsStore s(dir.path());
        s.setGlobal({{"theme", "dark"}});
        s.setServer("S1", {{"rules", 1}});
        QVERIFY(s.save());
        QCOMPARE(s.backupTo(backup), doa::SettingsStore::BackupResult::Saved);
        {
            doa::SettingsStore other(dir.path());
            other.setGlobal({{"theme", "light"}, {"new", 1}});
            other.setServer("S1", {{"rules", 2}});
            QVERIFY(other.save());
        }
        // a backup made now holds what is in the files, not what this process read long ago
        const QString later = dir.filePath("later.json");
        QCOMPARE(s.backupTo(later), doa::SettingsStore::BackupResult::Saved);
        QCOMPARE(s.restoreFrom(backup), doa::SettingsStore::RestoreResult::Restored);
        doa::SettingsStore now(dir.path());
        QCOMPARE(now.global().value("theme").toString(), QString("dark"));
        QVERIFY(!now.global().contains("new"));
        QCOMPARE(now.server("S1").value("rules").toInt(), 1);
        QCOMPARE(now.restoreFrom(later), doa::SettingsStore::RestoreResult::Restored);
        QCOMPARE(now.global().value("theme").toString(), QString("light"));
        QCOMPARE(now.server("S1").value("rules").toInt(), 2);
    }

    void backupKeepsServersThatCannotBeReadNow()
    {
        QTemporaryDir dir;
        const auto fileOf = [&](const char* uid) { return dir.filePath("servers/" + doa::SettingsStore::serverFileName(uid)); };
        const auto hold = [](const QString& path) {
            return CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        };
        {
            doa::SettingsStore s(dir.path());
            s.setServer("S1", {{"rules", 1}});
            s.setServer("S2", {{"rules", 2}});
            QVERIFY(s.save());
        }
        doa::SettingsStore s(dir.path());
        QCOMPARE(s.server("S1").value("rules").toInt(), 1);
        HANDLE held = hold(fileOf("S2"));
        QVERIFY(held != INVALID_HANDLE_VALUE);
        s.setServer("S2", {{"other", 1}});  // its file cannot be read: these are little more than the defaults
        QVERIFY(!s.save());
        CloseHandle(held);
        held = hold(fileOf("S1"));  // known, but its file is held during the backup
        QVERIFY(held != INVALID_HANDLE_VALUE);
        QCOMPARE(s.backupTo(dir.filePath("backup.json")), doa::SettingsStore::BackupResult::Saved);
        CloseHandle(held);
        QFile f(dir.filePath("backup.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject servers = QJsonDocument::fromJson(f.readAll()).object().value("servers").toObject();
        QCOMPARE(servers.value("S1").toObject().value("rules").toInt(), 1);
        QCOMPARE(servers.value("S2").toObject().value("rules").toInt(), 2);
    }

    void userIsToldAboutSettingsThatCannotBeUsed()
    {
        static QStringList printed;
        QTest::qWait(20);  // what the stores of earlier tests had to say
        printed.clear();
        TS3Functions f{};
        f.printMessageToCurrentTab = [](const char* m) { printed << QString::fromUtf8(m); };
        doa::Plugin::instance().setFunctions(f);
        {  // damaged
            QTemporaryDir dir;
            QFile file(dir.filePath("global.json"));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("{ this is not json");
            file.close();
            doa::SettingsStore s(dir.path());
            QTRY_COMPARE(printed.size(), 1);
            QVERIFY2(printed.first().contains("global.json was damaged") && printed.first().contains("corrupt-"), qPrintable(printed.first()));
        }
        printed.clear();
        {  // unreadable: said once, not again for every change that is not saved
            QTemporaryDir dir;
            QVERIFY(QDir().mkpath(dir.filePath("global.json")));
            doa::SettingsStore s(dir.path());
            for (int i = 0; i < 2; ++i) {
                s.setGlobal({{"x", i}});
                QVERIFY(!s.save());
            }
            QTest::qWait(20);
            QCOMPARE(printed.size(), 1);
            QVERIFY2(printed.first().contains("could not be read"), qPrintable(printed.first()));
        }
        printed.clear();
        {  // not written
            QTemporaryDir dir;
            doa::SettingsStore s(dir.path());
            QVERIFY(QDir().mkpath(dir.filePath("global.json")));
            for (int i = 0; i < 2; ++i) {
                s.setGlobal({{"x", i}});
                QVERIFY(!s.save());
            }
            QTest::qWait(20);
            QCOMPARE(printed.size(), 1);
            QVERIFY2(printed.first().contains("could not be saved"), qPrintable(printed.first()));
            // it works again, and later it does not: that is new
            QVERIFY(QDir().rmdir(dir.filePath("global.json")));
            QVERIFY(s.save());
            QVERIFY(QFile::remove(dir.filePath("global.json")));
            QVERIFY(QDir().mkpath(dir.filePath("global.json")));
            s.setGlobal({{"x", 5}});
            QVERIFY(!s.save());
            QTRY_COMPARE(printed.size(), 2);
        }
        printed.clear();
        {  // damaged at the start, and later not written: two things to know; both in the language set after the files were read
            QTemporaryDir dir;
            const QString path = dir.filePath("global.json");
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("{ this is not json");
            file.close();
            doa::SettingsStore s(dir.path());
            doa::setLanguage("de");
            QVERIFY(QDir().mkpath(path));
            s.setGlobal({{"x", 1}});
            QVERIFY(!s.save());
            QTest::qWait(20);
            doa::setLanguage("en");
            QCOMPARE(printed.size(), 2);
            QVERIFY2(printed.at(0).contains(QString::fromUtf8("beschädigt")), qPrintable(printed.at(0)));
            QVERIFY2(printed.at(1).contains("gespeichert"), qPrintable(printed.at(1)));
        }
        doa::Plugin::instance().setFunctions(TS3Functions{});
    }

    void trustedByUid()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        doa::TrustedList t(s);
        t.addClient("U1", "Ahmet");
        QVERIFY(t.isTrusted("srvA", {"U1", {}, 0}));
        QVERIFY(t.isTrusted("srvB", {"U1", {}, 0}));
        QVERIFY(!t.isTrusted("srvA", {"U2", {}, 0}));
    }

    void trustedByServerGroupOnlyOnThatServer()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        doa::TrustedList t(s);
        t.setServerGroups("srvA", {6});
        QVERIFY(t.isTrusted("srvA", {"X", {8, 6}, 0}));
        QVERIFY(!t.isTrusted("srvB", {"X", {8, 6}, 0}));
    }

    void trustedByChannelGroup()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        doa::TrustedList t(s);
        t.setChannelGroups("srvA", {5});
        QVERIFY(t.isTrusted("srvA", {"X", {}, 5}));
        QVERIFY(!t.isTrusted("srvA", {"X", {}, 8}));
    }

    void toggleClientAddsThenRemoves()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        doa::TrustedList t(s);
        QVERIFY(t.toggleClient("U1", "Ahmet"));
        QVERIFY(t.containsClient("U1"));
        QVERIFY(!t.toggleClient("U1", "Ahmet"));
        QVERIFY(!t.containsClient("U1"));
    }

    void trustedPersists()
    {
        QTemporaryDir dir;
        {
            doa::SettingsStore s(dir.path());
            doa::TrustedList t(s);
            t.addClient("U1", "Ahmet");
            t.setServerGroups("srvA", {6});
        }
        doa::SettingsStore s(dir.path());
        doa::TrustedList t(s);
        QVERIFY(t.containsClient("U1"));
        QCOMPARE(t.serverGroups("srvA"), QList<uint64>{6});
    }

    void backupRestoreRoundTrip()
    {
        QTemporaryDir dir, other;
        doa::SettingsStore s(dir.path());
        QJsonObject g = s.global();
        g["floodProtection"] = true;
        s.setGlobal(g);
        s.setServer("srvA", QJsonObject{{"channelBanGroupId", 9}});
        QVERIFY(s.save());
        const QString bundle = QDir(other.path()).filePath("backup.json");
        QCOMPARE(s.backupTo(bundle), doa::SettingsStore::BackupResult::Saved);

        QTemporaryDir fresh;
        doa::SettingsStore r(fresh.path());
        QCOMPARE(r.restoreFrom(bundle), doa::SettingsStore::RestoreResult::Restored);
        // a file that is not a backup is reported, and left as it is (not renamed like a corrupt settings file)
        const QString junk = QDir(other.path()).filePath("junk.json");
        QFile j(junk);
        QVERIFY(j.open(QIODevice::WriteOnly));
        j.write("not json");
        j.close();
        QCOMPARE(r.restoreFrom(junk), doa::SettingsStore::RestoreResult::NotABackup);
        QVERIFY(QFile::exists(junk));
        QCOMPARE(r.global()["floodProtection"].toBool(), true);
        QCOMPARE(r.server("srvA")["channelBanGroupId"].toInt(), 9);
        doa::SettingsStore reread(fresh.path());
        QCOMPARE(reread.server("srvA")["channelBanGroupId"].toInt(), 9);
    }

    void restoreLeavesOtherServersAlone()
    {
        // the question before it says so: only the servers in the backup are replaced
        QTemporaryDir dir, other;
        doa::SettingsStore s(dir.path());
        s.setServer("srvA", QJsonObject{{"channelBanGroupId", 9}});
        const QString bundle = QDir(other.path()).filePath("backup.json");
        QCOMPARE(s.backupTo(bundle), doa::SettingsStore::BackupResult::Saved);
        s.setServer("srvA", QJsonObject{{"channelBanGroupId", 1}});
        s.setServer("srvB", QJsonObject{{"channelBanGroupId", 5}});
        QCOMPARE(s.restoreFrom(bundle), doa::SettingsStore::RestoreResult::Restored);
        QCOMPARE(s.server("srvA")["channelBanGroupId"].toInt(), 9);
        QCOMPARE(s.server("srvB")["channelBanGroupId"].toInt(), 5);
    }

    void backupOfUnreadableSettingsIsRefused()
    {
        // global.json could not be read at start: what DOA has now are defaults. Saved over a good backup, restoring that
        // would reset every setting.
        QTemporaryDir dir, other;
        const QString bundle = QDir(other.path()).filePath("backup.json");
        QFile good(bundle);
        QVERIFY(good.open(QIODevice::WriteOnly));
        good.write("a good backup");
        good.close();
        QVERIFY(QDir().mkpath(QDir(dir.path()).filePath("global.json")));  // exists, cannot be opened as a file
        doa::SettingsStore s(dir.path());
        QCOMPARE(s.backupTo(bundle), doa::SettingsStore::BackupResult::NotRead);  // not "could not write": another folder does not help
        QVERIFY(good.open(QIODevice::ReadOnly));
        QCOMPARE(good.readAll(), QByteArray("a good backup"));
    }
};
DOA_TEST(SettingsTests)

#include "test_settings.moc"
