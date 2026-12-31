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

#include "core/secret_store.h"
#include "logic/query/query_text.h"

#include <QtTest>

using namespace doa;

class QueryTests : public QObject {
    Q_OBJECT
  private slots:
    void typedLoginPasswordIsMasked()
    {
        QCOMPARE(maskSecrets("login serveradmin s3cr et"), QString("login serveradmin ********"));
        QCOMPARE(maskSecrets("LOGIN serveradmin abc"), QString("LOGIN serveradmin ********"));
        QCOMPARE(maskSecrets("login client_login_name=admin client_login_password=abc"),
                 QString("login client_login_name=admin client_login_password=********"));
        QCOMPARE(maskSecrets("login client_login_password=abc client_login_name=admin"),
                 QString("login client_login_password=******** client_login_name=admin"));
        QCOMPARE(maskSecrets("clientlist -uid"), QString("clientlist -uid"));
        QCOMPARE(maskSecrets("loginx a b"), QString("loginx a b"));
        // the history keeps the login without its password: Up brings it back to type the password again
        QCOMPARE(historyEntry("login serveradmin abc"), QString("login serveradmin "));
        QCOMPARE(historyEntry("login client_login_name=admin client_login_password=abc"),
                 QString("login client_login_name=admin client_login_password="));
        QCOMPARE(historyEntry("whoami"), QString("whoami"));
    }

    void queryEscapeKnownValues()
    {
        QCOMPARE(queryEscape("a b"), QString("a\\sb"));
        QCOMPARE(queryEscape("a|b"), QString("a\\pb"));
        QCOMPARE(queryEscape("a/b"), QString("a\\/b"));
        QCOMPARE(queryEscape("a\\b"), QString("a\\\\b"));
        QCOMPARE(queryEscape("a\nb\tc"), QString("a\\nb\\tc"));
    }

    void queryEscapeRoundTrip()
    {
        const QString s = QString::fromUtf8("a b|c/d\\e\nf\rg\th ğüşıöç İ");
        QCOMPARE(queryUnescape(queryEscape(s)), s);
    }

    void queryParseListResponse()
    {
        const auto items = parseItems("clid=1 client_nickname=A\\sB|clid=2 client_nickname=C client_flag");
        QCOMPARE(items.size(), 2);
        QCOMPARE(items.at(0).value("client_nickname"), QString("A B"));
        QCOMPARE(items.at(1).value("clid"), QString("2"));
        QVERIFY(items.at(1).contains("client_flag"));
    }

    void queryParseError()
    {
        const auto ok = parseErrorLine("error id=0 msg=ok");
        QVERIFY(ok.has_value());
        QCOMPARE(ok->id, 0);
        const auto bad = parseErrorLine("error id=1281 msg=database\\sempty\\sresult\\sset");
        QCOMPARE(bad->id, 1281);
        QCOMPARE(bad->msg, QString("database empty result set"));
        QVERIFY(!parseErrorLine("clid=1 client_nickname=A").has_value());
    }

    void dpapiRoundTrip()
    {
        const QString secret = QString::fromUtf8("pässwörd 123");
        const QByteArray sealed = protectSecret(secret);
        QVERIFY(!sealed.isEmpty());
        QVERIFY(!sealed.contains("123"));
        QCOMPARE(unprotectSecret(sealed), secret);
        QCOMPARE(unprotectSecret(QByteArray("garbage")), QString());
    }
};
DOA_TEST(QueryTests)
#include "test_query.moc"
