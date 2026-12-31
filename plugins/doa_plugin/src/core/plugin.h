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
// DOA Plugin core singleton. Every ts3plugin_* export forwards here (see exports.cpp).
#pragma once

#include "teamspeak/public_definitions.h"
#include "teamspeak/public_errors.h"
#include "teamspeak/public_errors_rare.h"
#include "teamspeak/public_rare_definitions.h"
#include "plugin_definitions.h"
#include "ts3_functions.h"

#include <QObject>
#include <QTimer>
#include <functional>
#include <QString>
#include <memory>
#include <vector>

namespace doa {

class EventBus;
class Commands;
class Module;
class MenuManager;
class ServerState;
class IServerApi;
class SettingsStore;
class TrustedList;
class ActionQueue;
struct ClientMoveEvent;
struct ServerErrorEvent;

// TeamSpeak function table (valid after setFunctions; all pointers null in unit tests).
const TS3Functions& ts3();

// The folder of all DOA data: <TeamSpeak's config folder>/doa-plugin, or the absolute folder of "--doa-data=<folder>"
// in TeamSpeak's own command line. Only end-to-end tests use that. (Not an environment variable: TeamSpeak's manifest
// asks for uiAccess, so Windows starts it through a service, with a fresh environment.)
QString dataDirFor(const QString& configPath, const QStringList& arguments);

// "[DOA Plugin] text" in the current chat tab (no-op without TeamSpeak).
void printToTab(const QString& text);
void printToTab(uint64 sch, const QString& text);  // to a specific server tab
void printLinkToTab(const QString& text, const QString& url);  // one of DOA's own addresses, clickable
// While a DOA theme is on, DOA's chat lines use the theme's text color ("" = TeamSpeak's default).
void setChatTextColor(const QString& color);

// Closes and deletes every top-level widget whose objectName starts with "doa_".
void closeDoaWindows();

// Parent for short-lived helper objects and timers; deleted synchronously in ts3plugin_shutdown
// (nothing may outlive the DLL). It always lives on the GUI thread, also when first asked for on another thread.
QObject* runtimeParent();
// Queues fn to runtimeParent() (thread-safe); a call still queued at shutdown is dropped with it.
void postToRuntime(std::function<void()> fn);

// Called at shutdown: what Qt keeps of our windows after they are gone must not point into this DLL (see plugin.cpp).
void releaseStyleCache();    // the styles' copy of the last list entry they laid out
void releaseSharedTexts();   // the clipboard and Qt's tool tip window

// Delayed call owned by a DLL object. Never use QTimer::singleShot with a delay in this plugin: Qt parents
// those timers to the event dispatcher, so they would outlive ts3plugin_shutdown and call into the unloaded DLL.
// Default owner: runtimeParent() (deleted in shutdown). Returns the timer (stop/delete it to cancel).
// fn runs under CrashGuard: an exception is logged (and disables the owner when the owner is a Module). It does not
// run when the owner is a module that is disabled by then.
QTimer* after(int ms, std::function<void()> fn, QObject* owner = nullptr);
// The same guard for a timer that belongs to a module.
void onTimeout(QTimer& timer, Module* module, std::function<void()> fn);

class Plugin {
  public:
    static Plugin& instance();
    ~Plugin();

    void setFunctions(const TS3Functions& funcs);
    void setPluginId(const char* id);
    const QString& pluginId() const { return pluginId_; }

    int init();  // 0 = ok, 1 = fail (TeamSpeak unloads the plugin)
    void shutdown();

    // true once init() created the services (false in unit tests that only construct modules)
    bool ready() const { return settings_ != nullptr; }
    // The services kept in the data folder (settings, Trusted List). init() opens them; a test opens a temporary folder
    // and closes it again.
    void openData(const QString& dataDir);
    void closeData();

    // Services (valid after init)
    EventBus& bus() { return *bus_; }
    ServerState& state() { return *state_; }
    IServerApi& api() { return *api_; }
    SettingsStore& settings() { return *settings_; }
    TrustedList& trusted() { return *trusted_; }
    MenuManager& menus() { return *menus_; }
    ActionQueue& queue() { return *queue_; }

    // Modules are registered before init(); the plugin owns them.
    void addModule(std::unique_ptr<Module> module);

    // Entry points from exports.cpp
    int processCommand(uint64 sch, const char* command);  // 0 handled, 1 not
    void initMenus(struct PluginMenuItem*** menuItems, char** menuIcon);
    void initHotkeys(struct PluginHotkey*** hotkeys);
    void onMenuItem(uint64 sch, PluginMenuType type, int menuItemId, uint64 selectedItemId);
    void onHotkey(const char* keyword);
    void onConnectStatus(uint64 sch, int status, unsigned error);
    void onClientMove(const ClientMoveEvent& ev);
    int onServerError(const ServerErrorEvent& ev);  // 1 = handled (TeamSpeak will not print it)
    void onChannelDescription(uint64 sch, uint64 channel);
    QString infoData(uint64 sch, uint64 id, PluginItemType type);
    void onConnectionInfo(uint64 sch, anyID client);
    void onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker, const QString& invokerName);
    void onChannelDeleted(uint64 sch, uint64 channel, const QString& channelName, anyID invoker, const QString& invokerName);
    void onChannelEdited(uint64 sch, uint64 channel, anyID invoker, const QString& invokerName);
    void onChannelMoved(uint64 sch, uint64 channel, uint64 newParent, anyID invoker, const QString& invokerName);
    void onChannelPerm(uint64 sch, uint64 channel, unsigned permId, int value, bool negated, bool skip);
    void onChannelPermListFinished(uint64 sch, uint64 channel);
    void onClientUpdated(uint64 sch, anyID client, anyID invoker, const QString& invokerName);
    void onServerEdited(uint64 sch, const QString& editorName);
    void onServerUpdated(uint64 sch);
    void onTalkStatus(uint64 sch, int status, bool whisper, anyID client);
    void onQueryLoginPassword(uint64 sch, const QString& password);
    // true = a module blocked the incoming poke / message (the export then returns 1 so TeamSpeak ignores it)
    bool filterPoke(uint64 sch, anyID from, const QString& fromName, const QString& fromUid, const QString& msg);
    bool filterText(uint64 sch, anyID targetMode, anyID from, const QString& fromName, const QString& fromUid, const QString& msg);
    void onOwnText(uint64 sch, anyID targetMode, anyID to, const QString& msg);  // a message I sent (TeamSpeak's echo)

  private:
    Plugin();
    void registerDefaultModules();
    QString pluginId_;
    std::unique_ptr<EventBus> bus_;
    std::unique_ptr<Commands> commands_;
    std::unique_ptr<MenuManager> menus_;
    std::unique_ptr<ServerState> state_;
    std::unique_ptr<IServerApi> api_;
    std::unique_ptr<SettingsStore> settings_;
    std::unique_ptr<TrustedList> trusted_;
    std::unique_ptr<ActionQueue> queue_;
    std::vector<std::unique_ptr<Module>> modules_;
};

}  // namespace doa
