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
#include "modules/info/extra_info.h"

#include "core/server_state.h"
#include "core/variable_names.h"
#include "logic/bbcode.h"
#include "logic/history/address.h"
#include "logic/history/history_store.h"
#include "logic/i18n.h"
#include "logic/info/info_format.h"
#include "modules/protection/context.h"
#include "modules/tools/connection_history.h"
#include "ui/extra_info_page.h"
#include "ui/settings_window.h"

#include <QDateTime>
#include <QJsonArray>
#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <QJsonObject>
#include <QSet>
#include <QStringList>

namespace doa {

namespace {
QString fromTs(char* raw)
{
    if (!raw)
        return QString();
    const QString s = QString::fromUtf8(raw);
    ts3().freeMemory(raw);
    return s;
}

// Text of others in the panel, where TeamSpeak shows BBCode: no tags, and it stays on its own line.
QString shown(QString text) { return withoutTags(text.replace(QLatin1Char('\n'), QLatin1Char(' ')).remove(QLatin1Char('\r'))); }

// --- typed getters; an empty string / nullopt when TeamSpeak has no value
QString cStr(uint64 sch, anyID c, size_t f)
{
    char* r = nullptr;
    return ts3().getClientVariableAsString(sch, c, f, &r) == ERROR_ok ? shown(fromTs(r)) : QString();
}
qint64 cNum(uint64 sch, anyID c, size_t f, bool* ok = nullptr)
{
    uint64 v = 0;
    const bool good = ts3().getClientVariableAsUInt64(sch, c, f, &v) == ERROR_ok;
    if (ok)
        *ok = good;
    return static_cast<qint64>(v);
}
int cInt(uint64 sch, anyID c, size_t f)
{
    int v = 0;
    ts3().getClientVariableAsInt(sch, c, f, &v);
    return v;
}
QString chStr(uint64 sch, uint64 ch, size_t f)
{
    char* r = nullptr;
    return ts3().getChannelVariableAsString(sch, ch, f, &r) == ERROR_ok ? shown(fromTs(r)) : QString();
}
int chInt(uint64 sch, uint64 ch, size_t f)
{
    int v = 0;
    ts3().getChannelVariableAsInt(sch, ch, f, &v);
    return v;
}
qint64 chNum(uint64 sch, uint64 ch, size_t f)
{
    uint64 v = 0;
    ts3().getChannelVariableAsUInt64(sch, ch, f, &v);
    return static_cast<qint64>(v);
}
QString sStr(uint64 sch, size_t f)
{
    char* r = nullptr;
    return ts3().getServerVariableAsString(sch, f, &r) == ERROR_ok ? shown(fromTs(r)) : QString();
}
int sInt(uint64 sch, size_t f)
{
    int v = 0;
    ts3().getServerVariableAsInt(sch, f, &v);
    return v;
}
qint64 sNum(uint64 sch, size_t f)
{
    uint64 v = 0;
    ts3().getServerVariableAsUInt64(sch, f, &v);
    return static_cast<qint64>(v);
}
QString date(qint64 secs) { return secs > 0 ? QDateTime::fromSecsSinceEpoch(secs).toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QString(); }

// The IP Connection History resolved for this tab's typed address ("" when it was typed as an IP or is not known).
QString resolvedAddress(const QString& serverUid, const QString& typedHost, quint16 port)
{
    const ServerAddress typed = parseAddress(typedHost);
    if (typed.isIp || typed.host.isEmpty())
        return QString();
    const quint16 p = port ? port : typed.port;
    const QString key = historyKey(serverUid, typed.host, p);
    for (const HistoryEntry& e : ConnectionHistoryModule::store().entries()) {
        if (e.key != key || e.typedHost != typed.host || e.resolvedIp.isEmpty())
            continue;
        return hostWithPort(e.resolvedIp, e.resolvedPort ? e.resolvedPort : p);
    }
    return QString();
}

QString codecName(int codec)
{
    static const char* names[] = {"Speex Narrowband", "Speex Wideband", "Speex Ultra-Wideband", "CELT Mono", "Opus Voice", "Opus Music"};
    return codec >= 0 && codec < 6 ? QLatin1String(names[codec]) : i18n("codec %1").arg(codec);
}

QSet<QString> allKeys()
{
    QSet<QString> keys;
    for (const auto& list : {channelFields(), clientFields(), serverFields()})
        for (const InfoField& f : list)
            keys.insert(f.key);
    return keys;
}

// Some values arrive only on request. A request goes out only while a field that shows one of them is switched on
// ("raw variables" shows all of them).
bool anyOn(const QSet<QString>& enabled, std::initializer_list<const char*> keys)
{
    return std::any_of(keys.begin(), keys.end(), [&](const char* k) { return enabled.contains(QLatin1String(k)); });
}

// Variables TeamSpeak stores as text. Reading any other variable "as string" returns a garbage pointer and crashed
// TeamSpeak, so everything not listed here is read as a number.
bool isTextVariable(const char* name)
{
    static const QSet<QString> text = {
        // client
        QStringLiteral("CLIENT_UNIQUE_IDENTIFIER"), QStringLiteral("CLIENT_NICKNAME"), QStringLiteral("CLIENT_VERSION"),
        QStringLiteral("CLIENT_PLATFORM"), QStringLiteral("CLIENT_META_DATA"), QStringLiteral("CLIENT_VERSION_SIGN"),
        QStringLiteral("CLIENT_SERVERGROUPS"), QStringLiteral("CLIENT_AWAY_MESSAGE"), QStringLiteral("CLIENT_TALK_REQUEST_MSG"),
        QStringLiteral("CLIENT_DESCRIPTION"), QStringLiteral("CLIENT_NICKNAME_PHONETIC"), QStringLiteral("CLIENT_COUNTRY"),
        QStringLiteral("CLIENT_BADGES"), QStringLiteral("CLIENT_SIGNED_BADGES"), QStringLiteral("CLIENT_MYTEAMSPEAK_ID"),
        QStringLiteral("CLIENT_INTEGRATIONS"), QStringLiteral("CLIENT_ACTIVE_INTEGRATIONS_INFO"), QStringLiteral("CLIENT_MYTS_AVATAR"),
        QStringLiteral("CLIENT_FLAG_AVATAR"), QStringLiteral("CLIENT_USER_TAG"), QStringLiteral("CLIENT_DEFAULT_CHANNEL"),
        QStringLiteral("CLIENT_ENCRYPTION_CIPHERS"),
        // channel
        QStringLiteral("CHANNEL_NAME"), QStringLiteral("CHANNEL_TOPIC"), QStringLiteral("CHANNEL_DESCRIPTION"),
        QStringLiteral("CHANNEL_NAME_PHONETIC"), QStringLiteral("CHANNEL_FILEPATH"), QStringLiteral("CHANNEL_BANNER_GFX_URL"),
        QStringLiteral("CHANNEL_UNIQUE_IDENTIFIER"),
        // server
        QStringLiteral("VIRTUALSERVER_UNIQUE_IDENTIFIER"), QStringLiteral("VIRTUALSERVER_NAME"), QStringLiteral("VIRTUALSERVER_WELCOMEMESSAGE"),
        QStringLiteral("VIRTUALSERVER_PLATFORM"), QStringLiteral("VIRTUALSERVER_VERSION"), QStringLiteral("VIRTUALSERVER_HOSTMESSAGE"),
        QStringLiteral("VIRTUALSERVER_HOSTBANNER_URL"), QStringLiteral("VIRTUALSERVER_HOSTBANNER_GFX_URL"),
        QStringLiteral("VIRTUALSERVER_HOSTBUTTON_TOOLTIP"), QStringLiteral("VIRTUALSERVER_HOSTBUTTON_URL"),
        QStringLiteral("VIRTUALSERVER_HOSTBUTTON_GFX_URL"), QStringLiteral("VIRTUALSERVER_NAME_PHONETIC"), QStringLiteral("VIRTUALSERVER_IP"),
        QStringLiteral("VIRTUALSERVER_NICKNAME"), QStringLiteral("VIRTUALSERVER_CANONICAL_NAME"),
        QStringLiteral("VIRTUALSERVER_ADMINISTRATIVE_DOMAIN"), QStringLiteral("VIRTUALSERVER_UUID"), QStringLiteral("VIRTUALSERVER_ENCRYPTION_CIPHERS"),
        // connection
        QStringLiteral("CONNECTION_CLIENT_IP"), QStringLiteral("CONNECTION_SERVER_IP"),
    };
    return text.contains(QLatin1String(name));
}

// Every variable of one kind, by name; values TeamSpeak does not have are skipped.
template <class Get>
QString rawDump(const VarName* begin, const VarName* end, Get get)
{
    QStringList lines{i18n("--- raw ---")};
    for (const VarName* v = begin; v != end; ++v) {
        const QString value = get(static_cast<size_t>(v->id), isTextVariable(v->name), QLatin1String(v->name));
        if (!value.isEmpty())
            lines << QStringLiteral("%1 = %2").arg(QLatin1String(v->name), value);
    }
    return lines.join(QLatin1Char('\n'));
}
}  // namespace

QSet<QString> ExtraInfoModule::disabledFields()
{
    QSet<QString> out;
    for (const auto v : prot::globalSection(QStringLiteral("extraInfo")).value(QStringLiteral("disabled")).toArray())
        out.insert(v.toString());
    return out;
}

bool ExtraInfoModule::rawEnabled() { return prot::globalSection(QStringLiteral("extraInfo")).value(QStringLiteral("raw")).toBool(false); }

void ExtraInfoModule::save(const QSet<QString>& disabled, bool raw)
{
    QStringList sorted(disabled.begin(), disabled.end());
    sorted.sort();
    prot::saveGlobalSection(QStringLiteral("extraInfo"),
                            {{QStringLiteral("disabled"), QJsonArray::fromStringList(sorted)}, {QStringLiteral("raw"), raw}});
}

void ExtraInfoModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("extrainfo"), I18N_NOOP("Extra Info"), [] { return new ExtraInfoPage; }});
}

