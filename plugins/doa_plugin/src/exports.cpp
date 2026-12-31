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
// All ts3plugin_* exports. No logic here: everything forwards to doa::Plugin on the GUI thread.
#include "core/gui_thread.h"
#include "core/module.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "ui/settings_window.h"

#include "plugin.h"  // SDK export declarations (extern "C", dllexport) - signature check
#include "plugin_info.h"

#include <QThread>
#include <cstdlib>
#include <cstring>

using doa::Plugin;

namespace {
QString s(const char* p) { return QString::fromUtf8(p ? p : ""); }
bool onGui() { return qApp && QThread::currentThread() == qApp->thread(); }
}  // namespace

// ---- required
const char* ts3plugin_name() { return PLUGIN_NAME; }
const char* ts3plugin_version() { return PLUGIN_VERSION; }
int ts3plugin_apiVersion() { return PLUGIN_API_VERSION; }
const char* ts3plugin_author() { return PLUGIN_AUTHOR; }
const char* ts3plugin_description() { return PLUGIN_DESCRIPTION; }
void ts3plugin_setFunctionPointers(const struct TS3Functions funcs) { Plugin::instance().setFunctions(funcs); }
int ts3plugin_init() { return Plugin::instance().init(); }
void ts3plugin_shutdown() { Plugin::instance().shutdown(); }

// ---- optional
int ts3plugin_requestAutoload() { return 1; }
// The Settings button in Options > Addons > Plugins
int ts3plugin_offersConfigure() { return PLUGIN_OFFERS_CONFIGURE_QT_THREAD; }
void ts3plugin_configure(void*, void*) { doa::SettingsWindow::showPage(QStringLiteral("general")); }
void ts3plugin_registerPluginID(const char* id) { Plugin::instance().setPluginId(id); }
// Required (together with registerPluginID) for plugin menus; frees memory the plugin allocated for TeamSpeak.
void ts3plugin_freeMemory(void* data) { std::free(data); }
const char* ts3plugin_commandKeyword() { return "doa"; }
int ts3plugin_processCommand(uint64 sch, const char* command) { return Plugin::instance().processCommand(sch, command); }
void ts3plugin_initMenus(struct PluginMenuItem*** menuItems, char** menuIcon) { Plugin::instance().initMenus(menuItems, menuIcon); }
void ts3plugin_initHotkeys(struct PluginHotkey*** hotkeys) { Plugin::instance().initHotkeys(hotkeys); }

void ts3plugin_onMenuItemEvent(uint64 sch, enum PluginMenuType type, int menuItemID, uint64 selectedItemID)
{
    doa::runOnGui([=] { Plugin::instance().onMenuItem(sch, type, menuItemID, selectedItemID); });
}

void ts3plugin_onHotkeyEvent(const char* keyword)
{
    const QByteArray k(keyword ? keyword : "");
    doa::runOnGui([k] { Plugin::instance().onHotkey(k.constData()); });
}

void ts3plugin_onConnectStatusChangeEvent(uint64 sch, int newStatus, unsigned int errorNumber)
{
    doa::runOnGui([=] { Plugin::instance().onConnectStatus(sch, newStatus, errorNumber); });
}

// ---- client movement (all variants become doa::ClientMoveEvent)
namespace {
void move(doa::ClientMoveEvent::Kind kind, uint64 sch, anyID cl, uint64 oldC, uint64 newC, int vis, anyID mover = 0, const char* moverName = nullptr,
          const char* moverUid = nullptr, const char* msg = nullptr)
{
    doa::ClientMoveEvent ev;
    ev.kind = kind;
    ev.sch = sch;
    ev.clientId = cl;
    ev.oldChannel = oldC;
    ev.newChannel = newC;
    ev.visibility = vis;
    ev.moverId = mover;
    ev.moverName = s(moverName);
    ev.moverUid = s(moverUid);
    ev.message = s(msg);
    doa::runOnGui([ev] { Plugin::instance().onClientMove(ev); });
}
}  // namespace

