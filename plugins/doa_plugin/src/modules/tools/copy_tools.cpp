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
#include "modules/tools/copy_tools.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "ui/dialogs.h"

namespace doa {

namespace {
void copy(uint64 sch, const QString& text, const QString& said)
{
    setClipboardText(text);
    printToTab(sch, said);
}

QString cachedDescription(uint64 sch, uint64 channel)
{
    char* raw = nullptr;
    QString d;
    if (ts3().getChannelVariableAsString(sch, channel, CHANNEL_DESCRIPTION, &raw) == ERROR_ok && raw) {
        d = QString::fromUtf8(raw);
        ts3().freeMemory(raw);
    }
    return d;
}
}  // namespace

QList<MenuItemSpec> CopyToolsModule::menuItems()
{
    return {
        {PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Copy Channel Name"), QString(), true,
         [](uint64 sch, uint64 cid) {
             const QString name = Plugin::instance().state().channel(sch, cid).name;
             if (name.isEmpty()) {
                 printToTab(sch, i18n("That channel does not exist any more; nothing was copied."));
                 return;
             }
             copy(sch, name, i18n("Copied the channel name \"%1\".").arg(name));
         }},
        {PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Copy Channel Description"), QString(), false,
         [this](uint64 sch, uint64 cid) { copyDescription(sch, cid); }},
        {PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Copy Unique ID"), QString(), true,
         [](uint64 sch, uint64 client) {
             const ClientInfo c = Plugin::instance().state().client(sch, static_cast<anyID>(client));
             if (c.uid.isEmpty()) {  // left between the right click and the menu click: never an empty clipboard
                 printToTab(sch, i18n("That client is not on the server any more; nothing was copied."));
                 return;
             }
             copy(sch, c.uid, i18n("Copied the unique ID of %1.").arg(c.nickname));
         }},
    };
}

void CopyToolsModule::copyDescription(uint64 sch, uint64 channel)
{
    // TeamSpeak keeps the description of a channel once it was loaded and updates it when the channel is edited.
    const QString cached = cachedDescription(sch, channel);
    if (!cached.isEmpty()) {
        copy(sch, cached, i18n("Copied the description of %1.").arg(Plugin::instance().state().channel(sch, channel).name));
        return;
    }
    // Not loaded yet (or empty): ask the server and wait for its answer.
    const auto key = qMakePair(sch, channel);
    answered(key);
    Waiting w;
    w.channelName = Plugin::instance().state().channel(sch, channel).name;
    w.timeout = after(5000, [this, sch, channel, key] {
        const QString name = answered(key);
        const QString loaded = cachedDescription(sch, channel);
        if (!loaded.isEmpty())
            copy(sch, loaded, i18n("Copied the description of %1.").arg(name));
        else
            printToTab(sch, i18n("Channel %1 has no description.").arg(name));  // the server sends nothing for an empty one
    }, this);
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    w.rc = QString::fromUtf8(rc);
    waiting_.insert(key, w);
    if (const unsigned e = api.requestChannelDescription(sch, channel, rc); e != ERROR_ok)
        printToTab(sch, i18n("Could not read the description of %1: %2").arg(answered(key), errorText(e)));
}

QString CopyToolsModule::answered(QPair<uint64, uint64> key)
{
    const Waiting w = waiting_.take(key);
    if (w.timeout) {
        w.timeout->stop();
        w.timeout->deleteLater();
    }
    return w.channelName;
}

void CopyToolsModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    for (const auto& key : waiting_.keys())
        if (key.first == sch)
            printToTab(sch, i18n("Could not read the description of %1: %2").arg(answered(key), i18n("not connected to the server any more")));
}

void CopyToolsModule::onServerError(const ServerErrorEvent& ev)
{
    if (ev.error == ERROR_ok)
        return;  // the description itself comes as an event of its own
    for (const auto& key : waiting_.keys())
        if (!ev.returnCode.isEmpty() && waiting_.value(key).rc == ev.returnCode)
            printToTab(ev.sch, i18n("Could not read the description of %1: %2").arg(answered(key), ev.message));
}

void CopyToolsModule::onChannelDescription(uint64 sch, uint64 channel, const QString& description)
{
    const auto key = qMakePair(sch, channel);
    if (!waiting_.contains(key))
        return;  // not asked by "Copy Channel Description" (Channel Backup asks for every channel)
    logInfo(id(), QStringLiteral("Description of channel %1 received (%2 characters)").arg(channel).arg(description.size()));
    const QString name = answered(key);
    if (description.isEmpty())
        printToTab(sch, i18n("Channel %1 has no description.").arg(name));
    else
        copy(sch, description, i18n("Copied the description of %1.").arg(name));
}

}  // namespace doa
