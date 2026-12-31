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
#include "modules/group_toggle/group_toggle_module.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/plugin.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "ui/settings_window.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <optional>

namespace doa {
namespace {

std::optional<uint64> askGroupId(uint64 sch, const ClientInfo& c)
{
    // on the heap: plugin shutdown deletes every open DOA window, also this one while it runs
    const QPointer<QDialog> d = new QDialog(mainWindowWidget());
    d->setObjectName(QStringLiteral("doa_group_id"));
    d->setWindowTitle(i18n("DOA Plugin - Add/Remove Server Group by ID"));
    auto* info = new QLabel(i18n("Client: %1\nThe group is added if %1 is not a member, otherwise it is removed.").arg(c.nickname), d);
    info->setTextFormat(Qt::PlainText);  // a nickname like "<b>x" is no markup
    auto* edit = new QLineEdit(d);
    edit->setObjectName(QStringLiteral("id"));
    edit->setValidator(new QIntValidator(1, 1000000000, edit));
    auto* name = new QLabel(i18n("Enter a server group ID"), d);
    name->setObjectName(QStringLiteral("name"));
    name->setTextFormat(Qt::PlainText);
    auto* buttons = new QDialogButtonBox(d);
    QPushButton* ok = buttons->addButton(i18n("OK"), QDialogButtonBox::AcceptRole);
    QPushButton* cancel = buttons->addButton(i18n("Cancel"), QDialogButtonBox::RejectRole);
    ok->setObjectName(QStringLiteral("ok"));
    cancel->setObjectName(QStringLiteral("cancel"));
    ok->setEnabled(false);
    ok->setDefault(true);
    QObject::connect(edit, &QLineEdit::textChanged, d, [=](const QString& t) {
        const uint64 id = t.toULongLong();
        ok->setEnabled(id > 0);
        if (id == 0) {
            name->setText(i18n("Enter a server group ID"));
            return;
        }
        const QString n = Plugin::instance().state().serverGroupName(sch, id);
        const bool member = c.serverGroups.contains(id);
        name->setText(n.isEmpty() ? i18n("%1 = Unknown group ID (the server decides)").arg(id)
                                  : (member ? i18n("%1 = %2  →  will be removed") : i18n("%1 = %2  →  will be added")).arg(QString::number(id), n));
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* form = new QFormLayout(d);
    form->addRow(info);
    form->addRow(i18n("Server group ID:"), edit);
    form->addRow(name);
    form->addRow(buttons);
    const uint64 id = d->exec() == QDialog::Accepted && d ? edit->text().toULongLong() : 0;
    delete d.data();
    return id ? std::optional<uint64>(id) : std::nullopt;
}

}  // namespace

QList<MenuItemSpec> GroupToggleModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Add/Remove Server Group by ID…"), QString(), false,
             [this](uint64 sch, uint64 selected) { toggle(sch, static_cast<anyID>(selected)); }}};
}

void GroupToggleModule::toggle(uint64 sch, anyID clientId)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    const ClientInfo c = st.client(sch, clientId);
    if (c.dbId == 0) {
        printToTab(sch, i18n("Could not read %1's database ID.").arg(c.nickname));
        return;
    }
    const auto gid = askGroupId(sch, c);
    if (!gid)
        return;
    // Re-read: membership may have changed while the dialog was open, and the client may have left (the client ID
    // may even belong to someone else now: never decide add/remove from another person's groups).
    if (!st.connected(sch)) {
        printToTab(i18n("Not connected any more; nothing was changed."));
        return;
    }
    const ClientInfo now = st.client(sch, clientId);
    if (now.uid.isEmpty() || now.uid != c.uid) {
        printToTab(sch, i18n("%1 left the server while the dialog was open; nothing was changed.").arg(c.nickname));
        return;
    }
    const bool remove = now.serverGroups.contains(*gid);
    QString groupName = st.serverGroupName(sch, *gid);
    if (groupName.isEmpty())
        groupName = i18nc("stands for the name of a server group that has no known name", "group");
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    const QString number = QString::number(*gid);
    const Pending asked{(remove ? i18n("Removed server group %1 (%2) from %3.") : i18n("Added server group %1 (%2) to %3.")).arg(groupName, number, c.nickname),
                        (remove ? i18n("Could not remove server group %1 (%2) from %3") : i18n("Could not add server group %1 (%2) to %3"))
                            .arg(groupName, number, c.nickname),
                        QStringLiteral("%1 server group %2, %3").arg(remove ? QStringLiteral("Remove") : QStringLiteral("Add"), number, c.nickname)};
    pending_.insert(QString::fromUtf8(rc), {sch, asked});
    const unsigned e = remove ? api.serverGroupDel(sch, *gid, now.dbId, rc) : api.serverGroupAdd(sch, *gid, now.dbId, rc);
    if (e != ERROR_ok) {
        pending_.remove(QString::fromUtf8(rc));
        printToTab(sch, QStringLiteral("%1: %2").arg(asked.failure, errorText(e)));
    }
}

void GroupToggleModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    for (auto it = pending_.begin(); it != pending_.end();)
        it = it.value().first == sch ? pending_.erase(it) : std::next(it);  // no answer comes for a closed connection
}

void GroupToggleModule::onServerError(const ServerErrorEvent& ev)
{
    const auto it = pending_.find(ev.returnCode);
    if (it == pending_.end())
        return;
    const auto [sch, asked] = it.value();
    pending_.erase(it);
    if (ev.error == ERROR_ok) {
        printToTab(sch, asked.success);
        logInfo(id(), asked.log + QStringLiteral(": ok"));
    } else {
        const QString error = ev.message.isEmpty() ? errorText(ev.error) : ev.message;
        printToTab(sch, QStringLiteral("%1: %2").arg(asked.failure, error));
        logWarning(id(), QStringLiteral("%1: %2").arg(asked.log, error));
    }
}

}  // namespace doa