QString ExtraInfoModule::infoText(uint64 sch, uint64 id, PluginItemType type)
{
    if (!Plugin::instance().state().connected(sch))
        return QString();
    QSet<QString> enabled = allKeys();
    enabled.subtract(disabledFields());
    const bool raw = rawEnabled();
    switch (type) {
    case PLUGIN_CHANNEL: return channelText(sch, id, enabled, raw);
    case PLUGIN_CLIENT: return clientText(sch, static_cast<anyID>(id), enabled, raw);
    case PLUGIN_SERVER: return serverText(sch, enabled, raw);
    default: return QString();
    }
}

QString ExtraInfoModule::channelText(uint64 sch, uint64 ch, const QSet<QString>& enabled, bool raw)
{
    QHash<QString, QString> v;
    v[QStringLiteral("channel.id")] = QString::number(ch);
    uint64 parent = 0;
    ts3().getParentChannelOfChannel(sch, ch, &parent);
    v[QStringLiteral("channel.parent")] = parent ? QString::number(parent) : i18n("none (top level)");
    v[QStringLiteral("channel.order")] = QString::number(chNum(sch, ch, CHANNEL_ORDER));  // a UInt64 variable (the SDK header)
    v[QStringLiteral("channel.codec")] = i18n("%1, quality %2").arg(codecName(chInt(sch, ch, CHANNEL_CODEC))).arg(chInt(sch, ch, CHANNEL_CODEC_QUALITY));
    v[QStringLiteral("channel.talkPower")] = QString::number(chInt(sch, ch, CHANNEL_NEEDED_TALK_POWER));
    const QString max = chInt(sch, ch, CHANNEL_FLAG_MAXCLIENTS_UNLIMITED) ? i18n("unlimited") : QString::number(chInt(sch, ch, CHANNEL_MAXCLIENTS));
    const QString family = chInt(sch, ch, CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED) ? i18n("inherited")
                           : chInt(sch, ch, CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED) ? i18n("unlimited")
                                                                                       : QString::number(chInt(sch, ch, CHANNEL_MAXFAMILYCLIENTS));
    v[QStringLiteral("channel.maxClients")] = i18n("%1 (family: %2)").arg(max, family);
    v[QStringLiteral("channel.password")] = chInt(sch, ch, CHANNEL_FLAG_PASSWORD) ? i18n("yes") : i18n("no");
    v[QStringLiteral("channel.type")] = chInt(sch, ch, CHANNEL_FLAG_PERMANENT)        ? i18nc("channel type", "permanent")
                                        : chInt(sch, ch, CHANNEL_FLAG_SEMI_PERMANENT) ? i18n("semi-permanent")
                                                                                      : i18nc("channel type", "temporary");
    const qint64 delay = chNum(sch, ch, CHANNEL_DELETE_DELAY);  // UInt64 too
    v[QStringLiteral("channel.deleteDelay")] = delay > 0 ? formatDuration(delay) : QString();
    const quint32 icon = static_cast<quint32>(chInt(sch, ch, CHANNEL_ICON_ID));
    v[QStringLiteral("channel.icon")] = icon ? QString::number(icon) : QString();
    QString text = renderInfo(channelFields(), v, enabled);
    if (raw)
        text += QLatin1Char('\n') + rawDump(std::begin(kChannelVars), std::end(kChannelVars), [&](size_t f, bool isText, QLatin1String) {
                    if (isText)
                        return chStr(sch, ch, f);
                    uint64 n = 0;
                    return ts3().getChannelVariableAsUInt64(sch, ch, f, &n) == ERROR_ok ? QString::number(n) : QString();
                });
    return text;
}

