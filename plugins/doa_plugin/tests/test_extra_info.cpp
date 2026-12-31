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

#include "fake_server.h"

#include "core/variable_names.h"
#include "logic/info/info_format.h"
#include "modules/info/extra_info.h"

#include <QRegularExpression>
#include <QSet>
#include <QtTest>

using namespace doa;

namespace {
// Only these fields are switched on.
void enableOnly(const QStringList& keys, bool raw = false)
{
    QSet<QString> off;
    for (const auto& list : {channelFields(), clientFields(), serverFields()})
        for (const InfoField& f : list)
            if (!keys.contains(f.key))
                off.insert(f.key);
    ExtraInfoModule::save(off, raw);
}

template <class Table> QStringList names(const Table& table)
{
    QStringList l;
    for (const VarName& v : table)
        l << QLatin1String(v.name);
    return l;
}
}  // namespace

class ExtraInfoTests : public QObject {
    Q_OBJECT
  private slots:
    // ---- a request goes out only for a field that is shown
    void clientRequestsFollowTheEnabledFields_data()
    {
        QTest::addColumn<QStringList>("fields");
        QTest::addColumn<bool>("raw");
        QTest::addColumn<int>("connectionInfo");
        QTest::addColumn<int>("variables");
        QTest::newRow("nothing that needs one") << QStringList{"client.id", "client.uid", "client.serverGroups", "client.talkPower"} << false << 0 << 0;
        QTest::newRow("version") << QStringList{"client.version"} << false << 0 << 1;
        QTest::newRow("first connected") << QStringList{"client.created"} << false << 0 << 1;
        QTest::newRow("ip") << QStringList{"client.ip"} << false << 1 << 0;
        QTest::newRow("connected for") << QStringList{"client.connected"} << false << 1 << 0;
        QTest::newRow("raw") << QStringList{} << true << 1 << 1;
    }
    void clientRequestsFollowTheEnabledFields()
    {
        QFETCH(QStringList, fields);
        QFETCH(bool, raw);
        QFETCH(int, connectionInfo);
        QFETCH(int, variables);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        enableOnly(fields, raw);
        ExtraInfoModule m;
        m.infoText(tab, 5, PLUGIN_CLIENT);
        m.infoText(tab, 5, PLUGIN_CLIENT);  // at most once per 30 s
        QCOMPARE(s.count("connectionInfo"), connectionInfo);
        QCOMPARE(s.count("clientVariables"), variables);
    }

