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
#include "modules/channels/join_when_free.h"

#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/backup/backup_queue.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "modules/mass_actions/messaging.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"
#include "ui/tray_notify.h"

#include <QCheckBox>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <utility>

namespace doa {

namespace {
ServerState& st() { return Plugin::instance().state(); }
int channelInt(uint64 sch, uint64 cid, size_t flag)
{
    int v = 0;
    ts3().getChannelVariableAsInt(sch, cid, flag, &v);
    return v;
}
// an explicit family limit (an inherited one is not known here)
bool hasFamilyLimit(uint64 sch, uint64 cid)
{
    return channelInt(sch, cid, CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED) == 0 && channelInt(sch, cid, CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED) == 0;
}
QList<uint64> channelIds(uint64 sch)
{
    QList<uint64> out;
    uint64* ids = nullptr;
    if (ts3().getChannelList && ts3().getChannelList(sch, &ids) == ERROR_ok && ids) {
        for (uint64* p = ids; *p; ++p)
            out << *p;
        ts3().freeMemory(ids);
    }
    return out;
}
QHash<quint64, bool> subscribedChannels(uint64 sch)  // every channel -> subscribed
{
    QHash<quint64, bool> out;
    for (uint64 c : channelIds(sch))
        out.insert(c, channelInt(sch, c, CHANNEL_FLAG_ARE_SUBSCRIBED) != 0);
    return out;
}
}  // namespace

void JoinWhenFreeModule::init()
{
    tick_.setInterval(5000);
    onTimeout(tick_, this, [this] {
        const qint64 now = monoMs();
        for (const uint64 sch : pending_.keys()) {
            const Pending& p = pending_[sch];
            if (p.deadline && now >= p.deadline) {
                finish(sch, i18n("Join When Free for %1 ended: the time ran out.").arg(p.channelName));
                continue;
            }
            // my join power may have grown (new group) without any event: try again once a minute
            if (p.powerDenied && p.keepTryingPower && now - p.lastAttempt >= 60000)
                pending_[sch].powerDenied = false;
            evaluate(sch);
        }
        if (pending_.isEmpty())
            tick_.stop();
    });
}

void JoinWhenFreeModule::shutdown()
{
    tick_.stop();
    // the subscriptions go back, also when only the plugin stops
    for (auto it = pending_.begin(); it != pending_.end(); ++it)
        giveBackSubscriptions(it.key(), it.value());
    whenILeave_.clear();
    pending_.clear();  // an open password question is closed with the other DOA windows; its answer finds nothing
}

QList<MenuItemSpec> JoinWhenFreeModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Join When Free…"), QString(), true,
             [this](uint64 sch, uint64 channel) {
                 start(sch, channel);  // (menu handlers run after TeamSpeak's menu callback returned)
             }},
            {PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Cancel Join When Free"), QString(), false, [this](uint64 sch, uint64) {
                 if (pending_.contains(sch))
                     finish(sch, i18n("Join When Free for %1 was cancelled.").arg(pending_.value(sch).channelName));
                 else
                     printToTab(sch, i18n("No Join When Free is waiting on this server."));
             }}};
}

