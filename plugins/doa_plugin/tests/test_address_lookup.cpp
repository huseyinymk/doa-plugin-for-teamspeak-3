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

#include "modules/tools/connection_history.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QtTest>

using namespace doa;

namespace {
// A local TSDNS server: sends its answer in the given pieces, 40 ms apart, then closes the connection.
struct TsdnsServer {
    explicit TsdnsServer(QList<QByteArray> pieces)
    {
        server.listen(QHostAddress::LocalHost);
        QObject::connect(&server, &QTcpServer::newConnection, &server, [this, pieces] {
            QTcpSocket* s = server.nextPendingConnection();
            QObject::connect(s, &QTcpSocket::readyRead, s, [this, s] { question += s->readAll(); });
            int at = 0;
            for (const QByteArray& p : pieces)
                QTimer::singleShot(at += 40, s, [s, p] { s->write(p), s->flush(); });
            QTimer::singleShot(at + 40, s, [s] { s->disconnectFromHost(); });
        });
    }
    QTcpServer server;
    QByteArray question;
};

// What a lookup of `host` (typed port 7777) finds when its TSDNS server is `server`.
QString ask(TsdnsServer& server, const QString& host)
{
    QString got;
    QObject owner;
    auto* lookup = new AddressLookup(host, 7777, [&got](const QString& ip, quint16 port) { got = QStringLiteral("%1 %2").arg(ip).arg(port); }, &owner);
    lookup->askTsdns(QStringLiteral("127.0.0.1"), server.server.serverPort());
    [&] { QTRY_VERIFY(!got.isEmpty()); }();
    return got;
}
}  // namespace

class AddressLookupTests : public QObject {
    Q_OBJECT
  private slots:
    void answerInPiecesIsReadToTheEnd()
    {
        TsdnsServer server({"10.20", ".30.4", "0:99", "88"});
        QCOMPARE(ask(server, "voice.example.com"), QString("10.20.30.40 9988"));
        QCOMPARE(server.question, QByteArray("voice.example.com"));
    }

    void ipv6AnswerIsTakenWhole()
    {
        TsdnsServer server({"[2001:db8::1]:9988"});
        QCOMPARE(ask(server, "voice.example.com"), QString("2001:db8::1 9988"));
    }

    void notFoundFallsBackToDns()
    {
        TsdnsServer server({"404"});
        QCOMPARE(ask(server, "localhost"), QString("127.0.0.1 7777"));  // never "404" as an address
    }
};
DOA_TEST(AddressLookupTests)
#include "test_address_lookup.moc"