void ts3plugin_onClientMoveEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* moveMessage)
{
    move(doa::ClientMoveEvent::Move, sch, clientID, oldChannelID, newChannelID, visibility, 0, nullptr, nullptr, moveMessage);
}
void ts3plugin_onClientMoveSubscriptionEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility)
{
    move(doa::ClientMoveEvent::Subscription, sch, clientID, oldChannelID, newChannelID, visibility);
}
void ts3plugin_onClientMoveTimeoutEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* timeoutMessage)
{
    move(doa::ClientMoveEvent::Timeout, sch, clientID, oldChannelID, newChannelID, visibility, 0, nullptr, nullptr, timeoutMessage);
}
void ts3plugin_onClientMoveMovedEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID moverID, const char* moverName,
                                      const char* moverUniqueIdentifier, const char* moveMessage)
{
    move(doa::ClientMoveEvent::Moved, sch, clientID, oldChannelID, newChannelID, visibility, moverID, moverName, moverUniqueIdentifier, moveMessage);
}
void ts3plugin_onClientKickFromChannelEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName,
                                            const char* kickerUniqueIdentifier, const char* kickMessage)
{
    move(doa::ClientMoveEvent::KickChannel, sch, clientID, oldChannelID, newChannelID, visibility, kickerID, kickerName, kickerUniqueIdentifier, kickMessage);
}
void ts3plugin_onClientKickFromServerEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName,
                                           const char* kickerUniqueIdentifier, const char* kickMessage)
{
    move(doa::ClientMoveEvent::KickServer, sch, clientID, oldChannelID, newChannelID, visibility, kickerID, kickerName, kickerUniqueIdentifier, kickMessage);
}
void ts3plugin_onClientBanFromServerEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName,
                                          const char* kickerUniqueIdentifier, uint64, const char* kickMessage)
{
    move(doa::ClientMoveEvent::KickServer, sch, clientID, oldChannelID, newChannelID, visibility, kickerID, kickerName, kickerUniqueIdentifier, kickMessage);
}

// ---- server answers
namespace {
int serverError(uint64 sch, const char* errorMessage, unsigned int error, const char* returnCode, const char* extra, unsigned failedPerm)
{
    doa::ServerErrorEvent ev{sch, error, s(errorMessage), s(returnCode), s(extra), failedPerm};
    if (onGui())
        return Plugin::instance().onServerError(ev);
    doa::runOnGui([ev] { Plugin::instance().onServerError(ev); });
    return (!ev.returnCode.isEmpty() && ev.returnCode.contains(Plugin::instance().pluginId())) ? 1 : 0;
}
}  // namespace

int ts3plugin_onServerErrorEvent(uint64 sch, const char* errorMessage, unsigned int error, const char* returnCode, const char* extraMessage)
{
    return serverError(sch, errorMessage, error, returnCode, extraMessage, 0);
}

int ts3plugin_onServerPermissionErrorEvent(uint64 sch, const char* errorMessage, unsigned int error, const char* returnCode, unsigned int failedPermissionID)
{
    return serverError(sch, errorMessage, error, returnCode, nullptr, failedPermissionID);
}

// ---- lists
void ts3plugin_onServerGroupListEvent(uint64 sch, uint64 serverGroupID, const char* name, int type, int, int)
{
    const QString n = s(name);
    doa::runOnGui([=] { Plugin::instance().state().onServerGroup(sch, serverGroupID, n, type); });
}

void ts3plugin_onServerGroupListFinishedEvent(uint64 sch)
{
    doa::runOnGui([=] { Plugin::instance().state().onServerGroupListFinished(sch); });
}

void ts3plugin_onChannelGroupListEvent(uint64 sch, uint64 channelGroupID, const char* name, int type, int, int)
{
    const QString n = s(name);
    doa::runOnGui([=] { Plugin::instance().state().onChannelGroup(sch, channelGroupID, n, type); });
}

void ts3plugin_onChannelGroupListFinishedEvent(uint64 sch)
{
    doa::runOnGui([=] { Plugin::instance().state().onChannelGroupListFinished(sch); });
}

void ts3plugin_onChannelSubscribeFinishedEvent(uint64 sch)
{
    doa::runOnGui([=] { Plugin::instance().state().onSubscribeFinished(sch); });
}

void ts3plugin_onBanListEvent(uint64 sch, uint64 banid, const char* ip, const char* name, const char* uid, const char* mytsid, uint64 creationTime,
                              uint64 durationTime, const char* invokerName, uint64 invokercldbid, const char*, const char* reason, int numberOfEnforcements,
                              const char* lastNickName)
{
    doa::BanEntry b;
    b.id = banid;
    b.ip = s(ip);
    b.name = s(name);
    b.uid = s(uid);
    b.mytsid = s(mytsid);
    b.created = creationTime;
    b.duration = durationTime;
    b.invokerDbId = invokercldbid;
    b.reason = s(reason);
    b.invokerName = s(invokerName);
    b.enforcements = numberOfEnforcements;
    b.lastNickname = s(lastNickName);
    doa::runOnGui([=] { Plugin::instance().state().onBan(sch, b); });
}

// ---- incoming pokes and text messages: a module may block them (return 1 = TeamSpeak ignores the message).
// These must answer synchronously; TeamSpeak calls them on the GUI thread. Off the GUI thread we never block.
int ts3plugin_onTextMessageEvent(uint64 sch, anyID targetMode, anyID toID, anyID fromID, const char* fromName, const char* fromUniqueIdentifier,
                                 const char* message, int ffIgnored)
{
    if (ffIgnored || !onGui())
        return 0;
    if (fromID == Plugin::instance().state().me(sch)) {
        Plugin::instance().onOwnText(sch, targetMode, toID, s(message));  // TeamSpeak echoes what I sent
        return 0;
    }
    return Plugin::instance().filterText(sch, targetMode, fromID, s(fromName), s(fromUniqueIdentifier), s(message)) ? 1 : 0;
}