void JoinWhenFreeModule::start(uint64 sch, uint64 channel)
{
    if (!st().connected(sch))
        return;
    const ChannelInfo ch = st().channel(sch, channel);
    if (ch.name.isEmpty())
        return;
    if (st().myChannel(sch) == channel) {
        printToTab(sch, i18n("You are already in %1.").arg(ch.name));
        return;
    }
    const QString server = st().serverUid(sch);
    ModalDialog modal(mainWindowWidget());
    QDialog& d = modal.dialog();
    d.setObjectName(QStringLiteral("doa_join_when_free"));
    d.setWindowTitle(i18n("Join When Free - %1").arg(ch.name));
    auto* info = new QLabel(i18n("DOA Plugin waits until %1 has room and joins it at once.").arg(ch.name), &d);
    info->setTextFormat(Qt::PlainText);  // a channel name like "<b>x" is no markup
    info->setWordWrap(true);
    auto* timeout = new QSpinBox(&d);
    timeout->setObjectName(QStringLiteral("timeoutMinutes"));
    timeout->setRange(0, 24 * 60);
    timeout->setSuffix(i18n(" min"));
    timeout->setSpecialValueText(i18n("No time limit"));
    auto* waitPw = new QCheckBox(i18n("Wait until the password is removed (instead of entering it)"), &d);
    waitPw->setObjectName(QStringLiteral("waitPasswordRemoved"));
    waitPw->setVisible(ch.password);
    auto* keepPower = new QCheckBox(i18n("Keep trying until the join power is lowered (if mine is not enough)"), &d);
    keepPower->setObjectName(QStringLiteral("keepTryingPower"));
    auto* ok = new QPushButton(i18n("Start Waiting"), &d);
    ok->setObjectName(QStringLiteral("ok"));
    ok->setDefault(true);
    auto* cancel = new QPushButton(i18n("Cancel"), &d);
    cancel->setObjectName(QStringLiteral("cancel"));
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    auto* form = new QFormLayout;
    form->addRow(i18n("Give up after:"), timeout);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(&d);
    l->addWidget(info);
    l->addLayout(form);
    l->addWidget(waitPw);
    l->addWidget(keepPower);
    l->addLayout(buttons);
    if (!modal.run() || !st().connected(sch) || st().serverUid(sch) != server)
        return;  // (on another server by now the channel id is another channel's)
    if (st().myChannel(sch) == channel) {  // moved there while the dialog was open
        printToTab(sch, i18n("You are already in %1.").arg(ch.name));
        return;
    }

    Pending p;
    p.channel = channel;
    p.channelName = ch.name;
    p.waitPasswordRemoved = ch.password && waitPw->isChecked();
    p.keepTryingPower = keepPower->isChecked();
    if (timeout->value() > 0)
        p.deadline = monoMs() + qint64(timeout->value()) * 60000;
    if (pending_.contains(sch)) {
        printToTab(sch, i18n("Join When Free for %1 was replaced.").arg(pending_.value(sch).channelName));
        // the old wait ends (an open question closes); its subscriptions pass to the new one, which gives back what it
        // does not need
        std::swap(p.subscriptions, pending_[sch].subscriptions);
        p.subscriptions.restart();
        finish(sch, QString());
    }
    subscribe(sch, p);  // so the clients that count are known (given back when the wait ends)
    pending_.insert(sch, p);
    printToTab(sch, i18n("Join When Free: waiting for %1… (channel menu > Cancel Join When Free stops it)").arg(ch.name));
    tick_.start();
    evaluate(sch);
}

QSet<uint64> JoinWhenFreeModule::countedChannels(uint64 sch, uint64 channel)
{
    if (!hasFamilyLimit(sch, channel))
        return {channel};
    // one parent map from the cheap id calls (not the whole channel records)
    QHash<quint64, quint64> parentOf;
    for (uint64 c : channelIds(sch)) {
        uint64 parent = 0;
        ts3().getParentChannelOfChannel(sch, c, &parent);
        parentOf.insert(c, parent);
    }
    return channelFamily(channel, parentOf);
}

void JoinWhenFreeModule::subscribe(uint64 sch, Pending& p)
{
    const QSet<uint64> counted = countedChannels(sch, p.channel);
    const QHash<quint64, bool> all = subscribedChannels(sch);
    QList<uint64> ids = p.subscriptions.request(counted, all);
    if (!ids.isEmpty()) {
        ids << 0;
        ts3().requestChannelSubscribe(sch, ids.toVector().constData(), nullptr);
    }
    unsubscribe(sch, p.subscriptions.giveBack(counted, all));
}

void JoinWhenFreeModule::giveBackSubscriptions(uint64 sch, Pending& p)
{
    if (st().connected(sch))
        unsubscribe(sch, p.subscriptions.giveBack({}, subscribedChannels(sch)));
}

void JoinWhenFreeModule::unsubscribe(uint64 sch, QList<uint64> ids)
{
    const uint64 mine = st().myChannel(sch);
    if (ids.removeAll(mine))
        whenILeave_.insert(sch, mine);
    if (ids.isEmpty())
        return;
    ids << 0;
    ts3().requestChannelUnsubscribe(sch, ids.toVector().constData(), nullptr);
}

void JoinWhenFreeModule::unsubscribeWhatILeft(uint64 sch, uint64 left)
{
    if (!left || whenILeave_.value(sch) != left)
        return;
    whenILeave_.remove(sch);
    // subscribed to all channels meanwhile: this one is the user's too
    const QHash<quint64, bool> all = subscribedChannels(sch);
    for (auto it = all.cbegin(); it != all.cend(); ++it)
        if (it.key() != left && !it.value()) {
            unsubscribe(sch, {left});
            return;
        }
}

bool JoinWhenFreeModule::inFamily(uint64 sch, uint64 channel, uint64 root)
{
    for (int guard = 0; channel && guard < 64; ++guard) {
        if (channel == root)
            return true;
        uint64 parent = 0;
        if (ts3().getParentChannelOfChannel(sch, channel, &parent) != ERROR_ok)
            return false;
        channel = parent;
    }
    return false;
}

