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

#include "logic/away/auto_reply.h"
#include "logic/away/away_logic.h"
#include "logic/backup/channel_snapshot.h"
#include "logic/friends/friend_list.h"
#include "logic/history/history_store.h"
#include "logic/protection/configs.h"
#include "logic/themes/palette.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QtTest>
#include <functional>

using namespace doa;

namespace {
using Others = QHash<QString, QString>;  // key -> another valid value, for texts that are not free

// Another value of the same type. A list gets another first entry.
QJsonValue otherValue(const QString& key, const QJsonValue& v, const Others& others)
{
    if (v.isBool())
        return !v.toBool();
    if (v.isDouble())
        return v.toDouble() + 1;
    if (v.isString()) {
        if (others.contains(key))
            return others.value(key);
        bool number = false;
        const qulonglong n = v.toString().toULongLong(&number);  // ids are stored as text
        return number ? QString::number(n + 1) : v.toString() + QLatin1Char('x');
    }
    return QJsonArray{QStringLiteral("x")};  // an empty list
}

// Every copy of `v` with exactly one value changed, and the path of that value.
QList<QPair<QString, QJsonValue>> oneChanged(const QString& key, const QJsonValue& v, const Others& others)
{
    QList<QPair<QString, QJsonValue>> out;
    if (v.isObject()) {
        const QJsonObject o = v.toObject();
        for (auto it = o.begin(); it != o.end(); ++it)
            for (const auto& c : oneChanged(it.key(), it.value(), others)) {
                QJsonObject copy = o;
                copy.insert(it.key(), c.second);
                out.append({it.key() + (c.first.isEmpty() ? QString() : QLatin1Char('/') + c.first), copy});
            }
    } else if (v.isArray() && !v.toArray().isEmpty()) {
        const QJsonArray a = v.toArray();
        for (int i = 0; i < a.size(); ++i)
            for (const auto& c : oneChanged(key, a.at(i), others)) {
                QJsonArray copy = a;
                copy.replace(i, c.second);
                out.append({QString::number(i) + (c.first.isEmpty() ? QString() : QLatin1Char('/') + c.first), copy});
            }
    } else {
        out.append({QString(), otherValue(key, v, others)});
    }
    return out;
}

// Reading and writing again must give the same: as it is, and with any single value changed.
void checkEveryValue(const QJsonValue& stored, const std::function<QJsonValue(const QJsonValue&)>& readAndWrite, const Others& others = {})
{
    QCOMPARE(readAndWrite(stored), stored);
    const auto changed = oneChanged(QString(), stored, others);
    QVERIFY(changed.size() > 1);
    for (const auto& c : changed) {
        const QJsonValue again = readAndWrite(c.second);
        if (again != c.second) {
            const auto text = [](const QJsonValue& v) {
                return QString::fromUtf8((v.isArray() ? QJsonDocument(v.toArray()) : QJsonDocument(v.toObject())).toJson(QJsonDocument::Compact));
            };
            QFAIL(qPrintable(QStringLiteral("%1 is not kept:\n  stored %2\n  after  %3").arg(c.first, text(c.second), text(again))));
        }
    }
}

template <class Config>
QJsonValue readAndWrite(const QJsonValue& v)
{
    return Config::fromJson(v.toObject()).toJson();
}

const Others kGuard{{"kind", "poke"}, {"action", "kickChannel"}};
}  // namespace

// Settings and stored records. A round trip of the defaults cannot notice a value that is written but never read back
// (or read into another field): here every single value is changed once.
class ConfigRoundTripTests : public QObject {
    Q_OBJECT
  private slots:
    void protectionSettings()
    {
        checkEveryValue(AntiMoveConfig{}.toJson(), readAndWrite<AntiMoveConfig>, {{"kind", "message"}});
        checkEveryValue(GuardRule{}.toJson(), readAndWrite<GuardRule>, kGuard);
        checkEveryValue(StayAwayConfig{}.toJson(), readAndWrite<StayAwayConfig>, kGuard);
        checkEveryValue(SpamConfig{}.toJson(), readAndWrite<SpamConfig>, kGuard);
        checkEveryValue(NotifierRule{}.toJson(), readAndWrite<NotifierRule>, kGuard);
    }

    void awaySettings()
    {
        checkEveryValue(AwayConfig{}.toJson(), readAndWrite<AwayConfig>);
        checkEveryValue(AutoReplyConfig{}.toJson(), readAndWrite<AutoReplyConfig>);
    }

