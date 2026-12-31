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
#include "modules/backup/channel_recreator.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"

#include <algorithm>

namespace doa {

namespace {
constexpr int kPermChunk = 50;
constexpr int kMinFloodGapMs = 250, kMaxFloodGapMs = 3000;  // after a flood error: slower, up to this

QString notConnected() { return I18N_NOOP("not connected to the server any more"); }

ServerState& st() { return Plugin::instance().state(); }
IServerApi& api() { return Plugin::instance().api(); }

unsigned iconPermissionId(uint64 sch)
{
    unsigned id = 0;
    if (!ts3().getPermissionIDByName || ts3().getPermissionIDByName(sch, "i_icon_id", &id) != ERROR_ok)
        return 0;
    return id;
}
}  // namespace

ChannelRecreator::ChannelRecreator(uint64 sch, const QString& serverUid, QList<Item> items, RecreateContext context,
                                   std::function<void(const Result&)> done, QObject* parent)
    : QObject(parent), sch_(sch), serverUid_(serverUid), items_(std::move(items)), context_(std::move(context)), done_(std::move(done))
{
}

void ChannelRecreator::start() { next(); }

bool ChannelRecreator::sameServer() const { return st().connected(sch_) && st().serverUid(sch_) == serverUid_; }

void ChannelRecreator::stopTimeout()
{
    // stopped first: a timeout that is already due must not fire for the next item
    if (timeout_) {
        timeout_->stop();
        timeout_->deleteLater();
    }
    timeout_ = nullptr;
}

void ChannelRecreator::armTimeout(std::function<void()> onTimeout)
{
    stopTimeout();
    timeout_ = after(answerTimeoutMs_, std::move(onTimeout), this);
}

void ChannelRecreator::paced(int ms, std::function<void()> fn)
{
    const bool nothingFollows = permQueue_.isEmpty() && index_ + 1 >= items_.size();
    if (ms <= 0 || nothingFollows) {
        fn();
        return;
    }
    after(ms, [this, item = index_, fn = std::move(fn)] {
        if (index_ == item)  // else moved on meanwhile
            fn();
    }, this);
}

void ChannelRecreator::slowDown()
{
    gapMs_ = std::max(gapMs_, std::clamp(gapMs_ * 2, kMinFloodGapMs, kMaxFloodGapMs));  // never faster than the user's gap
}

void ChannelRecreator::next()
{
    stopTimeout();
    createRc_.clear();
    permRc_.clear();
    permsSent_.clear();
    permQueue_.clear();
    newId_ = 0;
    // A loop, not recursion: when a parent fails, all of its sub-channels fail here at once.
    for (;;) {
        if (!sameServer()) {
            for (int i = index_ + 1; i < items_.size(); ++i)
                result_.failures << QStringLiteral("%1 (%2)").arg(items_.at(i).s.name, i18n(notConnected()));
            finish();
            return;
        }
        if (cancelled_) {
            stopFrom(index_ + 1);
            return;
        }
        if (++index_ >= items_.size()) {
            finish();
            return;
        }
        const ChannelSnapshot& s = items_.at(index_).s;
        QString error;
        if (s.parent && failedOld_.contains(s.parent) && !parentFor(s, context_))  // (else: made again by hand meanwhile)
            error = I18N_NOOP("its parent channel could not be created");
        else if (sendCreate(&error))
            return;  // the server's answer continues
        recordFailure(error);
    }
}

void ChannelRecreator::readTree()
{
    QHash<uint64, QPair<uint64, QString>> tree;
    for (const ChannelInfo& c : st().channels(sch_))
        tree.insert(c.id, {c.parent, c.name});
    context_.existing.clear();
    parentNow_.clear();
    for (auto it = tree.cbegin(); it != tree.cend(); ++it) {
        context_.existing.insert(it.key());
        parentNow_.insert(it.key(), it.value().first);
    }
    context_.paths = channelPaths(tree);
}

bool ChannelRecreator::sendCreate(QString* error)
{
    const Item& item = items_.at(index_);
    const ChannelSnapshot& s = item.s;
    readTree();
    existedBefore_ = context_.existing;
    // Parent: still there, recreated (now or in an earlier run), or a channel at its place; else the top level.
    const uint64 parent = parentFor(s, context_);
    // Order: below its predecessor (or the first one of the predecessor chain that exists) under the same parent.
    uint64 order = orderAfter(s, context_);
    if (order && parentNow_.value(order) != parent)
        order = 0;

    expectParent_ = parent;
    createRc_ = api().createReturnCode();
    const unsigned e = api().createChannel(sch_, s, parent, order, item.password, createRc_);
    if (e != ERROR_ok) {
        createRc_.clear();
        *error = errorText(e);
        return false;
    }
    armTimeout([this] {
        if (!sameServer()) {  // a channel with this name on another server is not the one created
            fail(notConnected());
            return;
        }
        // the announcement may have been missed: a channel with this name under that parent is the one created
        if (const uint64 id = findCreated()) {
            created(id);
            return;
        }
        fail(I18N_NOOP("the server did not answer"));
    });
    return true;
}

void ChannelRecreator::onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker)
{
    if (sch != sch_ || createRc_.isEmpty() || newId_ || invoker != st().me(sch_) || !sameServer())
        return;
    // a late answer for an earlier (timed-out) item has another name: it must not take this item's permissions
    if (!createdMatches(items_.at(index_).s.name, expectParent_, st().channel(sch_, channel).name, parent))
        return;
    created(channel);
}