QString ExtraInfoModule::clientText(uint64 sch, anyID c, const QSet<QString>& enabled, bool raw)
{
    ServerState& st = Plugin::instance().state();
    const ClientInfo info = st.client(sch, c);
    QHash<QString, QString> v;
    v[QStringLiteral("client.id")] = QString::number(c);
    v[QStringLiteral("client.dbId")] = info.dbId ? QString::number(info.dbId) : QString();
    v[QStringLiteral("client.uid")] = shown(info.uid);
    QStringList groups;
    for (uint64 g : info.serverGroups)
        groups << QStringLiteral("%1 (%2)").arg(shown(st.serverGroupName(sch, g)), QString::number(g));
    v[QStringLiteral("client.serverGroups")] = groups.join(QStringLiteral(", "));
    if (info.channelGroup) {
        QString cg = QStringLiteral("%1 (%2)").arg(shown(st.channelGroupName(sch, info.channelGroup)), QString::number(info.channelGroup));
        const uint64 inherited = static_cast<uint64>(cNum(sch, c, CLIENT_CHANNEL_GROUP_INHERITED_CHANNEL_ID));
        if (inherited && inherited != info.channel)
            cg += i18n(", inherited from %1").arg(shown(prot::channelName(sch, inherited)));
        v[QStringLiteral("client.channelGroup")] = cg;
    }
    const QString version = cStr(sch, c, CLIENT_VERSION), platform = cStr(sch, c, CLIENT_PLATFORM);
    v[QStringLiteral("client.version")] = version.isEmpty() ? QString() : i18nc("program version on a platform", "%1 on %2").arg(version, platform);
    v[QStringLiteral("client.country")] = cStr(sch, c, CLIENT_COUNTRY);

    // Idle: where TeamSpeak gets another client's idle time from is not documented, so both are asked for it.
    askAbout(sch, c, raw || anyOn(enabled, {"client.ip", "client.connected", "client.idle"}),
             raw || anyOn(enabled, {"client.version", "client.idle", "client.totalConnections", "client.created", "client.lastConnected"}));
    char* ipRaw = nullptr;
    if (ts3().getConnectionVariableAsString(sch, c, CONNECTION_CLIENT_IP, &ipRaw) == ERROR_ok)
        v[QStringLiteral("client.ip")] = shown(fromTs(ipRaw));
    uint64 connectedMs = 0;
    if (ts3().getConnectionVariableAsUInt64(sch, c, CONNECTION_CONNECTED_TIME, &connectedMs) == ERROR_ok && connectedMs)
        v[QStringLiteral("client.connected")] = formatDuration(static_cast<qint64>(connectedMs / 1000));
    bool idleOk = false;
    const qint64 idleMs = cNum(sch, c, CLIENT_IDLE_TIME, &idleOk);
    if (idleOk)
        v[QStringLiteral("client.idle")] = formatDuration(idleMs / 1000);
    const int total = cInt(sch, c, CLIENT_TOTALCONNECTIONS);
    v[QStringLiteral("client.totalConnections")] = total ? QString::number(total) : QString();
    v[QStringLiteral("client.created")] = date(cNum(sch, c, CLIENT_CREATED));
    v[QStringLiteral("client.lastConnected")] = date(cNum(sch, c, CLIENT_LASTCONNECTED));
    v[QStringLiteral("client.talkPower")] = QString::number(info.talkPower);
    QStringList roles;
    if (info.talker)
        roles << i18n("talker");
    if (cInt(sch, c, CLIENT_IS_PRIORITY_SPEAKER))
        roles << i18n("priority speaker");
    v[QStringLiteral("client.talker")] = roles.isEmpty() ? i18n("no") : roles.join(QStringLiteral(", "));
    const QString badges = cStr(sch, c, CLIENT_BADGES);
    const int at = badges.indexOf(QLatin1String("badges="));
    if (at >= 0) {
        const QString list = badges.mid(at + 7).section(QLatin1Char(':'), 0, 0);
        v[QStringLiteral("client.badges")] = list.isEmpty() ? QStringLiteral("0") : QString::number(list.split(QLatin1Char(','), Qt::SkipEmptyParts).size());
    }
    v[QStringLiteral("client.metadata")] = cStr(sch, c, CLIENT_META_DATA);
    QString text = renderInfo(clientFields(), v, enabled);
    if (raw) {
        text += QLatin1Char('\n') + rawDump(std::begin(kClientVars), std::end(kClientVars), [&](size_t f, bool isText, QLatin1String) {
                    if (isText)
                        return cStr(sch, c, f);
                    bool ok = false;
                    const qint64 n = cNum(sch, c, f, &ok);
                    return ok ? QString::number(n) : QString();
                });
        text += QLatin1Char('\n') + rawDump(std::begin(kConnectionVars), std::end(kConnectionVars), [&](size_t f, bool isText, QLatin1String name) {
                    if (isText) {
                        char* r = nullptr;
                        return ts3().getConnectionVariableAsString(sch, c, f, &r) == ERROR_ok ? shown(fromTs(r)) : QString();
                    }
                    if (QString(name).contains(QLatin1String("PACKETLOSS")) || QString(name).contains(QLatin1String("DEVIATION"))) {
                        double d = 0;
                        return ts3().getConnectionVariableAsDouble(sch, c, f, &d) == ERROR_ok ? QString::number(d, 'f', 4) : QString();
                    }
                    uint64 n = 0;
                    return ts3().getConnectionVariableAsUInt64(sch, c, f, &n) == ERROR_ok ? QString::number(n) : QString();
                });
    }
    return text;
}

