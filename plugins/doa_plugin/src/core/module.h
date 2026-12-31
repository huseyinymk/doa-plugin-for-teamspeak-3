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
// Base class for every DOA Plugin feature module.
#pragma once

#include "core/plugin.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

namespace doa {

class Module;

struct ClientMoveEvent {
    enum Kind { Move, Moved, KickChannel, KickServer, Timeout, Subscription };
    Kind kind = Move;
    uint64 sch = 0;
    anyID clientId = 0;
    uint64 oldChannel = 0;
    uint64 newChannel = 0;
    int visibility = 0;
    anyID moverId = 0;  // invoker for Moved/Kick*
    QString moverName, moverUid, message;
};

struct ServerErrorEvent {
    uint64 sch = 0;
    unsigned error = 0;
    QString message, returnCode, extra;
    unsigned failedPermissionId = 0;
};

// A chat message or poke, after the filters ran (Chat Logger, Auto Reply…).
struct ChatMessage {
    enum Kind { Poke = 0, Private = 1, Channel = 2, Server = 3 };  // 1..3 = TeamSpeak's TextMessageTarget
    Kind kind = Private;
    uint64 sch = 0;
    anyID from = 0, to = 0;  // to: the recipient of a private message
    QString fromName, fromUid, text;
    bool mine = false;     // sent by me (from this tab)
    bool blocked = false;  // hidden by a DOA filter
};

struct MenuItemSpec {
    PluginMenuType type = PLUGIN_MENU_TYPE_CHANNEL;
    QString text;                 // SDK context menu text (type CHANNEL/CLIENT) or top-menu leaf text
    QString topPath;              // non-empty => top menu bar item, e.g. "Mass Actions"; "" with type GLOBAL => root
    bool separatorBefore = false;
    std::function<void(uint64 sch, uint64 selectedId)> handler;
    // Context menu items only: shown right after the item of the same type with this text (another module's group,
    // e.g. the moves of Mass Actions) instead of at its module's place.
    QString placeAfter;
    Module* owner = nullptr;  // set by the core: a module CrashGuard disabled has no working menu items
};

struct HotkeySpec {
    QString keyword;      // "doa_..." (prefix added if missing)
    QString description;  // shown in TeamSpeak hotkey settings
    Module* owner = nullptr;  // set by the core: a module CrashGuard disabled has no working hotkeys
};

class Module : public QObject {
    Q_OBJECT
  public:
    virtual QString id() const = 0;
    virtual void init() {}
    virtual void shutdown() {}

    // TeamSpeak events (always delivered on the GUI thread)
    virtual void onConnectStatusChange(uint64 /*sch*/, int /*status*/, unsigned /*error*/) {}
    virtual void onClientMove(const ClientMoveEvent&) {}
    virtual void onServerError(const ServerErrorEvent&) {}
    virtual void onHotkey(const QString& /*keyword*/) {}
    virtual bool onCommand(uint64 /*sch*/, const QStringList& /*args*/) { return false; }
    // The server sent a channel's description (after requestChannelDescription).
    virtual void onChannelDescription(uint64 /*sch*/, uint64 /*channel*/, const QString& /*description*/) {}
    // Text for TeamSpeak's info panel ("DOA Plugin Extra Info") about the selected server/channel/client; empty = none.
    virtual QString infoText(uint64 /*sch*/, uint64 /*id*/, PluginItemType /*type*/) { return QString(); }
    // The server variables (uptime, clients online, anti-flood…) arrived (after requestServerVariables).
    virtual void onServerUpdated(uint64 /*sch*/) {}
    // Connection info (IP, connected time…) of a client arrived (after requestConnectionInfo).
    virtual void onConnectionInfo(uint64 /*sch*/, anyID /*client*/) {}
    // Channel tree changes. invoker 0 = the server itself.
    virtual void onChannelCreated(uint64 /*sch*/, uint64 /*channel*/, uint64 /*parent*/, anyID /*invoker*/) {}
    virtual void onChannelDeleted(uint64 /*sch*/, uint64 /*channel*/, anyID /*invoker*/, const QString& /*invokerName*/) {}
    virtual void onChannelEdited(uint64 /*sch*/, uint64 /*channel*/) {}
    virtual void onChannelMoved(uint64 /*sch*/, uint64 /*channel*/, uint64 /*newParent*/) {}
    // A channel's permission list (after requestChannelPermList): one call per permission, then Finished.
    virtual void onChannelPerm(uint64 /*sch*/, uint64 /*channel*/, unsigned /*permId*/, int /*value*/, bool /*negated*/, bool /*skip*/) {}
    virtual void onChannelPermListFinished(uint64 /*sch*/, uint64 /*channel*/) {}
    // Someone started/stopped talking (status: STATUS_TALKING / STATUS_NOT_TALKING).
    virtual void onTalkStatusChange(uint64 /*sch*/, int /*status*/, bool /*whisper*/, anyID /*client*/) {}
    // A client's variables changed (nickname, away, recording, mute…); read the new values from TeamSpeak.
    virtual void onClientUpdated(uint64 /*sch*/, anyID /*client*/) {}
    // TeamSpeak's "ServerQuery Login" created a password for me on this server.
    virtual void onQueryLoginPassword(uint64 /*sch*/, const QString& /*password*/) {}

    // Every chat message and poke of this tab, incoming (after filterPoke/filterText decided) and my own.
    // Called inside TeamSpeak's callback: only record/queue here, never open dialogs or send.
    virtual void onChatMessage(const ChatMessage&) {}
    // Incoming poke / text message (never my own). Return true to block it: TeamSpeak then ignores the message.
    virtual bool filterPoke(uint64 /*sch*/, anyID /*from*/, const QString& /*fromName*/, const QString& /*fromUid*/, const QString& /*msg*/) { return false; }
    virtual bool filterText(uint64 /*sch*/, anyID /*targetMode*/, anyID /*from*/, const QString& /*fromName*/, const QString& /*fromUid*/, const QString& /*msg*/) { return false; }

    virtual QList<MenuItemSpec> menuItems() { return {}; }
    virtual QList<HotkeySpec> hotkeys() const { return {}; }

    bool enabled() const { return disabledReason_.isEmpty(); }
    const QString& disabledReason() const { return disabledReason_; }
    // Disabled by CrashGuard: no more events, its own timers stop and its Hub connections go (shutdown still runs).
    void setDisabledByGuard(const QString& why);

  private:
    QString disabledReason_;
};

}  // namespace doa