uint64 ChannelRecreator::findCreated() const
{
    const QString name = items_.at(index_).s.name;
    for (const ChannelInfo& c : st().channels(sch_))
        if (createdMatches(name, expectParent_, c.name, c.parent) && !existedBefore_.contains(c.id))
            return c.id;
    return 0;
}

void ChannelRecreator::onServerError(const ServerErrorEvent& ev)
{
    if (ev.sch != sch_)
        return;
    const QByteArray rc = ev.returnCode.toUtf8();
    const bool flood = ev.error == ERROR_client_is_flooding;
    if (!createRc_.isEmpty() && rc == createRc_) {
        if (ev.error == ERROR_ok)
            return;  // the "created" event names the new channel
        if (flood) {
            // the same item again later, and slower from now on; its timeout waits for the new request (it must not move
            // on meanwhile)
            stopTimeout();
            slowDown();
            const int item = index_;
            after(floodRetryMs_, [this, item, rc] {
                if (index_ != item || createRc_ != rc)
                    return;  // moved on meanwhile (disconnect, finished)
                if (cancelled_) {
                    stopFrom(index_);
                    return;
                }
                QString error;
                if (!sameServer())
                    fail(notConnected());  // this item too, not only the ones after it
                else if (!sendCreate(&error))
                    fail(error);
            }, this);
            return;
        }
        fail(ev.extra.isEmpty() ? ev.message : QStringLiteral("%1: %2").arg(ev.message, ev.extra));
        return;
    }
    if (!permRc_.isEmpty() && rc == permRc_)
        permsAnswered(ev.error == ERROR_ok, flood);
}

void ChannelRecreator::created(uint64 channel)
{
    const Item& item = items_.at(index_);
    stopTimeout();
    newId_ = channel;
    createRc_.clear();
    result_.oldToNew.insert(item.s.id, channel);
    context_.newIds.insert(item.s.id, channel);
    result_.recreatedKeys << item.key;
    result_.recreated << item.s;
    if (item.s.parent && !expectParent_)
        result_.topLevel << item.s.name;
    if (item.s.password && item.password.isEmpty())
        ++result_.withoutPassword;
    logInfo(QStringLiteral("backup"), QStringLiteral("Recreated channel %1 (old id %2, new id %3)").arg(item.s.name, QString::number(item.s.id), QString::number(channel)));
    if (!item.s.permsKnown)
        ++result_.noPerms;
    // its permissions; the icon also when they could not be read (it is a permission too)
    const QList<ChannelPerm> perms = permsToRestore(item.s, item.s.iconId ? iconPermissionId(sch_) : 0);
    for (int i = 0; i < perms.size(); i += kPermChunk)
        permQueue_.append(perms.mid(i, kPermChunk));
    paced(gapMs_, [this] { sendNextPerms(); });
}