    void friends()
    {
        FriendsConfig c;
        c.friends = {{"U1=", "Ali"}, {"U2=", "Veli"}};
        checkEveryValue(c.toJson(), readAndWrite<FriendsConfig>);
    }

    void themePresets()
    {
        ThemePreset p = duplicatePreset(builtInPresets().at(1), "Mine", "u1");
        setPresetColor(p, "Text", QColor("#112233"));
        checkEveryValue(p.toJson(), readAndWrite<ThemePreset>, {{"id", "u2"}, {"base", "black"}, {"Text", "#445566"}});
    }

    void channelCopies()
    {
        ChannelSnapshot s;
        s.id = 12;
        s.parent = 3;
        s.order = 7;
        s.name = "Room";
        s.perms = {{142, 10, false, false}, {150, -1, true, true}};
        s.occupants = QStringList{"U1=", "U2="};
        s.taken = QDateTime(QDate(2026, 11, 24), QTime(1, 0));
        s.deletedAt = QDateTime(QDate(2026, 11, 24), QTime(1, 2, 3));
        s.deletedBy = "Admin";
        s.path = "Top / Room";
        s.batch = "b1";
        const Others times{{"taken", "2026-01-02T03:04:05.678Z"}, {"deletedAt", "2026-01-03T03:04:05.678Z"}};
        checkEveryValue(s.toJson(), readAndWrite<ChannelSnapshot>, times);
    }

    void connectionHistory()
    {
        HistoryStore h;
        HistoryEntry e;
        e.key = "UID1";
        e.serverName = "Server";
        e.typedHost = "ts.example.com";
        e.nickname = "Me";
        e.last = QDateTime(QDate(2026, 3, 4), QTime(5, 6, 7));
        h.recordConnect(e);
        h.setResolved("UID1", h.entries().first().typedHost, h.entries().first().typedPort, "1.2.3.4", 9988);
        checkEveryValue(
            h.toJson(), [](const QJsonValue& v) { return QJsonValue(HistoryStore::fromJson(v.toArray()).toJson()); },
            {{"first", "2026-01-02T03:04:05.678Z"}, {"last", "2026-01-03T03:04:05.678Z"}});
    }

    void keysOfEarlierVersionsAreStillUsed()
    {
        // a renamed key loses what the user stored under the old one (new keys may be added)
        const auto has = [](const QJsonObject& o, const QStringList& keys) {
            for (const QString& k : keys)
                QVERIFY2(o.contains(k), qPrintable(k));
        };
        has(AntiMoveConfig{}.toJson(), {"enabled", "scope", "exemptTrusted", "returnOnChannelKick", "notifyMover"});
        has(GuardRule{}.toJson(), {"enabled", "action", "targetChannel", "kickReason", "message", "escalate", "escalateCount", "escalateMinutes", "escalateReason",
                                   "exemptTrusted"});
        has(StayAwayConfig{}.toJson(), {"enabled", "scope", "rule"});
        has(SpamConfig{}.toJson(), {"enabled", "scope", "exemptTrusted", "pokes", "privateMsgs", "channelMsgs", "serverMsgs", "noteInChat", "noteIncludesText", "autoReply"});
        has(SpamTypeRules{}.toJson(), {"blockAll", "blockEmpty", "blockLong", "maxLength", "blockDuplicates", "duplicateSeconds", "blockFlood", "floodCount",
                                       "floodSeconds", "blockedWords"});
        has(NotifierRule{}.toJson(), {"enabled", "chat", "sound", "windows", "soundFile", "onLeave", "skipWhenInChannel", "exemptTrusted", "messageJoiner"});
        has(AwayConfig{}.toJson(), {"autoAway", "idleMinutes", "onLock", "message", "muteMic", "muteSpeakers", "moveToAfk", "returnToChannel", "scope"});
        has(AutoReplyConfig{}.toJson(), {"enabled", "privateMsgs", "pokes", "onlyWhileAway", "awayText", "normalText", "oncePerAway", "exemptTrusted"});
        has(FriendsConfig{}.toJson(), {"list", "chatLine", "sound", "tray", "notifyLeave", "subscribeAll"});
    }
};
DOA_TEST(ConfigRoundTripTests)
#include "test_config_roundtrip.moc"
