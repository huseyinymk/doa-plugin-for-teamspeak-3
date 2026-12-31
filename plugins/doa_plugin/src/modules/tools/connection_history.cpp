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
#include "modules/tools/connection_history.h"

#include "core/hub.h"
#include "core/json_file.h"
#include "core/logger.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/history/address.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/connection_history_window.h"

#include <QDir>
#include <QDnsLookup>
#include <QHostInfo>
#include <QJsonDocument>
#include <QTcpSocket>

#include <memory>

namespace doa {

namespace {
constexpr int kTsdnsTimeoutMs = 3000;
constexpr int kTsdnsAnswerMax = 1024;  // longer: not a TSDNS server

using Change = std::function<void(HistoryStore&)>;
// Changes that are not in the file yet: made again on the list of a second TeamSpeak process when that is read.
QList<Change>& unsaved()
{
    static QList<Change> list;
    return list;
}

JsonFile& historyFile()
{
    static JsonFile f;
    return f;
}
}  // namespace

HistoryStore& ConnectionHistoryModule::newest(bool tryAgain)
{
    // Loaded on first use (the data folder is known only after the plugin started), and again when a second TeamSpeak
    // process has written it: what is changed next is changed in the newest list.
    static HistoryStore s;
    static FileStamp notRead;  // the file that could not be read: reading waits a moment, so only a change tries it again
    JsonFile& file = historyFile();
    const QString path = QDir(Plugin::instance().settings().dir()).filePath(QStringLiteral("connection_history.json"));
    const bool first = file.path() != path;
    if (first)
        unsaved().clear();
    if (first || (file.changedOnDisk() && (tryAgain || fileStamp(path) != notRead))) {
        JsonFile now(path, JsonFile::Root::Array);
        notRead = fileStamp(path);
        const QJsonDocument list = now.load();
        if (first || now.writable()) {  // else it cannot be read at the moment: the list known so far stays
            s = HistoryStore::fromJson(list.array());
            for (const Change& again : std::as_const(unsaved()))
                again(s);
            file = now;
        }
        if (first && !file.writable())
            after(0, [] {
                printToTab(i18n("The connection history could not be read: %1. It stays as it is, and new connections are not kept. If this comes every "
                                          "time, the file is damaged: move it away.")
                               .arg(QDir::toNativeSeparators(historyFile().path())));
            });
    }
    return s;
}

const HistoryStore& ConnectionHistoryModule::store() { return newest(false); }

void ConnectionHistoryModule::change(const std::function<void(HistoryStore&)>& fn)
{
    HistoryStore& s = newest(true);
    fn(s);
    unsaved().append(fn);
    JsonFile& file = historyFile();
    // changed and not readable now: written with the next change, never over what the other process put there
    if (!file.changedOnDisk() && file.save(QJsonDocument(s.toJson()), QJsonDocument::Indented))  // (a failure is logged)
        unsaved().clear();
    emit Hub::instance().historyChanged();
}

void ConnectionHistoryModule::shutdown()
{
    if (!unsaved().isEmpty())
        change([](HistoryStore&) {});  // the last try to write them
}

void ConnectionHistoryModule::remove(const QString& key)
{
    change([key](HistoryStore& s) { s.remove(key); });
}

QList<MenuItemSpec> ConnectionHistoryModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Connection History…"), I18N_NOOP("Tools"), false,
             [](uint64, uint64) { ConnectionHistoryWindow::open(); }}};
}

void ConnectionHistoryModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch))
        return;
    char host[512] = {};
    char password[512] = {};
    unsigned short port = 0;
    if (!ts3().getServerConnectInfo || ts3().getServerConnectInfo(sch, host, &port, password, sizeof host) != ERROR_ok)
        return;
    ServerState& st = Plugin::instance().state();
    const ServerAddress typed = parseAddress(QString::fromUtf8(host));
    HistoryEntry e;
    e.typedHost = typed.host;
    e.typedPort = port ? port : typed.port;
    e.key = historyKey(st.serverUid(sch), e.typedHost, e.typedPort);
    e.serverName = st.serverName(sch);
    e.nickname = prot::myNick(sch);
    e.last = QDateTime::currentDateTime();
    if (typed.isIp) {
        e.resolvedIp = typed.host;
        e.resolvedPort = e.typedPort;
    }
    change([e](HistoryStore& s) { s.recordConnect(e); });
    if (!typed.isIp)
        (new AddressLookup(e.typedHost, e.typedPort, [e](const QString& ip, quint16 p) { resolved(e, ip, p); }, runtimeParent()))->start();
}