    void fieldSwitchedOnLaterIsAskedFor()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        enableOnly({"client.version"});
        ExtraInfoModule m;
        m.infoText(tab, 5, PLUGIN_CLIENT);
        enableOnly({"client.version", "client.ip"});
        m.infoText(tab, 5, PLUGIN_CLIENT);
        QCOMPARE(s.count("connectionInfo"), 1);
        QCOMPARE(s.count("clientVariables"), 1);
    }

    void serverRequestFollowsTheEnabledFields_data()
    {
        QTest::addColumn<QStringList>("fields");
        QTest::addColumn<bool>("raw");
        QTest::addColumn<int>("requests");
        QTest::newRow("known since the connect") << QStringList{"server.uid", "server.address", "server.version", "server.created", "server.defaultGroups"} << false << 0;
        QTest::newRow("uptime") << QStringList{"server.uptime"} << false << 1;
        QTest::newRow("clients") << QStringList{"server.clients"} << false << 1;
        QTest::newRow("anti-flood") << QStringList{"server.antiFlood"} << false << 1;
        QTest::newRow("minimum version") << QStringList{"server.minVersion"} << false << 1;
        QTest::newRow("raw") << QStringList{} << true << 1;
    }
    void serverRequestFollowsTheEnabledFields()
    {
        QFETCH(QStringList, fields);
        QFETCH(bool, raw);
        QFETCH(int, requests);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        enableOnly(fields, raw);
        ExtraInfoModule m;
        m.infoText(tab, 0, PLUGIN_SERVER);
        m.infoText(tab, 0, PLUGIN_SERVER);
        QCOMPARE(s.count("serverVariables"), requests);
    }

    void cipherListsAreTexts()
    {
        // read as numbers they are missing in the raw list (public_definitions.h calls them strings)
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        s.serverStrings[VIRTUALSERVER_ENCRYPTION_CIPHERS] = "AES-128,AES-256";
        s.clients[5].texts[CLIENT_ENCRYPTION_CIPHERS] = "AES-256";
        enableOnly({}, true);
        ExtraInfoModule m;
        QVERIFY2(m.infoText(tab, 0, PLUGIN_SERVER).contains("VIRTUALSERVER_ENCRYPTION_CIPHERS = AES-128,AES-256"), qPrintable(m.infoText(tab, 0, PLUGIN_SERVER)));
        QVERIFY2(m.infoText(tab, 5, PLUGIN_CLIENT).contains("CLIENT_ENCRYPTION_CIPHERS = AES-256"), qPrintable(m.infoText(tab, 5, PLUGIN_CLIENT)));
    }

    void panelIsRefreshedOnlyForAnswersToDoa()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        s.addClient(6, "Other", 10);
        enableOnly({"client.ip", "client.version"});
        ExtraInfoModule m;
        m.onConnectionInfo(tab, 6);  // TeamSpeak's own Connection Info window asks once a second
        m.onClientUpdated(tab, 6);
        QCOMPARE(s.count("infoUpdate"), 0);
        m.infoText(tab, 5, PLUGIN_CLIENT);
        m.onConnectionInfo(tab, 5);
        QCOMPARE(s.targets("infoUpdate"), QList<uint64>{5});
        m.onConnectionInfo(tab, 5);  // not DOA's
        QCOMPARE(s.count("infoUpdate"), 1);
        m.onClientUpdated(tab, 5);  // the variables (version…) arrive on their own
        QCOMPARE(s.count("infoUpdate"), 2);
        m.onClientUpdated(tab, 5);
        QCOMPARE(s.count("infoUpdate"), 2);
    }

    // ---- the uptime counts from when its value arrived
    void uptimeCountsFromItsArrival()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        enableOnly({"server.uptime"});
        ExtraInfoModule m;
        s.serverU64s[VIRTUALSERVER_UPTIME] = 100;
        m.infoText(tab, 0, PLUGIN_SERVER);
        s.serverU64s[VIRTUALSERVER_UPTIME] = 1000;  // 16m 40s: the answer arrives while a channel is selected
        m.onServerUpdated(tab);
        QTest::qWait(1200);
        const QString text = m.infoText(tab, 0, PLUGIN_SERVER);
        const auto seconds = QRegularExpression("^Uptime: 16m (\\d+)s$").match(text);
        QVERIFY2(seconds.hasMatch(), qPrintable(text));
        QVERIFY2(seconds.captured(1).toInt() >= 41, qPrintable(text));
    }

    // ---- every variable with the getter of its type
    void valuesAreReadWithTheirOwnGetter()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");  // below 10
        const uint64 tab = s.addTab(1, 10);
        enableOnly({"channel.order", "server.created"});
        s.serverInts[VIRTUALSERVER_CREATED] = 1600000000;  // an Integer in the SDK header; CHANNEL_ORDER is a UInt64
        ExtraInfoModule m;
        QCOMPARE(m.infoText(tab, 20, PLUGIN_CHANNEL), QString("Sort order (after ID): 10"));
        QVERIFY2(m.infoText(tab, 0, PLUGIN_SERVER).startsWith("Created: 2020-09-1"), qPrintable(m.infoText(tab, 0, PLUGIN_SERVER)));
    }
    void textOfOthersIsNoBBCodeAndStaysOnItsLine()
    {
        // TeamSpeak shows BBCode of this text: a stranger's metadata could be a link, or look like a line of ours
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        s.clients[5].texts = {{CLIENT_META_DATA, "[url=http://x]a[/url]\nServer groups: Admin"}, {CLIENT_VERSION, "3.6.2 [Build: 1695203293]"}, {CLIENT_PLATFORM, "Windows"}};
        ExtraInfoModule m;
        enableOnly({"client.metadata"});
        const QString text = m.infoText(tab, 5, PLUGIN_CLIENT);
        QVERIFY2(!text.contains("[url") && !text.contains("[/url") && !text.contains('\n'), qPrintable(text));
        QVERIFY(text.contains("Server groups: Admin"));
        enableOnly({"client.version"});
        QCOMPARE(m.infoText(tab, 5, PLUGIN_CLIENT), QString("Version: 3.6.2 [Build: 1695203293] on Windows"));  // can be copied unchanged
        enableOnly({}, true);
        s.clients[5].texts = {{CLIENT_AWAY_MESSAGE, "[b]back[/b] soon"}};
        QVERIFY(!m.infoText(tab, 5, PLUGIN_CLIENT).contains("[b]"));
    }

    void ipv6AddressHasBrackets()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        enableOnly({"server.address"});
        ExtraInfoModule m;
        s.host = "2001:db8::1";
        QCOMPARE(m.infoText(tab, 0, PLUGIN_SERVER), QString("Address: [2001:db8::1]:9987"));
        s.host = "[2001:db8::1]";  // typed with brackets
        QCOMPARE(m.infoText(tab, 0, PLUGIN_SERVER), QString("Address: [2001:db8::1]:9987"));
        s.host = "127.0.0.1";
        QCOMPARE(m.infoText(tab, 0, PLUGIN_SERVER), QString("Address: 127.0.0.1:9987"));
    }

    // ---- the raw dump leaves out secrets only
    void rawNamesLeaveOutSecretsOnly()
    {
        const QStringList server = names(kServerVars), channel = names(kChannelVars), client = names(kClientVars);
        QVERIFY(server.contains("VIRTUALSERVER_ANTIFLOOD_POINTS_NEEDED_COMMAND_BLOCK"));
        QVERIFY(server.contains("VIRTUALSERVER_FLAG_PASSWORD"));
        QVERIFY(channel.contains("CHANNEL_FLAG_PASSWORD"));
        const QRegularExpression secret("(?<!_FLAG)_PASSWORD|KEYPAIR|PRIVATE_KEY|AUTOGENERATED_PRIVILEGEKEY|TOKEN|SECURITY_HASH|SECURITY_SALT|KEY_OFFSET|HW_ID|"
                                        "CERTIFICATE|LOGIN_|ENDMARKER|DUMMY");
        for (const QString& n : server + channel + client + names(kConnectionVars))
            QVERIFY2(!n.contains(secret), qPrintable(n));
    }
};
DOA_TEST(ExtraInfoTests)

#include "test_extra_info.moc"
