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
#include "modules/protection/channel_guard.h"

#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/protection/guard_decision.h"
#include "logic/protection/guard_tabs.h"
#include "modules/protection/auto_sender.h"
#include "modules/protection/context.h"

#include <QScopedValueRollback>

#include <algorithm>

namespace doa {

bool ChannelGuard::isEntering(const ClientMoveEvent& ev)
{
    if (ev.newChannel == 0 || ev.newChannel == ev.oldChannel)
        return false;
    // Move = joined on their own (or connected straight into the channel); Moved = someone moved them.
    return ev.kind == ClientMoveEvent::Move || ev.kind == ClientMoveEvent::Moved;
}

bool ChannelGuard::handleJoin(const ClientMoveEvent& ev, const GuardRule& rule, bool enforcing)
{
    ServerState& st = Plugin::instance().state();
    const uint64 sch = ev.sch;
    const anyID me = st.me(sch);
    const ClientInfo c = st.client(sch, ev.clientId);
    const MyConnections conns = prot::myConnections();
    // Moves made by any of my tabs on this server (or by this plugin) are mine; my own identity in another tab is me.
    const bool movedByMe = prot::movedByMe(sch, ev.clientId, ev.newChannel, ev.kind == ClientMoveEvent::Moved ? ev.moverId : 0, conns);
    const bool joinerIsMe = ev.clientId == me || conns.isMyClient(sch, ev.clientId) || conns.isMyIdentity(sch, c.uid);
    // A client brought in by a trusted mover (e.g. a server admin) counts as trusted too.
    const bool moverTrusted = ev.kind == ClientMoveEvent::Moved && ev.moverId && ev.moverId != me && prot::isTrusted(sch, ev.moverId, ev.moverUid);
    const bool trusted = moverTrusted || prot::isTrusted(sch, ev.clientId);
    const auto action = guardDecision(rule, joinerIsMe, c.isQuery, movedByMe, trusted);

    const uint64 guarded = ev.newChannel;
    const QString key = c.uid.isEmpty() ? QString::number(ev.clientId) : c.uid;
    const QString hereKey = QStringLiteral("%1|%2|%3").arg(QString::number(sch), QString::number(guarded), key);
    if (!action || !guardActsHere(*action, enforcing)) {
        waiting_.remove(hereKey);  // e.g. I brought them in myself this time: they may stay
        return false;  // another of my tabs in this channel moves / kicks / messages
    }
    const QString chName = prot::channelName(sch, guarded);
    const qint64 now = prot::nowMs();
    const anyID client = ev.clientId;
    const QString uid = c.uid;

    if (enforcing && rule.escalate && ev.kind == ClientMoveEvent::Move && !afterPause_) {  // (not for being moved in by somebody else)
        repeats_.configure(std::max(1, rule.escalateCount), qint64(std::max(1, rule.escalateMinutes)) * 60000);
        if (repeats_.hit(hereKey, now)) {
            repeats_.reset(hereKey);
            const QString reason = rule.escalateReason;
            send(sch, [label = label_, nick = c.nickname](const QString& error) { return i18n("%1: could not kick %2 from the server: %3").arg(i18n(label), nick, error); },
                 [sch, client, uid, reason](const QByteArray& rc) {
                if (prot::someoneElse(sch, client, uid))
                    return kAutoSkipped;
                return Plugin::instance().api().kickServer(sch, client, reason, rc);
            },
                 [this, ev, rule, action, c] {
                // I may not kick from the server: at least out of the channel, as always (and the refusal is told)
                ServerState& now = Plugin::instance().state();
                if (now.channelOf(ev.sch, ev.clientId) == ev.newChannel && now.uid(ev.sch, ev.clientId) == c.uid)
                    apply(ev, rule, *action, c);
                return false;
            });
            logInfo(label_, QStringLiteral("%1 kept joining %2: asking the server to kick them").arg(c.nickname, chName));
            return true;
        }
    }

    if (*action != GuardAction::MuteLocal && *action != GuardAction::WarnOnly && braked(ev, hereKey, c, chName))
        return true;
    apply(ev, rule, *action, c);
    if (enforcing && messageLimit_.allow(key, now))
        prot::sendNotify(owner_, label_, sch, client, rule.message, {{QStringLiteral("nickname"), c.nickname}, {QStringLiteral("channel"), chName}});
    return true;
}

void ChannelGuard::apply(const ClientMoveEvent& ev, const GuardRule& rule, GuardAction action, const ClientInfo& c)
{
    const uint64 sch = ev.sch, guarded = ev.newChannel;
    const anyID client = ev.clientId;
    const QString uid = c.uid, chName = prot::channelName(sch, guarded);
    const uint64 defaultCh = prot::defaultChannel(sch);
    switch (action) {
    case GuardAction::MoveBack:
        moveTo(sch, client, uid, c.nickname, guarded, ev.oldChannel ? ev.oldChannel : defaultCh, defaultCh);
        break;
    case GuardAction::MoveDefault:
        moveTo(sch, client, uid, c.nickname, guarded, defaultCh);
        break;
    case GuardAction::MoveTo:
        moveTo(sch, client, uid, c.nickname, guarded, prot::channelExists(sch, rule.targetChannel) ? rule.targetChannel : defaultCh, defaultCh);
        break;
    case GuardAction::KickChannel: {
        const QString reason = rule.kickReason;
        send(sch, [label = label_, nick = c.nickname, chName](const QString& error) { return i18n("%1: could not kick %2 from %3: %4").arg(i18n(label), nick, chName, error); },
             [sch, client, uid, guarded, reason](const QByteArray& rc) {
            uint64 where = 0;
            ts3().getChannelOfClient(sch, client, &where);
            if (where != guarded || (!uid.isEmpty() && Plugin::instance().state().client(sch, client).uid != uid))
                return kAutoSkipped;  // gone from the channel by now
            return Plugin::instance().api().kickChannel(sch, client, reason, rc);
        });
        break;
    }
    case GuardAction::MuteLocal: {
        const auto it = std::find_if(muted_.begin(), muted_.end(), [&](const Muted& m) { return m.sch == sch && m.client == client; });
        if (it != muted_.end() && (it->uid.isEmpty() || uid.isEmpty() || it->uid == uid)) {
            *it = {this, sch, client, guarded, uid, it->seen};  // muted by a guard already, maybe in the channel they come from
            break;
        }
        if (it != muted_.end())
            muted_.erase(it);  // somebody else, who had this ID and left unseen
        // A client you muted yourself stays yours: we neither record nor later unmute them.
        int alreadyMuted = 0;
        ts3().getClientVariableAsInt(sch, client, CLIENT_IS_MUTED, &alreadyMuted);
        if (!alreadyMuted) {
            setMuted(sch, client, true);
            muted_.append({this, sch, client, guarded, uid});
        }
        break;
    }
    case GuardAction::WarnOnly:
        break;
    }
    logInfo(label_, QStringLiteral("%1 entered %2: %3").arg(c.nickname, chName, guardActionLabel(action)));
}

bool ChannelGuard::braked(const ClientMoveEvent& ev, const QString& key, const ClientInfo& c, const QString& channelName)
{
    const uint64 sch = ev.sch;
    const AntiMoveBrake::Result result = brake_.onReturn(key, prot::nowMs());
    if (result == AntiMoveBrake::Return) {
        waiting_.remove(key);
        return false;
    }
    waiting_.insert(key, ev);
    if (result == AntiMoveBrake::Paused)
        return true;
    printToTab(sch, i18n("%1: %2 came back into %3 more than %4 times in 30 seconds (another bot or plugin?). The next try is in %5 seconds.")
                        .arg(i18n(label_), c.nickname, channelName, QString::number(kBrakeCount), QString::number(kBrakePauseMs / 1000)));
    logInfo(label_, QStringLiteral("%1 keeps coming back into %2: waiting %3 s").arg(c.nickname, channelName, QString::number(kBrakePauseMs / 1000)));
    after(kBrakePauseMs, [this, key, uid = c.uid] {
        brake_.reset(key);  // (the timer may fire a little before the pause is over)
        if (!waiting_.contains(key))
            return;
        const ClientMoveEvent last = waiting_.take(key);
        ServerState& st = Plugin::instance().state();
        if (!st.connected(last.sch) || st.channelOf(last.sch, last.clientId) != last.newChannel || st.uid(last.sch, last.clientId) != uid)
            return;
        QScopedValueRollback<bool> again(afterPause_, true);
        owner_->onClientMove(last);  // still there: as if they came in now (with the rules as they are now)
    }, owner_);
    return true;
}

void ChannelGuard::moveTo(uint64 sch, anyID client, const QString& uid, const QString& nick, uint64 guarded, uint64 channel, uint64 fallback)
{
    if (channel == 0 || channel == guarded) {
        if (errorLimit_.allow(QStringLiteral("nowhere|%1|%2").arg(sch).arg(channel == 0), prot::nowMs()))
            printToTab(sch, (channel ? i18n("%1: nowhere to move %2 (the target is the protected channel itself).")
                                     : i18n("%1: nowhere to move %2 (no default channel was found on this server)."))
                                .arg(i18n(label_), nick));
        return;
    }
    send(sch,
         [label = label_, nick, to = prot::channelName(sch, channel)](const QString& error) { return i18n("%1: could not move %2 to %3: %4").arg(i18n(label), nick, to, error); },
         [sch, client, uid, guarded, channel](const QByteArray& rc) {
        // sent later when paced: only while the client is still the same one, in the guarded channel
        uint64 where = 0;
        ts3().getChannelOfClient(sch, client, &where);
        if (where != guarded || (!uid.isEmpty() && Plugin::instance().state().client(sch, client).uid != uid))
            return kAutoSkipped;
        return Plugin::instance().api().move(sch, client, channel, QString(), rc);
    },
         [this, sch, client, uid, nick, guarded, channel, fallback] {
        if (fallback == 0 || fallback == channel || fallback == guarded)
            return false;
        moveTo(sch, client, uid, nick, guarded, fallback);
        return true;
    });
}

void ChannelGuard::send(uint64 sch, std::function<QString(const QString& error)> failure, std::function<unsigned(const QByteArray& rc)> cmd,
                        std::function<bool()> otherwise)
{
    // `this` lives as long as the owning module; the AutoSender drops the answer once that module is gone or disabled.
    AutoSender::instance().send(owner_, sch, std::move(cmd), [this, sch, failure = std::move(failure), otherwise = std::move(otherwise)](unsigned error, const QString& message) {
        if (error == ERROR_ok || error == ERROR_client_invalid_id)
            return;  // done, or the client left in the meantime
        if (error != ERROR_client_is_flooding && otherwise && otherwise())
            return;
        if (errorLimit_.allow(QString::number(sch) + QLatin1Char('|') + message, prot::nowMs()))
            printToTab(sch, failure(message));
    });
}

void ChannelGuard::setMuted(uint64 sch, anyID client, bool muted)
{
    // temporary: TeamSpeak keeps no mute of ours in its contacts when they leave the server while muted
    const anyID ids[2] = {client, 0};
    if (muted)
        ts3().requestMuteClientsTemporary(sch, ids, nullptr);
    else
        ts3().requestUnmuteClientsTemporary(sch, ids, nullptr);
}

void ChannelGuard::trackMove(const ClientMoveEvent& ev)
{
    for (int i = muted_.size() - 1; i >= 0; --i) {
        const Muted m = muted_.at(i);
        if (m.by != this || m.sch != ev.sch || m.client != ev.clientId)
            continue;
        if (ev.kind == ClientMoveEvent::Subscription && ev.newChannel == 0) {
            muted_[i].seen = false;  // only out of my view (unsubscribed): still in the channel, the record stays
            continue;
        }
        const QString uid = Plugin::instance().state().client(ev.sch, ev.clientId).uid;
        if (!m.uid.isEmpty() && !uid.isEmpty() && uid != m.uid) {
            muted_.removeAt(i);  // a newcomer with the ID of a client who left unseen: not ours to unmute
            continue;
        }
        if (ev.newChannel == m.channel) {
            if (ev.kind == ClientMoveEvent::Subscription)
                setMuted(ev.sch, ev.clientId, true);  // in view again: TeamSpeak dropped the temporary mute
            continue;
        }
        if (ev.newChannel == 0) {
            muted_.removeAt(i);
            continue;
        }
        // still on the server: lift our mute, but not before the other guard has seen this move too
        muted_[i].left = true;
        after(0, [this] { releaseMutesIf([](const Muted& r) { return r.left; }); }, owner_);
    }
}

void ChannelGuard::clientUpdated(uint64 sch, anyID client, const std::function<GuardRule(uint64, uint64)>& ruleNow)
{
    for (int i = muted_.size() - 1; i >= 0; --i) {
        Muted& m = muted_[i];
        if (m.by != this || m.sch != sch || m.client != client || m.left)
            continue;
        int now = 0;
        if (ts3().getClientVariableAsInt(sch, client, CLIENT_IS_MUTED, &now) != ERROR_ok)
            continue;
        if (now)
            m.seen = true;
        else if (m.seen)
            muted_.removeAt(i);
    }
    releaseMutesIf([&](const Muted& m) { return m.sch == sch && m.client == client && !m.left && isOver(m, ruleNow(m.sch, m.channel)); });
}

void ChannelGuard::releaseMutesIf(const std::function<bool(const Muted&)>& over)
{
    for (int i = muted_.size() - 1; i >= 0; --i) {
        const Muted m = muted_.at(i);
        if (m.by != this || !over(m))
            continue;
        muted_.removeAt(i);
        setMuted(m.sch, m.client, false);
    }
}

void ChannelGuard::releaseMutes(uint64 sch, uint64 channel)
{
    releaseMutesIf([&](const Muted& m) { return m.sch == sch && m.channel == channel; });
}

void ChannelGuard::recheckMutes(const std::function<GuardRule(uint64, uint64)>& ruleNow)
{
    releaseMutesIf([&](const Muted& m) { return isOver(m, ruleNow(m.sch, m.channel)); });
}

bool ChannelGuard::isOver(const Muted& m, const GuardRule& ruleNow)
{
    return !ruleNow.enabled || ruleNow.action != GuardAction::MuteLocal || (ruleNow.exemptTrusted && prot::isTrusted(m.sch, m.client, m.uid));
}

void ChannelGuard::releaseAllMutes()
{
    releaseMutesIf([](const Muted&) { return true; });
}

ChannelGuard::~ChannelGuard()
{
    muted_.erase(std::remove_if(muted_.begin(), muted_.end(), [this](const Muted& m) { return m.by == this; }), muted_.end());
}

void ChannelGuard::forgetServer(uint64 sch)
{
    muted_.erase(std::remove_if(muted_.begin(), muted_.end(), [this, sch](const Muted& m) { return m.by == this && m.sch == sch; }), muted_.end());
    const QString tab = QString::number(sch) + QLatin1Char('|');
    brake_.forget(tab);
    for (auto it = waiting_.begin(); it != waiting_.end();)
        it = it.key().startsWith(tab) ? waiting_.erase(it) : std::next(it);
}

}  // namespace doa