JoinTarget JoinWhenFreeModule::targetOf(uint64 sch, const Pending& p) const
{
    JoinTarget t;
    t.unlimited = channelInt(sch, p.channel, CHANNEL_FLAG_MAXCLIENTS_UNLIMITED) != 0;
    t.maxClients = channelInt(sch, p.channel, CHANNEL_MAXCLIENTS);
    t.familyUnlimited = !hasFamilyLimit(sch, p.channel);
    t.maxFamily = channelInt(sch, p.channel, CHANNEL_MAXFAMILYCLIENTS);
    t.password = channelInt(sch, p.channel, CHANNEL_FLAG_PASSWORD) != 0;
    t.passwordKnown = p.passwordKnown;
    t.joinPowerDenied = p.powerDenied;
    // clients in the channel and in its family (the channel and its sub-channels), counted per channel
    const auto count = [sch](uint64 channel) {
        int n = 0;
        anyID* clients = nullptr;
        if (ts3().getChannelClientList(sch, channel, &clients) == ERROR_ok && clients) {
            for (anyID* c = clients; *c; ++c)
                ++n;
            ts3().freeMemory(clients);
        }
        return n;
    };
    t.clients = count(p.channel);
    if (!t.familyUnlimited) {
        const QSet<uint64> family = countedChannels(sch, p.channel);
        for (uint64 c : family)
            t.familyClients += c == p.channel ? t.clients : count(c);
        if (family.contains(st().myChannel(sch)))
            --t.familyClients;  // from a sub-channel I only change places within the family
    }
    return t;
}

void JoinWhenFreeModule::evaluate(uint64 sch)
{
    auto it = pending_.find(sch);
    if (it == pending_.end() || !st().connected(sch))
        return;
    Pending& p = it.value();
    if (st().channel(sch, p.channel).name.isEmpty()) {
        finish(sch, i18n("Join When Free ended: %1 no longer exists.").arg(p.channelName));
        return;
    }
    if (st().myChannel(sch) == p.channel && !mass::visitingChannels(sch)) {
        joined(sch);  // Message All Channels ended here: there was no move of mine to see
        return;
    }
    subscribe(sch, p);  // the family limit or the sub-channels may have changed
    if (!p.attemptRc.isEmpty() || p.asking)
        return;  // an answer or a prompt is outstanding
    switch (joinWhenFree(targetOf(sch, p), p.waitPasswordRemoved, p.keepTryingPower)) {
    case JoinStep::JoinNow: {
        if (mass::visitingChannels(sch))
            break;  // it would take me out again a moment later; the tick tries again
        const qint64 now = monoMs();
        if (now - p.lastAttempt >= 2000 && now >= p.notBefore)
            attempt(sch);
        break;
    }
    case JoinStep::AskPassword: {
        p.asking = true;
        const QString name = p.channelName;
        const uint64 channel = p.channel;
        // asked without blocking (the wait may also end meanwhile: then the question closes); opened after the
        // current TeamSpeak callback returned
        after(0, [this, sch, name, channel] {
            auto it1 = pending_.find(sch);
            if (it1 == pending_.end() || it1->channel != channel || !it1->asking || it1->prompt)
                return;
            it1->prompt = askPasswordLater(mainWindowWidget(), name, this, [this, sch, name, channel](std::optional<QString> pw) {
                auto it2 = pending_.find(sch);
                if (it2 == pending_.end() || it2->channel != channel || !it2->asking)
                    return;  // ended or replaced meanwhile
                it2->prompt.clear();
                if (!pw) {
                    finish(sch, i18n("Join When Free for %1 was cancelled.").arg(name));
                    return;
                }
                it2->asking = false;
                it2->password = *pw;
                it2->passwordKnown = true;
                evaluate(sch);
            });
        }, this);
        break;
    }
    case JoinStep::WarnJoinPower:
        finish(sch, i18n("Join When Free for %1 stopped: your join power is not enough. (Choose \"Keep trying until the join power is lowered\" to wait for it.)")
                        .arg(p.channelName));
        break;
    case JoinStep::WaitForSpace:
    case JoinStep::WaitPasswordRemoved:
    case JoinStep::WaitJoinPower:
        break;
    }
}

void JoinWhenFreeModule::joined(uint64 sch)
{
    const auto it = pending_.find(sch);
    const QString name = it->channelName;
    giveBackSubscriptions(sch, it.value());
    const QPointer<QDialog> prompt = it->prompt;
    pending_.erase(it);
    if (prompt)
        prompt->close();  // joined by hand meanwhile: nothing to ask any more
    printToTab(sch, i18n("Joined %1 (Join When Free).").arg(name));
    playTeamSpeakSound(sch, QStringLiteral("channel_switched.wav"));
}

