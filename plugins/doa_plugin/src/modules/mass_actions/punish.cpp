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
#include "modules/mass_actions/punish.h"

#include "core/general_settings.h"
#include "core/logger.h"
#include "core/plugin.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/i18n.h"
#include "logic/punish_logic.h"
#include "modules/backup/channel_backup.h"
#include "modules/mass_actions/common.h"
#include "modules/protection/context.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QDateTime>
#include <QHash>
#include <memory>

namespace doa::mass {
namespace {

ServerState& st() { return Plugin::instance().state(); }
IServerApi& api() { return Plugin::instance().api(); }

LastMassBan g_lastMassBan;

QString banEntries(int n) { return n == 1 ? i18n("1 ban entry") : i18n("%1 ban entries").arg(n); }  // up to 3 per client (IP, UID…)

const QString kKickServerConfirm = I18N_NOOP("%1 clients will be kicked from the server (%2 excluded). Are you sure?");
const QString kBanConfirm = I18N_NOOP("%1 clients will be banned from the server (%2 excluded). Are you sure?");

void kickFromServer(uint64 sch, const QString& title, const QString& description, std::function<bool(const ClientInfo&)> filter, bool everyone)
{
    PickerOptions o;
    o.title = title;
    o.description = description;
    o.actionButtonText = i18n("Kick %1 Clients");
    o.everyone = everyone;
    o.filter = std::move(filter);
    o.reasonField = true;
    o.confirmText = i18n(kKickServerConfirm);
    pick(sch, o, [sch, title](const PickerResult& r) {
        const QString reason = r.reason;
        runForTargets(sch, title, r, [sch, reason](anyID id, const QByteArray& rc) { return api().kickServer(sch, id, reason, rc); });
    });
}

// The ban list after a mass ban: the new entries of mine with its reason and time are this run's ("Undo Last Mass Ban");
// others I made by hand meanwhile.
void recordMassBan(uint64 sch, const QString& serverUid, int run, const QSet<uint64>& before, uint64 myDb, const QString& reason, uint64 seconds,
                   const QList<BanEntry>& afterList, const QString& afterError)
{
    if (!afterError.isEmpty()) {
        printToTab(sch, i18n("Could not read the ban list (%1): Undo Last Mass Ban is not available for this run.").arg(afterError));
        return;
    }
    QList<BanRecord> records;
    for (const BanEntry& b : afterList)
        if (b.reason.trimmed() == reason.trimmed() && b.duration == seconds)
            records.append({b.id, b.invokerDbId});
    const QList<uint64> ids = newBanIds(before, records, myDb);
    g_lastMassBan.created(serverUid, run, ids);
    logInfo(QStringLiteral("mass"), QStringLiteral("Mass ban created %1 ban entries").arg(ids.size()));
    if (!ids.isEmpty())
        printToTab(sch, i18n("%1 recorded; use Mass Actions > Undo Last Mass Ban to remove them.").arg(banEntries(ids.size())));
}

// The ban list before a mass ban has arrived: ban, then read the list again.
void banAfterList(uint64 sch, const QString& title, const PickerResult& r, uint64 myDb, const QString& serverUid, const QList<BanEntry>& beforeList,
                  const QString& beforeError, Reservation& place)
{
    if (place.cancelled())
        return;  // "Cancel Running Action" while the list was read (it said so)
    place.release();
    QSet<uint64> before;
    for (const BanEntry& b : beforeList)
        before.insert(b.id);
    const QString reason = r.reason;
    const uint64 seconds = r.banSeconds;
    const auto send = [sch, reason, seconds](anyID id, const QByteArray& rc) { return api().ban(sch, id, seconds, reason, rc); };
    if (!onServer(sch, serverUid)) {
        printToTab(sch, i18n("%1 was not run: not connected any more.").arg(title));
        return;
    }
    if (refuseWhileBusy(sch))
        return;  // (cannot be: the place was held until now)
    const int run = g_lastMassBan.started(serverUid, title, QDateTime::currentDateTime());  // "the last mass ban" is this one now
    if (!beforeError.isEmpty()) {
        // without the whole "before" list every older ban would look new: no Undo record for this run
        runForTargets(sch, title, r, send);
        printToTab(sch, i18n("Could not read the ban list (%1): Undo Last Mass Ban is not available for this run.").arg(beforeError));
        return;
    }
    runForTargets(sch, title, r, send, [sch, before, myDb, serverUid, run, reason, seconds](const ActionSummary&) {
        if (st().serverUid(sch) != serverUid) {
            printToTab(sch, i18n("The connection was lost: Undo Last Mass Ban is not available for this run."));
            return;
        }
        st().requestBanList(sch, [=](const QList<BanEntry>& afterList, const QString& afterError) {
            guarded("mass ban record", [&] { recordMassBan(sch, serverUid, run, before, myDb, reason, seconds, afterList, afterError); });
        });
    });
}

// Bans, then records which ban entries this run created (ban list before/after) for "Undo Last Mass Ban".
void runBan(uint64 sch, const QString& title, const PickerResult& r)
{
    const uint64 myDb = st().myDbId(sch);
    const QString serverUid = st().serverUid(sch);  // Undo is bound to this server, not to the tab
    const auto place = std::make_shared<Reservation>(sch, title);  // no other action starts while the list is read
    st().requestBanList(sch, [sch, title, r, myDb, serverUid, place](const QList<BanEntry>& beforeList, const QString& beforeError) {
        guarded("mass ban", [&] { banAfterList(sch, title, r, myDb, serverUid, beforeList, beforeError, *place); });
    });
}

void banFromServer(uint64 sch, const QString& title, const QString& description, std::function<bool(const ClientInfo&)> filter, bool everyone)
{
    PickerOptions o;
    o.title = title;
    o.description = description;
    o.actionButtonText = i18n("Ban %1 Clients");
    o.everyone = everyone;
    o.filter = std::move(filter);
    o.reasonField = true;
    o.banFields = true;
    o.confirmText = i18n(kBanConfirm);
    pick(sch, o, [sch, title](const PickerResult& r) { runBan(sch, title, r); });
}

void undoLastMassBan(uint64 sch)
{
    if (!st().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    const QString serverUid = st().serverUid(sch);
    const LastMassBan::Run last = g_lastMassBan.run(serverUid);
    const QList<uint64> ids = last.ids;
    if (ids.isEmpty()) {
        printToTab(sch, i18n("Nothing to undo: no bans of a last mass ban on this server are recorded in this session."));
        return;
    }
    if (refuseWhileBusy(sch))
        return;
    if (!askYesNo(mainWindowWidget(),
                  i18n("Remove the %1 made by \"%2\" on this server (%3)?")
                      .arg(banEntries(ids.size()), last.title, last.when.toString(QStringLiteral("yyyy-MM-dd HH:mm"))),
                  true))
        return;
    if (!onServer(sch, serverUid) || g_lastMassBan.run(serverUid).number != last.number) {
        printToTab(i18n("Undo Last Mass Ban: the connection or the last mass ban changed while the question was open; nothing was removed."));
        return;
    }
    QList<ActionStep> steps;
    QStringList labels;  // shown; in the order of ids
    for (uint64 id : ids) {
        labels << i18n("ban #%1").arg(id);
        steps.append({labels.last(), [sch, id](const QByteArray& rc) { return api().banDelete(sch, id, rc); }});
    }
    runSteps(sch, i18n("Undo Last Mass Ban"), steps, 0, [serverUid, ids, labels, run = last.number](const ActionSummary& s) {
        QStringList removed;  // as remainingAfterUndo() names them, whatever the language
        for (int i = 0; i < ids.size(); ++i)
            if (s.okTargets.contains(labels.at(i)))
                removed << QStringLiteral("ban #%1").arg(ids.at(i));
        g_lastMassBan.created(serverUid, run, remainingAfterUndo(ids, removed));  // failed ones stay for another try
    });
}

void deleteAllChannels(uint64 sch)
{
    if (!st().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    if (refuseWhileBusy(sch))  // before the typed confirmation and the wait for the backup, not after them
        return;
    const QString serverUid = st().serverUid(sch);
    const QList<ChannelInfo> channels = st().channels(sch);
    QList<ChannelNode> nodes;
    QHash<uint64, QString> names;
    for (const ChannelInfo& c : channels) {
        nodes.append({c.id, c.parent, c.isDefault});
        names.insert(c.id, c.name);
    }
    const QList<uint64> ids = deletableChannels(nodes);
    if (ids.isEmpty()) {
        printToTab(sch, i18n("There are no channels to delete (the default channel always stays)."));
        return;
    }
    QStringList list;
    for (uint64 id : ids)
        list << names.value(id);
    if (!confirmTyped(mainWindowWidget(), deleteAllText(list), QStringLiteral("DELETE")))
        return;
    if (!onServer(sch, serverUid)) {
        printToTab(i18n("Delete All Channels: the connection changed while the question was open; nothing was deleted."));
        return;  // these channel ids belong to the server the question was about
    }
    if (refuseWhileBusy(sch))
        return;  // something started while the confirmation was open
    QList<ActionStep> steps;
    for (uint64 id : ids)
        steps.append({names.value(id), [sch, id](const QByteArray& rc) { return api().deleteChannel(sch, id, rc); }});
    const auto place = std::make_shared<Reservation>(sch, QString());  // no other action starts while the backup completes
    const auto run = [sch, steps, place](const std::function<void()>& over) {
        if (place->cancelled()) {
            printToTab(sch, i18n("Delete All Channels was cancelled; nothing was deleted."));
            return false;
        }
        place->release();
        // called when the queue lets go of it, so also after an error that disabled Mass Actions meanwhile
        const std::shared_ptr<void> end(nullptr, [over](void*) {
            if (over)
                over();
        });
        return runSteps(sch, i18n("Delete All Channels"), steps, 0, [end](const ActionSummary&) {});
    };
    // The channel backup completes first (permissions of every channel), then marks this run for "Undo".
    if (ChannelBackupModule* backup = ChannelBackupModule::instance())
        backup->beforeDeleteAll(sch, ids, run);
    else if (askYesNo(mainWindowWidget(), i18n("Channel backup is not available: channels deleted now cannot be recreated.\n\nDelete all channels anyway?")) &&
             onServer(sch, serverUid))
        run({});
    else
        printToTab(sch, i18n("Delete All Channels was cancelled; nothing was deleted."));
}

uint64 channelBanGroup(uint64 sch)
{
    const QString serverUid = st().serverUid(sch);
    uint64 gid = GeneralSettings::channelBanGroup(Plugin::instance().settings(), serverUid);
    if (gid)
        return gid;
    for (const GroupInfo& g : st().channelGroups(sch))
        if (g.type == 1 && g.name.compare(QStringLiteral("Channel Ban"), Qt::CaseInsensitive) == 0)
            return g.id;
    return 0;
}

}  // namespace

QList<MenuItemSpec> punishTopItems()
{
    const QString sub = I18N_NOOP("Mass Actions");
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Kick All Clients from Their Channels…"), sub, false, [](uint64 sch, uint64) {
                      const uint64 def = prot::defaultChannel(sch);
                      PickerOptions o;
                      o.title = i18n("Kick All Clients from Their Channels");
                      o.description = i18n("Kick every selected client from their channel (they land in the default channel).");
                      o.actionButtonText = i18n("Kick %1 Clients");
                      o.everyone = true;
                      o.reasonField = true;
                      o.filter = [def](const ClientInfo& c) { return c.channel != def; };
                      pick(sch, o, [sch, def](const PickerResult& r) {
                          const QString reason = r.reason;
                          runForTargets(sch, i18n("Kick All Clients from Their Channels"), r, [sch, def, reason](anyID id, const QByteArray& rc) {
                              // in the default channel already: nobody can be kicked from there
                              return st().channelOf(sch, id) == def ? kStepSkipped : api().kickChannel(sch, id, reason, rc);
                          });
                      });
                  }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Kick All Clients from Server…"), sub, false, [](uint64 sch, uint64) {
                      kickFromServer(sch, i18n("Kick All Clients from Server"), i18n("Kick every selected client from the server."), nullptr, true);
                  }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Ban All Clients from Server…"), sub, false, [](uint64 sch, uint64) {
                      banFromServer(sch, i18n("Ban All Clients from Server"), i18n("Ban every selected client from the server."), nullptr, true);
                  }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Delete All Channels…"), sub, false, [](uint64 sch, uint64) { deleteAllChannels(sch); }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Undo Delete All Channels"), sub, false, [](uint64 sch, uint64) {
                      if (ChannelBackupModule* backup = ChannelBackupModule::instance())
                          backup->undoDeleteAll(sch);
                      else
                          printToTab(sch, i18n("Channel backup is not available."));
                  }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Undo Last Mass Ban"), sub, true, [](uint64 sch, uint64) { undoLastMassBan(sch); }});
    return items;
}

