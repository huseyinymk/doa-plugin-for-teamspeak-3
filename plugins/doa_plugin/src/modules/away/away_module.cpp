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
#include "modules/away/away_module.h"

#include "core/action_queue.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/mic_control.h"
#include "core/return_codes.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/json_fields.h"
#include "logic/mono_clock.h"
#include "logic/text_cut.h"
#include "logic/backup/backup_queue.h"
#include "logic/tools/uid.h"
#include "modules/protection/context.h"
#include "ui/away_page.h"
#include "ui/settings_window.h"

#include <QApplication>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wtsapi32.h>

namespace doa {

namespace {
const QString& awayKey()
{
    static const QString k = QString::fromLatin1("away");
    return k;
}
const QString& replyKey()
{
    static const QString k = QString::fromLatin1("autoReply");
    return k;
}

int idleSeconds()
{
    // test seam: the dev testkit sets this application property
    const QVariant o = qApp ? qApp->property("doa_idle_override_secs") : QVariant();
    if (o.isValid())
        return o.toInt();
    LASTINPUTINFO li{};
    li.cbSize = sizeof li;
    if (!GetLastInputInfo(&li))
        return 0;
    return static_cast<int>((GetTickCount() - li.dwTime) / 1000);
}

bool windowsLocked()
{
    const QVariant o = qApp ? qApp->property("doa_locked_override") : QVariant();
    if (o.isValid())
        return o.toBool();
    // The session's own lock state (a UAC prompt or Ctrl+Alt+Del screen is not "locked"); unknown = not locked.
    LPWSTR buf = nullptr;
    DWORD bytes = 0;
    if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfoEx, &buf, &bytes) || !buf)
        return false;
    bool locked = false;
    const auto* info = reinterpret_cast<const WTSINFOEXW*>(buf);
    if (bytes >= sizeof(WTSINFOEXW) && info->Level == 1)
        locked = info->Data.WTSInfoExLevel1.SessionFlags == WTS_SESSIONSTATE_LOCK;
    WTSFreeMemory(buf);
    return locked;
}

int selfInt(uint64 sch, size_t flag)
{
    int v = 0;
    ts3().getClientSelfVariableAsInt(sch, flag, &v);
    return v;
}

SelfState selfState(uint64 sch)
{
    SelfState s;
    s.away = selfInt(sch, CLIENT_AWAY) != 0;
    char* msg = nullptr;
    if (ts3().getClientSelfVariableAsString(sch, CLIENT_AWAY_MESSAGE, &msg) == ERROR_ok && msg) {
        s.awayMessage = QString::fromUtf8(msg);
        ts3().freeMemory(msg);
    }
    s.micMuted = selfInt(sch, CLIENT_INPUT_MUTED) != 0;
    s.speakersMuted = selfInt(sch, CLIENT_OUTPUT_MUTED) != 0;
    s.channel = Plugin::instance().state().myChannel(sch);
    return s;
}
}  // namespace

AwayConfig AwayModule::loadAway() { return AwayConfig::fromJson(prot::globalSection(awayKey())); }
AutoReplyConfig AwayModule::loadReply() { return AutoReplyConfig::fromJson(prot::globalSection(replyKey())); }

void AwayModule::save(const AwayConfig& a, const AutoReplyConfig& r)
{
    prot::saveGlobalSection(awayKey(), a.toJson());
    prot::saveGlobalSection(replyKey(), r.toJson());
    emit Hub::instance().protectionSettingsChanged();
}

uint64 AwayModule::afkChannel(const QString& serverUid)
{
    return jsonId(prot::serverSection(serverUid, awayKey()).value(QStringLiteral("afkChannel")));
}

void AwayModule::setAfkChannel(const QString& serverUid, uint64 channel)
{
    QJsonObject o = prot::serverSection(serverUid, awayKey());
    o[QStringLiteral("afkChannel")] = static_cast<double>(channel);
    prot::saveServerSection(serverUid, awayKey(), o);
}