void ConnectionHistoryModule::resolved(const HistoryEntry& typed, const QString& ip, quint16 port)
{
    change([=](HistoryStore& s) { s.setResolved(typed.key, typed.typedHost, typed.typedPort, ip, port); });
    logInfo(QStringLiteral("connection_history"), QStringLiteral("%1 resolved to %2:%3").arg(typed.typedHost, ip).arg(port));
}

AddressLookup::AddressLookup(QString host, quint16 port, Found found, QObject* parent)
    : QObject(parent), host_(std::move(host)), port_(port), found_(std::move(found))
{
}

void AddressLookup::start()
{
    auto* srv = new QDnsLookup(QDnsLookup::SRV, QStringLiteral("_ts3._udp.") + host_, this);
    connect(srv, &QDnsLookup::finished, this, [this, srv] {
        srv->deleteLater();
        const auto records = srv->serviceRecords();
        if (srv->error() == QDnsLookup::NoError && !records.isEmpty())
            lookupHost(records.first().target(), records.first().port());
        else
            tsdns();
    });
    srv->lookup();
}

void AddressLookup::lookupHost(const QString& name, quint16 port)
{
    lookupPort_ = port;
    QHostInfo::lookupHost(name, this, SLOT(hostFound(QHostInfo)));
}

void AddressLookup::hostFound(const QHostInfo& info)
{
    QHostAddress pick;
    for (const QHostAddress& a : info.addresses())
        if (pick.isNull() || (a.protocol() == QAbstractSocket::IPv4Protocol && pick.protocol() != QAbstractSocket::IPv4Protocol))
            pick = a;
    if (!pick.isNull())
        finish(pick.toString(), lookupPort_);
    else if (last_)
        deleteLater();  // nobody knows this name
    else
        tsdns();  // the SRV record points to a name that does not exist
}

void AddressLookup::tsdns()
{
    const QString domain = tsdnsDomain(host_);
    if (domain.isEmpty()) {
        dns();
        return;
    }
    auto* srv = new QDnsLookup(QDnsLookup::SRV, QStringLiteral("_tsdns._tcp.") + domain, this);
    connect(srv, &QDnsLookup::finished, this, [this, srv] {
        srv->deleteLater();
        const auto records = srv->serviceRecords();
        if (srv->error() == QDnsLookup::NoError && !records.isEmpty())
            askTsdns(records.first().target(), records.first().port());
        else
            dns();
    });
    srv->lookup();
}

void AddressLookup::askTsdns(const QString& server, quint16 serverPort)
{
    // the server answers the host name with "ip:port" (or "404") and closes the connection: read until then
    auto* socket = new QTcpSocket(this);
    auto answer = std::make_shared<QByteArray>();
    auto over = std::make_shared<bool>(false);
    const auto done = [this, socket, answer, over] {
        if (*over)
            return;
        *over = true;
        *answer += socket->readAll();
        socket->abort();
        socket->deleteLater();
        if (const auto a = parseTsdnsAnswer(QString::fromUtf8(*answer), port_))
            finish(a->ip, a->port);
        else
            dns();
    };
    connect(socket, &QTcpSocket::connected, this, [this, socket] { socket->write(host_.toUtf8()); });
    connect(socket, &QTcpSocket::readyRead, this, [socket, answer, done] {
        *answer += socket->readAll();
        if (answer->size() > kTsdnsAnswerMax)
            done();
    });
    connect(socket, &QTcpSocket::errorOccurred, this, [done] { done(); });  // also when the server closes it
    after(kTsdnsTimeoutMs, done, socket);
    socket->connectToHost(server, serverPort);
}

void AddressLookup::dns()
{
    last_ = true;
    lookupHost(host_, port_);
}

void AddressLookup::finish(const QString& ip, quint16 port)
{
    deleteLater();
    if (found_)
        found_(ip, port);
}

}  // namespace doa