void JoinWhenFreeModule::attempt(uint64 sch)
{
    Pending& p = pending_[sch];
    IServerApi& api = Plugin::instance().api();
    p.attemptRc = api.createReturnCode();
    p.lastAttempt = monoMs();
    if (api.move(sch, st().me(sch), p.channel, p.passwordKnown ? p.password : QString(), p.attemptRc) != ERROR_ok)
        p.attemptRc.clear();
}

void JoinWhenFreeModule::onServerError(const ServerErrorEvent& ev)
{
    auto it = pending_.find(ev.sch);
    if (it == pending_.end() || it->attemptRc.isEmpty() || ev.returnCode.toUtf8() != it->attemptRc)
        return;
    Pending& p = it.value();
    p.attemptRc.clear();
    switch (ev.error) {
    case ERROR_ok:
        return;  // my move event ends the wait
    case ERROR_channel_maxclients_reached:
    case ERROR_channel_maxfamily_reached:
    case ERROR_client_is_flooding:  // (I sent a lot just now; the place is still worth a try)
        // Full although DOA counted a place (invisible clients, an inherited family limit) or someone was faster:
        // wait longer each time until someone actually leaves.
        p.backoffMs = nextJoinBackoffMs(p.backoffMs);
        p.notBefore = monoMs() + p.backoffMs;
        return;
    case ERROR_channel_invalid_password:
        p.passwordKnown = false;  // asked again
        printToTab(ev.sch, i18n("Wrong password for %1.").arg(p.channelName));
        break;
    case ERROR_channel_invalid_id:
        finish(ev.sch, i18n("Join When Free ended: %1 no longer exists.").arg(p.channelName));
        return;
    default:
        if (isPermissionError(ev.error, ev.failedPermissionId)) {
            p.powerDenied = true;
            break;
        }
        finish(ev.sch, i18n("Join When Free for %1 ended: %2").arg(p.channelName, ev.message));
        return;
    }
    evaluate(ev.sch);
}

void JoinWhenFreeModule::onClientMove(const ClientMoveEvent& ev)
{
    if (ev.clientId == st().me(ev.sch))
        unsubscribeWhatILeft(ev.sch, ev.oldChannel);
    const auto it = pending_.find(ev.sch);
    if (it == pending_.end())
        return;
    if (ev.clientId == st().me(ev.sch)) {
        if (ev.newChannel == it->channel && !mass::visitingChannels(ev.sch))
            joined(ev.sch);
        return;
    }
    // Only someone leaving the channel or one of its sub-channels can make room: a real chance, the back-off starts
    // over. Moves elsewhere on the server change nothing here (the 5 s tick covers the rest), and a client who only went
    // out of view (I unsubscribed from the channel) is still there.
    if (ev.kind == ClientMoveEvent::Subscription || !inFamily(ev.sch, ev.oldChannel, it->channel))
        return;
    it->backoffMs = 0;
    it->notBefore = 0;
    evaluate(ev.sch);  // maybe there is room now
}

void JoinWhenFreeModule::onChannelEdited(uint64 sch, uint64 channel)
{
    auto it = pending_.find(sch);
    if (it == pending_.end() || it->channel != channel)
        return;
    it->powerDenied = false;  // limits, password or join power may have changed: try again
    it->backoffMs = 0;
    it->notBefore = 0;
    if (it->asking && channelInt(sch, channel, CHANNEL_FLAG_PASSWORD) == 0) {
        it->asking = false;  // the password is gone: so is the question (its "cancelled" finds nobody asking)
        if (const QPointer<QDialog> prompt = it->prompt) {
            it->prompt.clear();
            prompt->close();
        }
    }
    evaluate(sch);
}

void JoinWhenFreeModule::onChannelDeleted(uint64 sch, uint64 channel, anyID, const QString&)
{
    if (pending_.contains(sch) && pending_.value(sch).channel == channel)
        finish(sch, i18n("Join When Free ended: %1 was deleted.").arg(pending_.value(sch).channelName));
}

void JoinWhenFreeModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    whenILeave_.remove(sch);
    const auto it = pending_.find(sch);
    if (it == pending_.end())
        return;
    const QString name = it->channelName;
    const QPointer<QDialog> prompt = it->prompt;
    pending_.erase(it);
    if (prompt)
        prompt->close();
    printToTab(sch, i18n("Join When Free for %1 ended: disconnected.").arg(name));  // the tab is still there
}

void JoinWhenFreeModule::finish(uint64 sch, const QString& note)
{
    const auto it = pending_.find(sch);
    if (it != pending_.end()) {
        giveBackSubscriptions(sch, it.value());
        const QPointer<QDialog> prompt = it->prompt;
        pending_.erase(it);
        if (prompt)
            prompt->close();  // its answer finds no wait any more
    }
    if (!note.isEmpty() && st().connected(sch))
        printToTab(sch, note);
}

}  // namespace doa