bool AwayModule::remapAfkChannel(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    const uint64 now = oldToNew.value(afkChannel(serverUid), 0);
    if (!now)
        return false;
    setAfkChannel(serverUid, now);
    return true;
}

void AwayModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("away"), I18N_NOOP("Away and Auto Reply"), [] { return new AwayPage; }});
    if (!Plugin::instance().ready())
        return;
    away_ = loadAway();
    reply_ = loadReply();
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, [this] {
        away_ = loadAway();
        reply_ = loadReply();
        updatePolling();
    });
    poll_.setInterval(5000);
    onTimeout(poll_, this, [this] { poll(); });
    updatePolling();
    for (uint64 sch : connectedTabs())
        trackAway(sch);  // enabled while already away in TeamSpeak: away since now, as far as DOA knows
}

void AwayModule::shutdown()
{
    poll_.stop();
    // plugin switched off while away: give back what DOA changed (mute, away status)
    for (uint64 sch : changes_.keys())
        if (Plugin::instance().state().connected(sch))
            restore(sch);
    changes_.clear();
    reconnecting_.clear();
    active_ = manual_ = false;
    moves_.clear();
}

void AwayModule::updatePolling()
{
    // Not away: idle time and the lock state matter, with Auto Away / On Lock. Away: the poll ends an automatic away and
    // keeps {duration} current; set by hand with a fixed message there is nothing to do.
    const bool needed = active_ ? !manual_ || away_.message.contains(QLatin1String("{duration}")) : away_.autoAway || away_.onLock;
    if (needed && !poll_.isActive())
        poll_.start();
    else if (!needed)
        poll_.stop();
}

void AwayModule::onTalkStatusChange(uint64 sch, int status, bool, anyID client)
{
    // Speaking is activity too (voice activation), but only when it is heard: a muted microphone also reports the TV or
    // somebody else in the room, and DOA's own mute ends a transmission. Neither may end an away and unmute it.
    if (status == STATUS_TALKING_WHILE_DISABLED || (status != STATUS_TALKING && active_))
        return;
    if (client == Plugin::instance().state().me(sch))
        lastTalkMs_ = monoMs();
}

QString AwayModule::awayMessage() const
{
    return leftWhole(fillAwayMessage(away_.message, since_, (monoMs() - sinceMono_) / 1000), TS3_MAX_SIZE_AWAY_MESSAGE);
}

void AwayModule::onClientUpdated(uint64 sch, anyID client)
{
    if (client != Plugin::instance().state().me(sch))
        return;
    trackAway(sch);  // my away status may have changed (TeamSpeak's own away too)
    // After a reconnect the status is the new connection's until reconnected() looked, not something I did.
    if (const auto it = changes_.find(sch); it != changes_.end() && !reconnecting_.contains(sch))
        noteMyDoing(*it, selfState(sch));
}

AwayPeriods::Start AwayModule::nowStart() const { return {QDateTime::currentDateTime(), monoMs()}; }

void AwayModule::trackAway(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch) || prot::isForeignTab(sch))
        return;
    // DOA's own away starts its period in setActive
    if (periods_.update(sch, selfInt(sch, CLIENT_AWAY) != 0, nowStart()) && !active_)
        gate_.newAwayPeriod();
}

QList<MenuItemSpec> AwayModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Set Away / Back"), QString(), false, [this](uint64, uint64) { toggle(); }}};
}

QList<HotkeySpec> AwayModule::hotkeys() const { return {{QStringLiteral("doa_away_toggle"), I18N_NOOP("DOA Plugin: Set Away / Back")}}; }

void AwayModule::onHotkey(const QString& keyword)
{
    if (keyword == QLatin1String("doa_away_toggle"))
        toggle();
}

void AwayModule::toggle()
{
    if (active_)
        setActive(false, false);
    else
        setActive(true, true);
}

QList<uint64> AwayModule::connectedTabs() const
{
    QList<uint64> out;
    uint64* handlers = nullptr;
    if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
        return out;
    ServerState& st = Plugin::instance().state();
    for (uint64* p = handlers; *p; ++p)
        if (st.connected(*p) && !prot::isForeignTab(*p))
            out << *p;
    ts3().freeMemory(handlers);
    return out;
}