int ts3plugin_onClientPokeEvent(uint64 sch, anyID fromClientID, const char* pokerName, const char* pokerUniqueIdentity, const char* message, int ffIgnored)
{
    if (ffIgnored || !onGui() || fromClientID == Plugin::instance().state().me(sch))
        return 0;
    return Plugin::instance().filterPoke(sch, fromClientID, s(pokerName), s(pokerUniqueIdentity), s(message)) ? 1 : 0;
}

void ts3plugin_onChannelDescriptionUpdateEvent(uint64 sch, uint64 channelID)
{
    doa::runOnGui([=] { Plugin::instance().onChannelDescription(sch, channelID); });
}

// ---- TeamSpeak's info panel: "DOA Plugin Extra Info"
const char* ts3plugin_infoTitle() { return "DOA Plugin Extra Info"; }

void ts3plugin_infoData(uint64 sch, uint64 id, enum PluginItemType type, char** data)
{
    *data = nullptr;
    if (!onGui())
        return;
    const QByteArray text = Plugin::instance().infoData(sch, id, type).toUtf8();
    if (text.isEmpty())
        return;
    *data = static_cast<char*>(std::malloc(static_cast<size_t>(text.size()) + 1));  // TeamSpeak frees it via ts3plugin_freeMemory
    if (*data)
        std::memcpy(*data, text.constData(), static_cast<size_t>(text.size()) + 1);
}

void ts3plugin_onConnectionInfoEvent(uint64 sch, anyID clientID)
{
    doa::runOnGui([=] { Plugin::instance().onConnectionInfo(sch, clientID); });
}

// ---- channel tree, clients, server (Event Log, Channel Backup)
void ts3plugin_onNewChannelCreatedEvent(uint64 sch, uint64 channelID, uint64 channelParentID, anyID invokerID, const char* invokerName, const char*)
{
    const QString name = s(invokerName);
    doa::runOnGui([=] { Plugin::instance().onChannelCreated(sch, channelID, channelParentID, invokerID, name); });
}

void ts3plugin_onDelChannelEvent(uint64 sch, uint64 channelID, anyID invokerID, const char* invokerName, const char*)
{
    // the channel's name, read now: it may be gone when a queued call runs
    const QString channelName = onGui() ? Plugin::instance().state().channel(sch, channelID).name : QString();
    const QString name = s(invokerName);
    doa::runOnGui([=] { Plugin::instance().onChannelDeleted(sch, channelID, channelName, invokerID, name); });
}

void ts3plugin_onChannelMoveEvent(uint64 sch, uint64 channelID, uint64 newChannelParentID, anyID invokerID, const char* invokerName, const char*)
{
    const QString name = s(invokerName);
    doa::runOnGui([=] { Plugin::instance().onChannelMoved(sch, channelID, newChannelParentID, invokerID, name); });
}

void ts3plugin_onUpdateChannelEditedEvent(uint64 sch, uint64 channelID, anyID invokerID, const char* invokerName, const char*)
{
    const QString name = s(invokerName);
    doa::runOnGui([=] { Plugin::instance().onChannelEdited(sch, channelID, invokerID, name); });
}

void ts3plugin_onChannelPermListEvent(uint64 sch, uint64 channelID, unsigned int permissionID, int permissionValue, int permissionNegated, int permissionSkip)
{
    doa::runOnGui([=] { Plugin::instance().onChannelPerm(sch, channelID, permissionID, permissionValue, permissionNegated != 0, permissionSkip != 0); });
}

void ts3plugin_onChannelPermListFinishedEvent(uint64 sch, uint64 channelID)
{
    doa::runOnGui([=] { Plugin::instance().onChannelPermListFinished(sch, channelID); });
}

void ts3plugin_onUpdateClientEvent(uint64 sch, anyID clientID, anyID invokerID, const char* invokerName, const char*)
{
    const QString name = s(invokerName);
    doa::runOnGui([=] { Plugin::instance().onClientUpdated(sch, clientID, invokerID, name); });
}

void ts3plugin_onServerEditedEvent(uint64 sch, anyID, const char* editerName, const char*)
{
    const QString name = s(editerName);
    doa::runOnGui([=] { Plugin::instance().onServerEdited(sch, name); });
}

void ts3plugin_onServerUpdatedEvent(uint64 sch)
{
    doa::runOnGui([=] { Plugin::instance().onServerUpdated(sch); });
}

void ts3plugin_onTalkStatusChangeEvent(uint64 sch, int status, int isReceivedWhisper, anyID clientID)
{
    doa::runOnGui([=] { Plugin::instance().onTalkStatus(sch, status, isReceivedWhisper != 0, clientID); });
}

void ts3plugin_onClientServerQueryLoginPasswordEvent(uint64 sch, const char* loginPassword)
{
    const QString pw = s(loginPassword);
    doa::runOnGui([=] { Plugin::instance().onQueryLoginPassword(sch, pw); });
}