QString ExtraInfoModule::serverText(uint64 sch, const QSet<QString>& enabled, bool raw)
{
    QHash<QString, QString> v;
    v[QStringLiteral("server.uid")] = sStr(sch, VIRTUALSERVER_UNIQUE_IDENTIFIER);
    char host[512] = {};
    unsigned short port = 0;
    char pw[512] = {};
    if (ts3().getServerConnectInfo && ts3().getServerConnectInfo(sch, host, &port, pw, sizeof host) == ERROR_ok) {
        // TeamSpeak gives the address as typed (it may be a name): add the IP Connection History resolved for it
        const QString typed = QString::fromUtf8(host);
        const QString ip = resolvedAddress(Plugin::instance().state().serverUid(sch), typed, port);
        v[QStringLiteral("server.address")] = hostWithPort(typed, port) + (ip.isEmpty() ? QString() : QStringLiteral(" (IP %1)").arg(ip));
    }
    std::fill(std::begin(pw), std::end(pw), '\0');  // the server password is not kept around
    const QString version = sStr(sch, VIRTUALSERVER_VERSION);
    v[QStringLiteral("server.version")] = version.isEmpty() ? QString() : i18nc("program version on a platform", "%1 on %2").arg(version, sStr(sch, VIRTUALSERVER_PLATFORM));
    // The uptime and the client count are what the server sent at connect or at the last request: they are asked
    // again below (once a minute while shown), and the uptime counts on from when its value arrived (onServerUpdated;
    // a value TeamSpeak already had when DOA first looked counts from then).
    const qint64 now = prot::nowMs();
    const qint64 uptime = sNum(sch, VIRTUALSERVER_UPTIME);
    auto& seen = uptimeSeen_[sch];
    if (seen.first != uptime || seen.second == 0)
        seen = {uptime, now};
    v[QStringLiteral("server.uptime")] = uptime ? formatDuration(uptime + (now - seen.second) / 1000) : QString();
    v[QStringLiteral("server.clients")] = QStringLiteral("%1 / %2").arg(sNum(sch, VIRTUALSERVER_CLIENTS_ONLINE)).arg(sNum(sch, VIRTUALSERVER_MAXCLIENTS));
    v[QStringLiteral("server.created")] = date(static_cast<quint32>(sInt(sch, VIRTUALSERVER_CREATED)));  // an Integer in the SDK header
    v[QStringLiteral("server.defaultGroups")] = i18n("server %1, channel %2, channel admin %3")
                                                    .arg(sNum(sch, VIRTUALSERVER_DEFAULT_SERVER_GROUP))
                                                    .arg(sNum(sch, VIRTUALSERVER_DEFAULT_CHANNEL_GROUP))
                                                    .arg(sNum(sch, VIRTUALSERVER_DEFAULT_CHANNEL_ADMIN_GROUP));
    // Anti-flood values and the minimum version come only on request (requestServerVariables): ask at most once a
    // minute per tab (also for a fresh client count); TeamSpeak refreshes the panel when the answer arrives.
    const qint64 tickReduce = sNum(sch, VIRTUALSERVER_ANTIFLOOD_POINTS_TICK_REDUCE);
    const qint64 commandBlock = sNum(sch, VIRTUALSERVER_ANTIFLOOD_POINTS_NEEDED_COMMAND_BLOCK);
    const qint64 ipBlock = sNum(sch, VIRTUALSERVER_ANTIFLOOD_POINTS_NEEDED_IP_BLOCK);
    const qint64 minVersion = sNum(sch, VIRTUALSERVER_MIN_CLIENT_VERSION);
    const bool needed = raw || anyOn(enabled, {"server.uptime", "server.clients", "server.antiFlood", "server.minVersion"});
    if (needed && ts3().requestServerVariables && now - serverVarsAsked_.value(sch, 0) > 60000) {
        serverVarsAsked_[sch] = now;
        ts3().requestServerVariables(sch);
    }
    v[QStringLiteral("server.antiFlood")] = commandBlock == 0 && ipBlock == 0
                                                ? i18n("unknown (the server did not send it)")
                                                : i18n("reduce %1 per tick, command block %2, IP block %3").arg(tickReduce).arg(commandBlock).arg(ipBlock);
    v[QStringLiteral("server.minVersion")] = minVersion ? i18nc("minimum client version: %1 is a date", "%1 build").arg(date(minVersion)) : QString();
    QString text = renderInfo(serverFields(), v, enabled);
    if (raw)
        text += QLatin1Char('\n') + rawDump(std::begin(kServerVars), std::end(kServerVars), [&](size_t f, bool isText, QLatin1String) {
                    if (isText)
                        return sStr(sch, f);
                    uint64 n = 0;
                    return ts3().getServerVariableAsUInt64(sch, f, &n) == ERROR_ok ? QString::number(n) : QString();
                });
    return text;
}

void ExtraInfoModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    serverVarsAsked_.remove(sch);
    uptimeSeen_.remove(sch);
    for (auto it = asked_.begin(); it != asked_.end();)
        it = it.key().first == sch ? asked_.erase(it) : std::next(it);
}

void ExtraInfoModule::askAbout(uint64 sch, anyID client, bool connectionInfo, bool variables)
{
    constexpr qint64 kEveryMs = 30000;  // per client
    const qint64 now = prot::nowMs();
    const auto due = [now](qint64 at) { return now - at > kEveryMs; };
    const Asked last = asked_.value({sch, client});
    connectionInfo = connectionInfo && due(last.infoAt);
    variables = variables && due(last.varsAt);
    if (!connectionInfo && !variables)
        return;
    if (asked_.size() > 256)  // old entries are of no use: the table stays small
        for (auto it = asked_.begin(); it != asked_.end();)
            it = due(it->infoAt) && due(it->varsAt) ? asked_.erase(it) : std::next(it);
    Asked& a = asked_[{sch, client}];
    if (connectionInfo) {  // IP, connected time
        a.infoAt = now;
        a.infoPending = ts3().requestConnectionInfo(sch, client, nullptr) == ERROR_ok;
    }
    if (variables) {  // version, platform, total connections, first and last connection
        a.varsAt = now;
        a.varsPending = ts3().requestClientVariables(sch, client, nullptr) == ERROR_ok;
    }
}

void ExtraInfoModule::onConnectionInfo(uint64 sch, anyID client)
{
    const auto it = asked_.find({sch, client});
    if (it == asked_.end() || !it->infoPending)
        return;  // not asked by DOA
    it->infoPending = false;
    if (ts3().requestInfoUpdate)
        ts3().requestInfoUpdate(sch, PLUGIN_CLIENT, client);
}

void ExtraInfoModule::onClientUpdated(uint64 sch, anyID client)
{
    const auto it = asked_.find({sch, client});
    if (it == asked_.end() || !it->varsPending)
        return;
    it->varsPending = false;
    if (ts3().requestInfoUpdate)
        ts3().requestInfoUpdate(sch, PLUGIN_CLIENT, client);
}

void ExtraInfoModule::onServerUpdated(uint64 sch)
{
    uptimeSeen_[sch] = {sNum(sch, VIRTUALSERVER_UPTIME), prot::nowMs()};
}

}  // namespace doa