QList<uint64> AwayModule::tabsInScope() const
{
    QList<uint64> out;
    for (uint64 sch : connectedTabs())
        if (away_.scope.appliesTo(Plugin::instance().state().serverUid(sch)))
            out << sch;
    return out;
}

void AwayModule::poll()
{
    AwayInputs in;
    in.idleSecs = away_.autoAway ? effectiveIdleSecs(idleSeconds(), lastTalkMs_, monoMs()) : 0;
    in.locked = away_.onLock && windowsLocked();  // the session query only when it matters
    in.manual = manual_;
    if (!active_) {
        const QList<uint64> tabs = tabsInScope();
        for (uint64 sch : tabs)
            trackAway(sch);  // in case TeamSpeak sent no update for my own away
        in.alreadyAwayByHand = !tabs.isEmpty() && std::all_of(tabs.cbegin(), tabs.cend(), [](uint64 sch) { return selfInt(sch, CLIENT_AWAY) != 0; });
    }
    const bool want = shouldBeAway(away_, in);
    if (want && !active_)
        setActive(true, false);
    else if (!want && active_ && !manual_)
        setActive(false, false);
    // keep {duration} current (once a minute), but never over a message the user wrote meanwhile
    if (active_ && away_.message.contains(QLatin1String("{duration}")) && monoMs() - lastMessageUpdate_ >= 60000) {
        lastMessageUpdate_ = monoMs();
        const QString msg = awayMessage();
        for (auto it = changes_.begin(); it != changes_.end(); ++it) {
            if (!it->away || reconnecting_.contains(it.key()) || !Plugin::instance().state().connected(it.key()) || awayTaken(*it, selfState(it.key())))
                continue;
            if (ts3().setClientSelfVariableAsString(it.key(), CLIENT_AWAY_MESSAGE, msg.toUtf8().constData()) == ERROR_ok) {
                ts3().flushClientSelfUpdates(it.key(), nullptr);
                it->message = msg;
            }
        }
    }
}

void AwayModule::setActive(bool on, bool manual)
{
    if (on == active_)
        return;
    if (on)
        for (uint64 sch : connectedTabs())
            trackAway(sch);  // in case TeamSpeak sent no update for my own away
    const bool wasManual = manual_;
    active_ = on;
    manual_ = on && manual;
    if (on) {
        since_ = QDateTime::currentDateTime();
        sinceMono_ = lastMessageUpdate_ = monoMs();
        if (!periods_.anywhere())  // away somewhere already (TeamSpeak's own away): the same period goes on
            gate_.newAwayPeriod();
        const QList<uint64> tabs = tabsInScope();
        for (uint64 sch : tabs)
            applyTo(sch);
        logInfo(id(), manual ? QStringLiteral("Away (set by hand)") : QStringLiteral("Away (idle or locked)"));
        if (manual)
            printToTab(tabs.isEmpty() && !connectedTabs().isEmpty()
                           ? i18n("Away does nothing here: no connected server is chosen in the Away settings.")
                           : i18n("You are away now (Set Away / Back again to come back)."));
        else if (!tabs.isEmpty())
            printToTab(i18n("You are away now."));
    } else {
        bool tell = connectedTabs().isEmpty() && (wasManual || !changes_.isEmpty());
        for (uint64 sch : changes_.keys())
            if (Plugin::instance().state().connected(sch) && restore(sch))  // the others keep their record: undone when they reconnect
                tell = true;
        logInfo(id(), QStringLiteral("Back"));
        if (tell)
            printToTab(i18n("Welcome back: away is off."));
    }
    updatePolling();
}

void AwayModule::moveMe(uint64 sch, uint64 channel, bool toAfk)
{
    // with a return code of DOA's: a refusal is reported in DOA's words (TeamSpeak does not print it then)
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    const unsigned e = api.move(sch, Plugin::instance().state().me(sch), channel, QString(), rc);
    if (e == ERROR_ok)
        moves_.insert(rc, {sch, toAfk});
    else
        moveFailed(sch, toAfk, errorText(e));
}

