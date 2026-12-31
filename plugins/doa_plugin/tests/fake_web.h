// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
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

#include "logic/project_link.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QVariant>

// A web server on this computer that answers instead of a real one while it lives (`property`: the test seam that names it).
struct FakeWeb {
    FakeWeb(const char* property, const QString& path) : property_(property), before_(qApp->property(property))
    {
        server.listen(QHostAddress::LocalHost);
        QObject::connect(&server, &QTcpServer::newConnection, &server, [this] {
            QTcpSocket* s = server.nextPendingConnection();
            QObject::connect(s, &QTcpSocket::readyRead, s, [this, s] {
                question += s->readAll();
                if (!question.endsWith("\r\n\r\n") || silent)
                    return;
                ++questions;
                s->write(answer(question.mid(question.lastIndexOf("GET ") + 4).split(' ').first()));
                s->disconnectFromHost();
            });
        });
        qApp->setProperty(property, QStringLiteral("http://127.0.0.1:%1%2").arg(server.serverPort()).arg(path));
    }
    virtual ~FakeWeb() { qApp->setProperty(property_, before_); }
    virtual QByteArray answer(const QByteArray& path) = 0;

    // the names of the headers of the last question, sorted, and its first line in front
    QStringList sent() const
    {
        QStringList names;
        for (const QByteArray& line : question.mid(question.lastIndexOf("GET ")).trimmed().split('\n'))
            names << QString::fromLatin1(line).section(':', 0, 0).trimmed();
        const QString first = names.takeFirst();
        names.sort();
        return QStringList(first) + names;
    }

    QTcpServer server;
    QByteArray question;
    int questions = 0;
    bool silent = false;

  private:
    const char* property_;
    QVariant before_;
};

// Answers like GitHub about the newest release.
struct FakeGitHub : FakeWeb {
    explicit FakeGitHub(QByteArray body, QByteArray status = "200 OK") : FakeWeb("doa_updates_url", QStringLiteral("/latest")), body(body), status(status) {}
    QByteArray answer(const QByteArray&) override
    {
        return "HTTP/1.1 " + status + "\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    }
    QByteArray body, status;
};

// Answers like yamakoglu.com/r/: 302 to the address of that name, 404 without one.
struct FakeLinks : FakeWeb {
    FakeLinks() : FakeWeb("doa_links_url", QStringLiteral("/r/")) {}
    FakeLinks(const doa::ProjectLink& link, const QByteArray& address) : FakeLinks() { addresses["/r/" + link.name.toLatin1()] = address; }
    QByteArray answer(const QByteArray& path) override
    {
        const QByteArray address = addresses.value(path);
        return address.isEmpty() ? QByteArrayLiteral("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")
                                 : "HTTP/1.1 " + status + "\r\nLocation: " + address + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    }
    QHash<QByteArray, QByteArray> addresses;
    QByteArray status = "302 Found";
};
