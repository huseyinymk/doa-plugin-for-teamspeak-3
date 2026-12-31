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
#include "core/server_api.h"

#include "core/move_tracker.h"

#include <vector>

namespace doa {
namespace {
const char* rcp(const QByteArray& rc) { return rc.isEmpty() ? nullptr : rc.constData(); }
}  // namespace

QByteArray Ts3ServerApi::createReturnCode()
{
    char buf[128] = {};
    const QByteArray id = Plugin::instance().pluginId().toUtf8();
    ts3().createReturnCode(id.constData(), buf, sizeof buf);
    return QByteArray(buf);
}

unsigned Ts3ServerApi::poke(uint64 sch, anyID client, const QString& msg, const QByteArray& rc)
{
    return ts3().requestClientPoke(sch, client, msg.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::sendPrivate(uint64 sch, anyID client, const QString& msg, const QByteArray& rc)
{
    return ts3().requestSendPrivateTextMsg(sch, msg.toUtf8().constData(), client, rcp(rc));
}

unsigned Ts3ServerApi::sendChannel(uint64 sch, uint64 channel, const QString& msg, const QByteArray& rc)
{
    return ts3().requestSendChannelTextMsg(sch, msg.toUtf8().constData(), channel, rcp(rc));
}

unsigned Ts3ServerApi::offlineMessage(uint64 sch, const QString& uid, const QString& subject, const QString& msg, const QByteArray& rc)
{
    return ts3().requestMessageAdd(sch, uid.toUtf8().constData(), subject.toUtf8().constData(), msg.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::move(uint64 sch, anyID client, uint64 channel, const QString& password, const QByteArray& rc)
{
    MoveTracker::instance().note(sch, client, channel);
    const unsigned e = ts3().requestClientMove(sch, client, channel, password.toUtf8().constData(), rcp(rc));
    if (e != ERROR_ok)
        MoveTracker::instance().forget(sch, client, channel);  // not sent: a real move by someone else is not ours
    return e;
}

unsigned Ts3ServerApi::kickChannel(uint64 sch, anyID client, const QString& reason, const QByteArray& rc)
{
    return ts3().requestClientKickFromChannel(sch, client, reason.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::kickServer(uint64 sch, anyID client, const QString& reason, const QByteArray& rc)
{
    return ts3().requestClientKickFromServer(sch, client, reason.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::ban(uint64 sch, anyID client, uint64 seconds, const QString& reason, const QByteArray& rc)
{
    return ts3().banclient(sch, client, seconds, reason.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::setChannelGroup(uint64 sch, uint64 channelGroup, uint64 channel, uint64 clientDbId, const QByteArray& rc)
{
    return ts3().requestSetClientChannelGroup(sch, &channelGroup, &channel, &clientDbId, 1, rcp(rc));
}

unsigned Ts3ServerApi::setTalker(uint64 sch, anyID client, bool talker, const QByteArray& rc)
{
    return ts3().requestClientSetIsTalker(sch, client, talker ? 1 : 0, rcp(rc));
}

unsigned Ts3ServerApi::deleteChannel(uint64 sch, uint64 channel, const QByteArray& rc)
{
    return ts3().requestChannelDelete(sch, channel, 1, rcp(rc));
}

unsigned Ts3ServerApi::serverGroupAdd(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc)
{
    return ts3().requestServerGroupAddClient(sch, group, clientDbId, rcp(rc));
}

unsigned Ts3ServerApi::serverGroupDel(uint64 sch, uint64 group, uint64 clientDbId, const QByteArray& rc)
{
    return ts3().requestServerGroupDelClient(sch, group, clientDbId, rcp(rc));
}

unsigned Ts3ServerApi::banDelete(uint64 sch, uint64 banId, const QByteArray& rc)
{
    return ts3().bandel(sch, banId, rcp(rc));
}

unsigned Ts3ServerApi::banAdd(uint64 sch, const BanEntry& ban, const QByteArray& rc)
{
    return ts3().banadd(sch, ban.ip.toUtf8().constData(), ban.name.toUtf8().constData(), ban.uid.toUtf8().constData(), ban.mytsid.toUtf8().constData(),
                        ban.duration, ban.reason.toUtf8().constData(), rcp(rc));
}

unsigned Ts3ServerApi::banDeleteAll(uint64 sch, const QByteArray& rc) { return ts3().bandelall(sch, rcp(rc)); }

unsigned Ts3ServerApi::requestChannelDescription(uint64 sch, uint64 channel, const QByteArray& rc)
{
    return ts3().requestChannelDescription(sch, channel, rcp(rc));
}

unsigned Ts3ServerApi::requestChannelPermList(uint64 sch, uint64 channel, const QByteArray& rc)
{
    return ts3().requestChannelPermList(sch, channel, rcp(rc));
}

unsigned Ts3ServerApi::createChannel(uint64 sch, const ChannelSnapshot& s, uint64 parent, uint64 order, const QString& password, const QByteArray& rc)
{
    // The new channel's variables are set on channel 0, then sent with flushChannelCreation.
    const auto str = [sch](size_t flag, const QString& v) { return ts3().setChannelVariableAsString(sch, 0, flag, v.toUtf8().constData()); };
    const auto num = [sch](size_t flag, int v) { return ts3().setChannelVariableAsInt(sch, 0, flag, v); };
    if (const unsigned e = str(CHANNEL_NAME, s.name); e != ERROR_ok)
        return e;
    if (!s.topic.isEmpty())
        str(CHANNEL_TOPIC, s.topic);
    if (!s.description.isEmpty())
        str(CHANNEL_DESCRIPTION, s.description);
    if (!s.phonetic.isEmpty())
        str(CHANNEL_NAME_PHONETIC, s.phonetic);
    num(CHANNEL_CODEC, s.codec);
    num(CHANNEL_CODEC_QUALITY, s.quality);
    num(CHANNEL_FLAG_MAXCLIENTS_UNLIMITED, s.maxUnlimited ? 1 : 0);
    if (!s.maxUnlimited)
        num(CHANNEL_MAXCLIENTS, s.maxClients);
    num(CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED, s.familyUnlimited ? 1 : 0);
    num(CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED, s.familyInherited ? 1 : 0);
    if (!s.familyUnlimited && !s.familyInherited)
        num(CHANNEL_MAXFAMILYCLIENTS, s.maxFamilyClients);
    num(CHANNEL_FLAG_PERMANENT, s.permanent ? 1 : 0);
    num(CHANNEL_FLAG_SEMI_PERMANENT, s.semiPermanent ? 1 : 0);
    if (s.neededTalkPower)
        num(CHANNEL_NEEDED_TALK_POWER, s.neededTalkPower);
    if (!s.permanent && !s.semiPermanent && s.deleteDelay > 0)
        ts3().setChannelVariableAsUInt64(sch, 0, CHANNEL_DELETE_DELAY, static_cast<uint64>(s.deleteDelay));
    // (the deprecated latency factor cannot be set by a plugin: the client answers "Setting invalid flag")
    // voice encryption is a channel setting only when the server leaves it to the channels
    int encryptionMode = -1;
    if (s.codecUnencrypted >= 0 && ts3().getServerVariableAsInt(sch, VIRTUALSERVER_CODEC_ENCRYPTION_MODE, &encryptionMode) == ERROR_ok &&
        encryptionMode == CODEC_ENCRYPTION_PER_CHANNEL)
        num(CHANNEL_CODEC_IS_UNENCRYPTED, s.codecUnencrypted);
    if (!s.bannerUrl.isEmpty()) {
        str(CHANNEL_BANNER_GFX_URL, s.bannerUrl);
        num(CHANNEL_BANNER_MODE, s.bannerMode);
    }
    ts3().setChannelVariableAsUInt64(sch, 0, CHANNEL_ORDER, order);
    if (!password.isEmpty())
        str(CHANNEL_PASSWORD, password);
    return ts3().flushChannelCreation(sch, parent, rcp(rc));
}

unsigned Ts3ServerApi::addChannelPerms(uint64 sch, uint64 channel, const QList<ChannelPerm>& perms, const QByteArray& rc)
{
    std::vector<unsigned> ids;
    std::vector<int> values;
    for (const ChannelPerm& p : perms) {
        ids.push_back(p.id);
        values.push_back(p.value);
    }
    return ts3().requestChannelAddPerm(sch, channel, ids.data(), values.data(), static_cast<int>(ids.size()), rcp(rc));
}

}  // namespace doa