void AwayModule::moveFailed(uint64 sch, bool toAfk, const QString& why)
{
    if (toAfk && changes_.contains(sch))
        changes_[sch].moved = false;  // nothing to undo when coming back
    printToTab(sch, (toAfk ? i18n("Away: could not move you to the AFK channel (%1).") : i18n("Could not move you back to your channel (%1).")).arg(why));
}

void AwayModule::onServerError(const ServerErrorEvent& ev)
{
    const auto it = moves_.find(ev.returnCode.toUtf8());
    if (it == moves_.end())
        return;
    const auto [sch, toAfk] = it.value();
    moves_.erase(it);
    if (ev.error != ERROR_ok)
        moveFailed(sch, toAfk, isPermissionError(ev.error, ev.failedPermissionId) ? i18n("you are not allowed to move there") : ev.message);
}

void AwayModule::applyTo(uint64 sch, const AwayChanges& carried)
{
    if (changes_.contains(sch))
        return;
    ServerState& st = Plugin::instance().state();
    const uint64 afk = afkChannel(st.serverUid(sch));
    const SelfState now = selfState(sch);
    AwayChanges m = carryOver(carried, planAway(away_, now, afk), now);
    m.serverUid = st.serverUid(sch);
    if (m.away) {
        m.message = awayMessage();
        ts3().setClientSelfVariableAsInt(sch, CLIENT_AWAY, AWAY_ZZZ);
        ts3().setClientSelfVariableAsString(sch, CLIENT_AWAY_MESSAGE, m.message.toUtf8().constData());
        periods_.restart(sch, {since_, sinceMono_});
    }
    if (m.speakers)
        ts3().setClientSelfVariableAsInt(sch, CLIENT_OUTPUT_MUTED, 1);
    if (m.away || m.speakers)
        ts3().flushClientSelfUpdates(sch, nullptr);
    // the microphone is shared with Recording Alert: DOA's mute ends only when neither needs it
    if (m.mic)
        micArbiter(sch).acquire(QStringLiteral("away"));
    else if (carried.mic)
        micArbiter(sch).release(QStringLiteral("away"));
    changes_.insert(sch, m);
    if (m.moved)
        moveMe(sch, afk, true);
}

bool AwayModule::restore(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    AwayChanges made = changes_.take(sch);
    if (made.serverUid != st.serverUid(sch))
        made.moved = false;  // another server now: its channels are others
    if (made.mic)
        micArbiter(sch).release(QStringLiteral("away"));
    const SelfState now = selfState(sch);
    const RestorePlan r = restoreFor(made, now, afkChannel(st.serverUid(sch)), away_.returnToChannel);
    const bool stays = now.away && !r.unaway;  // set in TeamSpeak, before DOA or over it
    if (stays)
        printToTab(sch, i18n("Your own away message stays: you are still away in TeamSpeak."));
    if (r.unaway) {
        ts3().setClientSelfVariableAsInt(sch, CLIENT_AWAY, AWAY_NONE);
        ts3().setClientSelfVariableAsString(sch, CLIENT_AWAY_MESSAGE, "");
        periods_.update(sch, false);
    }
    if (r.unmuteSpeakers)
        ts3().setClientSelfVariableAsInt(sch, CLIENT_OUTPUT_MUTED, 0);
    if (r.unaway || r.unmuteSpeakers)
        ts3().flushClientSelfUpdates(sch, nullptr);
    if (r.returnTo && !st.channel(sch, r.returnTo).name.isEmpty())
        moveMe(sch, r.returnTo, false);
    return !stays;
}

void AwayModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        // Keep what DOA changed: an auto-reconnect brings the same tab back and coming back must still undo it. Moves of
        // this tab will not be answered any more.
        periods_.forget(sch);
        forgetTab(moves_, sch);
        if (changes_.contains(sch))
            reconnecting_.insert(sch);
        return;
    }
    if (status == STATUS_CONNECTION_ESTABLISHED && !prot::isForeignTab(sch) && (active_ || changes_.contains(sch)))
        after(2000, [this, sch] { reconnected(sch); }, this);
}