QList<MenuItemSpec> punishChannelItems()
{
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Kick Clients from Channel…"), QString(), true, [](uint64 sch, uint64 cid) {
                      const ChannelInfo ch = st().channel(sch, cid);
                      if (ch.isDefault) {
                          printToTab(sch, i18n("Clients cannot be kicked from the default channel."));
                          return;
                      }
                      PickerOptions o;
                      o.title = i18n("Kick Clients from Channel");
                      o.description = i18n("Kick the selected clients from \"%1\".").arg(ch.name);
                      o.actionButtonText = i18n("Kick %1 Clients");
                      o.reasonField = true;
                      o.filter = [cid](const ClientInfo& c) { return c.channel == cid; };
                      pick(sch, o, [sch, cid](const PickerResult& r) {
                          const QString reason = r.reason;
                          runForTargets(sch, i18n("Kick Clients from Channel"), r, [sch, cid, reason](anyID id, const QByteArray& rc) {
                              return st().channelOf(sch, id) == cid ? api().kickChannel(sch, id, reason, rc) : kStepSkipped;
                          });
                      });
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Channel Ban Clients…"), QString(), false, [](uint64 sch, uint64 cid) {
                      const uint64 group = channelBanGroup(sch);
                      if (!group) {
                          printToTab(sch, i18n("Choose the Channel Ban group first (General Options > This server)."));
                          SettingsWindow::showPage(QStringLiteral("general"));
                          return;
                      }
                      const ChannelInfo ch = st().channel(sch, cid);
                      PickerOptions o;
                      o.title = i18n("Channel Ban Clients");
                      o.description = (ch.isDefault ? i18n("Give the selected clients the \"%1\" channel group in \"%2\". They stay in it: nobody can be kicked from the default channel.")
                                                    : i18n("Give the selected clients the \"%1\" channel group in \"%2\" and kick them from it."))
                                          .arg(st().channelGroupName(sch, group), ch.name);
                      o.actionButtonText = i18n("Channel Ban %1 Clients");
                      o.reasonField = true;
                      o.filter = [cid](const ClientInfo& c) { return c.channel == cid; };
                      pick(sch, o, [sch, cid, group](const PickerResult& r) {
                          QList<ActionStep> steps;
                          const QString reason = r.reason;
                          const bool isDefault = st().channel(sch, cid).isDefault;
                          for (anyID id : r.targets) {
                              const QString uid = r.uids.value(id), name = targetName(sch, r, id);
                              const ClientInfo c = st().client(sch, id);
                              if (!uid.isEmpty() && c.uid != uid) {
                                  steps.append({name, [](const QByteArray&) { return kStepSkipped; }});  // left; the ID may be someone else's now
                                  continue;
                              }
                              // The channel group is stored by database ID, so it applies even if the client leaves meanwhile.
                              steps.append({i18n("%1 (group)").arg(name),
                                            [sch, cid, group, db = c.dbId](const QByteArray& rc) { return api().setChannelGroup(sch, group, cid, db, rc); }});
                              if (!isDefault)
                                  steps.append({i18n("%1 (kick)").arg(name), [sch, cid, id, reason, uid](const QByteArray& rc) {
                                                    return stillInChannel(sch, id, uid, cid) ? api().kickChannel(sch, id, reason, rc) : kStepSkipped;
                                                }});
                          }
                          runSteps(sch, i18n("Channel Ban Clients"), steps, r.excluded);
                      });
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Kick Clients from Server…"), QString(), false, [](uint64 sch, uint64 cid) {
                      kickFromServer(sch, i18n("Kick Clients from Server"),
                                     i18n("Kick the selected clients of \"%1\" from the server.").arg(st().channel(sch, cid).name),
                                     [cid](const ClientInfo& c) { return c.channel == cid; }, false);
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Ban Clients from Server…"), QString(), false, [](uint64 sch, uint64 cid) {
                      banFromServer(sch, i18n("Ban Clients from Server"),
                                    i18n("Ban the selected clients of \"%1\" from the server.").arg(st().channel(sch, cid).name),
                                    [cid](const ClientInfo& c) { return c.channel == cid; }, false);
                  }});
    return items;
}

}  // namespace doa::mass
