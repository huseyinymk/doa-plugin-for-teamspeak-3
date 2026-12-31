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
#include "modules/notify/friend_notifier.h"

#include "core/hub.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "modules/protection/context.h"
#include "ui/friends_page.h"
#include "ui/settings_window.h"
#include "ui/tray_notify.h"

#include <algorithm>

namespace doa {

namespace {
const QString& sectionKey()
{
    static const QString k = QString::fromLatin1("friends");
    return k;
}
}  // namespace

FriendsConfig FriendNotifierModule::load() { return FriendsConfig::fromJson(prot::globalSection(sectionKey())); }

void FriendNotifierModule::save(const FriendsConfig& c)
{
    prot::saveGlobalSection(sectionKey(), c.toJson());
    emit Hub::instance().protectionSettingsChanged();  // the module reloads
}

void FriendNotifierModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("friends"), I18N_NOOP("Friend Notifier"), [] { return new FriendsPage; }});
    if (!Plugin::instance().ready())
        return;
    config_ = load();
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, [this] {
        const QList<Friend> before = config_.friends;
        config_ = load();
        for (const Friend& f : before)
            if (!config_.isFriend(f.uid))
                presence_.forgetUid(f.uid);  // removed: their leaving is no news any more
        if (config_.friends.size() != before.size() || !std::equal(before.cbegin(), before.cend(), config_.friends.cbegin(), [](const Friend& a, const Friend& b) { return a.uid == b.uid; }))
            scanAllTabs();  // added (on the page): remembered silently, so their leaving can be told
    });
    // enabled while already connected (Addons > Plugins): friends already there are remembered, not announced
    scanAllTabs();
}

QList<MenuItemSpec> FriendNotifierModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Friends…"), I18N_NOOP("Tools"), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("friends")); }},
            {PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Add to / Remove from Friends"), QString(), false,
             [this](uint64 sch, uint64 client) { toggleFriend(sch, static_cast<anyID>(client)); }}};
}

void FriendNotifierModule::toggleFriend(uint64 sch, anyID client)
{
    const ClientInfo c = Plugin::instance().state().client(sch, client);
    if (c.uid.isEmpty())
        return;
    FriendsConfig cfg = load();
    if (cfg.isFriend(c.uid)) {
        cfg.friends.erase(std::remove_if(cfg.friends.begin(), cfg.friends.end(), [&](const Friend& f) { return f.uid == c.uid; }), cfg.friends.end());
        presence_.forgetUid(c.uid);
        printToTab(sch, i18n("%1 was removed from your friends.").arg(c.nickname));
    } else {
        cfg.friends.append({c.uid, QString()});
        presence_.appeared(sch, client, c.uid, c.nickname, true);
        printToTab(sch, i18n("%1 was added to your friends (DOA Plugin tells you when they come online).").arg(c.nickname));
    }
    save(cfg);
}

void FriendNotifierModule::notify(uint64 sch, const QString& uid, const QString& nickname, bool joined, const QString& where)
{
    ServerState& st = Plugin::instance().state();
    // once per server: my several tabs there see the same join; the same friend on another server is another note
    if (!shouldNotify(friendNotifyKey(st.serverUid(sch), uid, joined), monoMs(), lastNotified_))
        return;
    const QString name = config_.labelFor(uid, nickname);
    const QString server = st.serverName(sch);
    const QString text = !joined         ? i18n("Friend %1 left %2.").arg(name, server)
                         : where.isEmpty() ? i18n("Friend %1 is online on %2.").arg(name, server)
                                           : i18n("Friend %1 is online on %2 (%3).").arg(name, server, where);
    if (config_.chatLine)
        printToTab(sch, text);
    if (config_.sound)
        playTeamSpeakSound(sch, joined ? QStringLiteral("friend_connection_connected_currentchannel.wav")
                                       : QStringLiteral("friend_connection_disconnected_currentchannel.wav"));
    if (config_.tray)
        showTrayMessage(QStringLiteral("DOA Plugin"), text);
}

void FriendNotifierModule::scan(uint64 sch, bool announce)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch) || prot::isForeignTab(sch) || config_.friends.isEmpty())
        return;
    const anyID me = st.me(sch);
    for (const ClientInfo& c : st.clients(sch))
        if (c.id != me && config_.isFriend(c.uid)) {
            presence_.appeared(sch, c.id, c.uid, c.nickname, true);
            if (announce)
                notify(sch, c.uid, c.nickname, true, st.channel(sch, c.channel).name);
        }
}

void FriendNotifierModule::scanAllTabs()
{
    uint64* handlers = nullptr;
    if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
        return;
    for (uint64* p = handlers; *p; ++p)
        scan(*p, false);
    ts3().freeMemory(handlers);
}

void FriendNotifierModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        presence_.clearTab(sch);
        return;
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch))
        return;
    // friends already on the server when I connect: with "Subscribe to all channels" once every channel is visible
    // (friends in channels subscribed later would only appear silently), otherwise a moment after connecting
    if (config_.subscribeAll)
        Plugin::instance().state().subscribeAll(sch, [this, sch] { scan(sch, true); });
    else
        after(3000, [this, sch] { scan(sch, true); }, this);
}

void FriendNotifierModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch) || config_.friends.isEmpty())
        return;
    ServerState& st = Plugin::instance().state();
    const Sighting what = sightingOf(ev.oldChannel, ev.newChannel, ev.visibility, ev.kind == ClientMoveEvent::Subscription);
    switch (what) {
    case Sighting::None:
        return;
    case Sighting::Joined:
    case Sighting::CameInView: {
        const QString uid = st.uid(ev.sch, ev.clientId);  // one read: most people are no friends
        const bool isFriend = config_.isFriend(uid);
        const QString nickname = isFriend ? st.nickname(ev.sch, ev.clientId) : QString();
        presence_.appeared(ev.sch, ev.clientId, uid, nickname, isFriend);  // a reused id forgets who had it
        if (isFriend && what == Sighting::Joined)  // came into view: online before, no news
            notify(ev.sch, uid, nickname, true, st.channel(ev.sch, ev.newChannel).name);
        return;
    }
    case Sighting::OutOfView:
        presence_.forget(ev.sch, ev.clientId);  // not gone: no note, and the id may be reused
        return;
    case Sighting::Left:
        break;
    }
    // TeamSpeak may have forgotten the client already (kick, ban): the presence knows who it was
    const auto who = presence_.left(ev.sch, ev.clientId);
    if (who && config_.notifyLeave && config_.isFriend(who->uid)) {
        const QString now = st.uid(ev.sch, ev.clientId) == who->uid ? st.nickname(ev.sch, ev.clientId) : QString();  // renamed since
        notify(ev.sch, who->uid, now.isEmpty() ? who->nickname : now, false, QString());
    }
}

}  // namespace doa