void ChannelRecreator::givePermsUp()
{
    result_.permFailures += static_cast<int>(permsSent_.size());
    for (const QList<ChannelPerm>& l : std::as_const(permQueue_))
        result_.permFailures += static_cast<int>(l.size());
    permsSent_.clear();
    permQueue_.clear();
}

void ChannelRecreator::sendNextPerms()
{
    const auto giveUp = [this] {  // the server stays silent, or is not the same any more
        givePermsUp();
        next();
    };
    if (!permQueue_.isEmpty() && !sameServer()) {
        giveUp();
        return;
    }
    while (!permQueue_.isEmpty()) {
        const QList<ChannelPerm> perms = permQueue_.takeFirst();
        const QByteArray rc = api().createReturnCode();
        if (api().addChannelPerms(sch_, newId_, perms, rc) != ERROR_ok) {
            result_.permFailures += static_cast<int>(perms.size());
            continue;
        }
        permRc_ = rc;
        permsSent_ = perms;
        armTimeout(giveUp);
        return;  // the answer continues
    }
    next();
}

void ChannelRecreator::permsAnswered(bool ok, bool flood)
{
    stopTimeout();
    const QList<ChannelPerm> perms = permsSent_;
    permRc_.clear();
    permsSent_.clear();
    int wait = gapMs_;
    if (!ok && flood) {
        permQueue_.prepend(perms);  // the same again later, and slower from now on
        slowDown();
        wait = floodRetryMs_;
    } else if (!ok && perms.size() > 1) {
        for (int i = static_cast<int>(perms.size()) - 1; i >= 0; --i)  // one refused permission must not drop the others
            permQueue_.prepend(QList<ChannelPerm>{perms.at(i)});
    } else if (!ok) {
        ++result_.permFailures;
    }
    paced(wait, [this] { sendNextPerms(); });
}

void ChannelRecreator::recordFailure(const QString& reason)
{
    const ChannelSnapshot& s = items_.at(index_).s;
    failedOld_.insert(s.id);
    result_.failures << QStringLiteral("%1 (%2)").arg(s.name, i18n(reason));  // the log keeps it in English
    logWarning(QStringLiteral("backup"), QStringLiteral("Could not recreate channel %1: %2").arg(s.name, reason));
}

void ChannelRecreator::fail(const QString& reason)
{
    stopTimeout();
    createRc_.clear();  // a late answer for this item is ignored from now on
    recordFailure(reason);
    paced(gapMs_, [this] { next(); });
}

void ChannelRecreator::abandon()
{
    if (!done_)
        return;
    givePermsUp();
    const int current = std::max(0, index_);
    const bool over = newId_ || failedOld_.contains(items_.at(current).s.id);  // (only the pause after it was left)
    stopFrom(over ? current + 1 : current);
}

void ChannelRecreator::stopFrom(int first)
{
    for (int i = first; i < items_.size(); ++i)
        result_.failures << i18n("%1 (stopped)").arg(items_.at(i).s.name);
    finish();
}

// (I stay where I am: TeamSpeak moves only the creator of a temporary channel, and a recreated one never is - see
// forRecreation.)
void ChannelRecreator::finish()
{
    stopTimeout();
    const auto done = std::move(done_);
    const Result r = result_;
    index_ = static_cast<int>(items_.size());  // a late timer of this run does nothing any more
    deleteLater();
    if (done)
        done(r);
}

}  // namespace doa
