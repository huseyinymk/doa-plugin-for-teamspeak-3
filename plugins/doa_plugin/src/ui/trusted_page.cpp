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
#include "ui/trusted_page.h"

#include "logic/protection/group_lists.h"

#include "core/hub.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "core/trusted_list.h"
#include "logic/i18n.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {
namespace {
QTreeWidget* makeGroupTree(QWidget* parent, const QString& name)
{
    auto* t = new QTreeWidget(parent);
    t->setObjectName(name);
    t->setHeaderLabels({i18n("Group"), i18n("ID")});
    t->setRootIsDecorated(false);
    t->header()->setStretchLastSection(false);
    t->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    return t;
}

void fillGroups(QTreeWidget* t, const QList<GroupInfo>& groups, const QList<uint64>& trusted)
{
    t->clear();
    for (const auto& g : groups) {
        auto* it = new QTreeWidgetItem(t, {g.name, QString::number(g.id)});
        it->setData(0, Qt::UserRole, static_cast<qulonglong>(g.id));
        it->setCheckState(0, trusted.contains(g.id) ? Qt::Checked : Qt::Unchecked);
    }
}

QList<uint64> shownGroups(QTreeWidget* t)
{
    QList<uint64> ids;
    for (int i = 0; i < t->topLevelItemCount(); ++i)
        ids << t->topLevelItem(i)->data(0, Qt::UserRole).toULongLong();
    return ids;
}

QList<uint64> checkedGroups(QTreeWidget* t)
{
    QList<uint64> ids;
    for (int i = 0; i < t->topLevelItemCount(); ++i)
        if (t->topLevelItem(i)->checkState(0) == Qt::Checked)
            ids.append(t->topLevelItem(i)->data(0, Qt::UserRole).toULongLong());
    return ids;
}
}  // namespace

TrustedPage::TrustedPage(QWidget* parent) : SettingsPage(parent)
{
    auto* intro = new QLabel(i18n("Trusted clients and groups start unticked in every mass action. "
                                            "Clients are trusted on all servers; groups only on the current server."),
                             this);
    intro->setWordWrap(true);

    auto* tabs = new QTabWidget(this);
    tabs->setUsesScrollButtons(false);  // the window grows until every tab fits, however long its text is
    auto* clientsTab = new QWidget(tabs);
    clients_ = new QTreeWidget(clientsTab);
    clients_->setObjectName(QStringLiteral("trustedClients"));
    clients_->setHeaderLabels({i18n("Nickname"), i18n("Unique ID")});
    clients_->setRootIsDecorated(false);
    clients_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto* remove = new QPushButton(i18n("Remove Selected"), clientsTab);
    remove->setObjectName(QStringLiteral("removeClient"));
    connect(remove, &QPushButton::clicked, this, [this] {
        for (QTreeWidgetItem* it : clients_->selectedItems()) {
            removed_.insert(it->text(1));
            delete it;
        }
    });
    auto* hint = new QLabel(i18n("Add clients with right click > DOA Plugin > Add to / Remove from Trusted List."), clientsTab);
    auto* cl = new QVBoxLayout(clientsTab);
    cl->addWidget(clients_);
    auto* row = new QHBoxLayout;
    row->addWidget(hint, 1);
    row->addWidget(remove);
    cl->addLayout(row);
    tabs->addTab(clientsTab, i18n("Clients"));

    serverGroups_ = makeGroupTree(tabs, QStringLiteral("trustedServerGroups"));
    channelGroups_ = makeGroupTree(tabs, QStringLiteral("trustedChannelGroups"));
    tabs->addTab(serverGroups_, i18n("Server Groups"));
    tabs->addTab(channelGroups_, i18n("Channel Groups"));

    serverNote_ = new QLabel(this);
    serverNote_->setTextFormat(Qt::PlainText);
    auto* root = new QVBoxLayout(this);
    root->addWidget(intro);
    root->addWidget(tabs, 1);
    root->addWidget(serverNote_);
    connect(&Hub::instance(), &Hub::trustedClientChanged, this, &TrustedPage::clientChanged);
}

void TrustedPage::clientChanged(const QString& uid, const QString& nickname, bool trusted)
{
    QTreeWidgetItem* row = nullptr;
    for (int i = 0; i < clients_->topLevelItemCount() && !row; ++i)
        if (clients_->topLevelItem(i)->text(1) == uid)
            row = clients_->topLevelItem(i);
    if (!trusted) {
        delete row;  // (apply() gets here too, for rows that are already gone)
        return;
    }
    removed_.remove(uid);  // trusted again after it was taken out here: it stays
    if (row)
        row->setText(0, nickname);
    else
        new QTreeWidgetItem(clients_, {nickname, uid});
}

void TrustedPage::load()
{
    TrustedList& trusted = Plugin::instance().trusted();
    removed_.clear();
    clients_->clear();
    for (const auto& [uid, nick] : trusted.clients())
        new QTreeWidgetItem(clients_, {nick, uid});

    ServerState& state = Plugin::instance().state();
    const uint64 sch = ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0;
    if (!state.connected(sch)) {
        serverUid_.clear();
        serverGroups_->clear();
        channelGroups_->clear();
        serverGroups_->setEnabled(false);
        channelGroups_->setEnabled(false);
        serverNote_->setText(i18n("Not connected: connect to a server to edit its trusted groups."));
        return;
    }
    serverUid_ = state.serverUid(sch);
    serverGroups_->setEnabled(true);
    channelGroups_->setEnabled(true);
    fillGroups(serverGroups_, state.serverGroups(sch), trusted.serverGroups(serverUid_));
    fillGroups(channelGroups_, state.channelGroups(sch), trusted.channelGroups(serverUid_));
    serverNote_->setText(i18n("Groups of server: %1").arg(state.serverName(sch)));
}

void TrustedPage::apply()
{
    TrustedList& trusted = Plugin::instance().trusted();
    for (const QString& uid : std::as_const(removed_))
        trusted.removeClient(uid);
    removed_.clear();
    if (!serverUid_.isEmpty()) {
        // groups TeamSpeak had not sent yet (not shown) stay as they were stored
        trusted.setServerGroups(serverUid_, mergeShownGroups(trusted.serverGroups(serverUid_), shownGroups(serverGroups_), checkedGroups(serverGroups_)));
        trusted.setChannelGroups(serverUid_, mergeShownGroups(trusted.channelGroups(serverUid_), shownGroups(channelGroups_), checkedGroups(channelGroups_)));
        emit Hub::instance().protectionSettingsChanged();
    }
}

}  // namespace doa