void AwayModule::reconnected(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch))
        return;  // dropped again: the next connection comes here too
    reconnecting_.remove(sch);
    const QString server = st.serverUid(sch);
    const bool wanted = active_ && away_.scope.appliesTo(server);
    const auto it = changes_.find(sch);
    if (it == changes_.end()) {
        if (wanted)
            applyTo(sch);
        return;
    }
    if (it->serverUid != server) {
        // The tab connected to another server: TeamSpeak may have kept the mutes and the away status on the tab.
        if (wanted) {
            const AwayChanges old = changes_.take(sch);
            applyTo(sch, old);
        } else {
            restore(sch);
        }
        return;
    }
    if (!active_) {
        restore(sch);  // I came back while the tab had no connection
        return;
    }
    if (!wanted)
        return;
    // reconnected while away: put DOA's changes back if the new connection lost them (not what the user took over)
    AwayChanges& m = it.value();
    const bool setAway = m.away && !m.taken && selfInt(sch, CLIENT_AWAY) == 0;
    const bool muteSpeakers = m.speakers && selfInt(sch, CLIENT_OUTPUT_MUTED) == 0;
    if (setAway) {
        m.message = awayMessage();
        ts3().setClientSelfVariableAsInt(sch, CLIENT_AWAY, AWAY_ZZZ);
        ts3().setClientSelfVariableAsString(sch, CLIENT_AWAY_MESSAGE, m.message.toUtf8().constData());
    }
    if (muteSpeakers) {
        m.speakersSeen = false;
        ts3().setClientSelfVariableAsInt(sch, CLIENT_OUTPUT_MUTED, 1);
    }
    if (setAway || muteSpeakers)
        ts3().flushClientSelfUpdates(sch, nullptr);
    if (m.away && !m.taken)
        periods_.restart(sch, {since_, sinceMono_});  // away since I went away, not since the reconnect
    if (m.mic)
        micArbiter(sch).reapply();
}

void AwayModule::onChatMessage(const ChatMessage& m)
{
    if (m.mine || !reply_.enabled || prot::isForeignTab(m.sch) || (m.kind != ChatMessage::Private && m.kind != ChatMessage::Poke))
        return;
    ServerState& st = Plugin::instance().state();
    const MyConnections conns = prot::myConnections();
    AutoReplyInput in;
    in.poke = m.kind == ChatMessage::Poke;
    in.fromMyself = conns.isMyClient(m.sch, m.from) || conns.isMyIdentity(m.sch, m.fromUid);
    // ServerQuery clients are usually invisible (their client type cannot be read); their "UID" is the login name
    in.fromQuery = st.isQuery(m.sch, m.from) || !isValidUid(m.fromUid);
    in.blocked = m.blocked;
    in.trusted = prot::isTrusted(m.sch, m.from, m.fromUid);
    // Away is what the sender sees on this server: not DOA's away on another server, nor one I ended in TeamSpeak.
    trackAway(m.sch);  // a new away period (TeamSpeak's own away) starts "once per away" over
    const std::optional<AwayPeriods::Start> awaySince = periods_.since(m.sch);
    const bool away = awaySince.has_value();
    QString text = autoReplyText(reply_, away, in);
    if (text.isEmpty() || !gate_.allow(m.fromUid.isEmpty() ? m.fromName : m.fromUid, monoMs(), reply_.oncePerAway && away))
        return;
    const AwayPeriods::Start since = awaySince.value_or(nowStart());
    text = fillAwayMessage(text, since.time, (monoMs() - since.mono) / 1000, {{QStringLiteral("nickname"), m.fromName}});
    const uint64 sch = m.sch;
    const anyID to = m.from;
    // never send from inside TeamSpeak's message callback
    after(0, [sch, to, text] {
        if (!Plugin::instance().state().connected(sch))
            return;
        IServerApi& api = Plugin::instance().api();
        api.sendPrivate(sch, to, text, QByteArray());
    }, this);
}

}  // namespace doa
