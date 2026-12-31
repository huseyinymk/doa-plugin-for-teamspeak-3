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
#include "modules/mass_actions/moves.h"

#include "core/plugin.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/talk_power.h"
#include "modules/mass_actions/common.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QPointer>
#include <QPushButton>
#include <optional>

namespace doa::mass {
namespace {

ServerState& st() { return Plugin::instance().state(); }
IServerApi& api() { return Plugin::instance().api(); }

// Moves the picked clients into `target`; asks for the channel password first when needed. `mine`: the channel I am in
// (the title says "my channel"); when I am somewhere else by the time Run is clicked, nobody is moved.
void moveInto(uint64 sch, uint64 target, uint64 mine, const QString& title, const QString& description, std::function<bool(const ClientInfo&)> filter, bool everyone)
{
    if (!st().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    const std::optional<QString> password = passwordForMove(sch, target, title);
    if (!password)
        return;
    PickerOptions o;
    o.title = title;
    o.description = description;
    o.actionButtonText = i18n("Move %1 Clients");
    o.everyone = everyone;
    o.enterRuns = true;  // moves are harmless and undoable: Enter applies at once
    o.filter = [filter, target](const ClientInfo& c) { return c.channel != target && (!filter || filter(c)); };
    pick(sch, o, [sch, target, mine, title, password = *password](const PickerResult& r) {
        if (mine && st().myChannel(sch) != mine) {
            printToTab(sch, i18n("%1: you are in another channel now; nobody was moved.").arg(title));
            return;
        }
        runForTargets(sch, title, r, [sch, target, password](anyID id, const QByteArray& rc) { return api().move(sch, id, target, password, rc); });
    });
}

struct GroupChoice {
    uint64 group = 0;
    QString name;
    bool invert = false;
};

std::optional<GroupChoice> chooseServerGroup(uint64 sch)
{
    const QList<GroupInfo> groups = st().serverGroups(sch);
    if (groups.isEmpty()) {
        printToTab(sch, i18n("The server group list is not loaded yet; try again in a moment."));
        return std::nullopt;
    }
    // on the heap: plugin shutdown deletes every open DOA window, also this one while it runs
    const QPointer<QDialog> d = new QDialog(mainWindowWidget());
    d->setObjectName(QStringLiteral("doa_group_pick"));
    d->setWindowTitle(i18n("DOA Plugin - Move Server Group to My Channel"));
    auto* combo = new QComboBox(d);
    combo->setObjectName(QStringLiteral("group"));
    for (const GroupInfo& g : groups)
        combo->addItem(QStringLiteral("%1 (%2)").arg(g.name, QString::number(g.id)), static_cast<qulonglong>(g.id));
    auto* invert = new QCheckBox(i18n("Move clients that are NOT in this group"), d);
    invert->setObjectName(QStringLiteral("invert"));
    auto* buttons = new QDialogButtonBox(d);
    QPushButton* ok = buttons->addButton(i18n("Next"), QDialogButtonBox::AcceptRole);
    QPushButton* cancel = buttons->addButton(i18n("Cancel"), QDialogButtonBox::RejectRole);
    ok->setObjectName(QStringLiteral("ok"));
    cancel->setObjectName(QStringLiteral("cancel"));
    ok->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* form = new QFormLayout(d);
    form->addRow(i18n("Server group:"), combo);
    form->addRow(invert);
    form->addRow(buttons);
    std::optional<GroupChoice> choice;
    if (d->exec() == QDialog::Accepted && d)
        choice = GroupChoice{combo->currentData().toULongLong(), combo->currentText(), invert->isChecked()};
    delete d.data();
    return choice;
}

}  // namespace

void moveAllToMe(uint64 sch)
{
    const uint64 mine = st().myChannel(sch);
    moveInto(sch, mine, mine, i18n("Move All Clients to My Channel"), i18n("Move every selected client on the server into your channel."),
             nullptr, true);
}

QList<MenuItemSpec> moveTopItems()
{
    const QString sub = I18N_NOOP("Mass Actions");
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Move All Clients to My Channel…"), sub, true, [](uint64 sch, uint64) { moveAllToMe(sch); }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Move Server Group to My Channel…"), sub, false, [](uint64 sch, uint64) {
                      if (!st().connected(sch)) {
                          printToTab(i18n("Not connected to a server."));
                          return;
                      }
                      const QString serverUid = st().serverUid(sch);
                      const auto choice = chooseServerGroup(sch);
                      if (!choice)
                          return;
                      if (!onServer(sch, serverUid)) {
                          printToTab(i18n("Move Server Group to My Channel: the connection changed while the group was chosen; nobody was moved."));
                          return;
                      }
                      const uint64 gid = choice->group;
                      const bool invert = choice->invert;
                      const uint64 mine = st().myChannel(sch);
                      moveInto(sch, mine, mine, i18n("Move Server Group to My Channel"),
                               (invert ? i18n("Move clients that are not in %1 into your channel.") : i18n("Move members of %1 into your channel."))
                                   .arg(choice->name),
                               [gid, invert](const ClientInfo& c) { return c.serverGroups.contains(gid) != invert; }, true);
                  }});
    return items;
}

QList<MenuItemSpec> moveChannelItems()
{
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Move Clients to My Channel…"), QString(), true, [](uint64 sch, uint64 cid) {
                      const uint64 mine = st().myChannel(sch);
                      moveInto(sch, mine, mine, i18n("Move Clients to My Channel"),
                               i18n("Move the selected clients of \"%1\" into your channel.").arg(st().channel(sch, cid).name),
                               [cid](const ClientInfo& c) { return c.channel == cid; }, false);
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Move My Channel's Clients Here…"), QString(), false, [](uint64 sch, uint64 cid) {
                      const uint64 mine = st().myChannel(sch);
                      moveInto(sch, cid, mine, i18n("Move My Channel's Clients Here"),
                               i18n("Move the selected clients of your channel into \"%1\".").arg(st().channel(sch, cid).name),
                               [mine](const ClientInfo& c) { return c.channel == mine; }, false);
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Move All Clients from Server Here…"), QString(), false, [](uint64 sch, uint64 cid) {
                      moveInto(sch, cid, 0, i18n("Move All Clients from Server Here"),
                               i18n("Move every selected client on the server into \"%1\".").arg(st().channel(sch, cid).name), nullptr, true);
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Give Talk Power to Clients in Channel…"), QString(), false, [](uint64 sch, uint64 cid) {
                      const ChannelInfo ch = st().channel(sch, cid);
                      if (ch.neededTalkPower <= 0) {
                          printToTab(sch, i18n("\"%1\" is not a moderated channel; everyone can already talk there.").arg(ch.name));
                          return;
                      }
                      const int needed = ch.neededTalkPower;
                      PickerOptions o;
                      o.title = i18n("Give Talk Power");
                      o.description = i18n("Grant talk power to the selected clients in \"%1\" who cannot talk yet (needed talk power: %2).")
                                          .arg(ch.name, QString::number(needed));
                      o.actionButtonText = i18n("Give Talk Power to %1 Clients");
                      o.filter = [cid, needed](const ClientInfo& c) { return c.channel == cid && needsTalkPower(c.talkPower, c.talker, needed); };
                      pick(sch, o, [sch, cid](const PickerResult& r) {
                          runForTargets(sch, i18n("Give Talk Power"), r, [sch, cid](anyID id, const QByteArray& rc) {
                              // (it would count for the channel they are in by then)
                              return st().channelOf(sch, id) == cid ? api().setTalker(sch, id, true, rc) : kStepSkipped;
                          });
                      });
                  }});
    return items;
}

}  // namespace doa::mass
