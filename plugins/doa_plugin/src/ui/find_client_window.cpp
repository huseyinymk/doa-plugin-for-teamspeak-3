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
#include "ui/find_client_window.h"

#include "core/action_queue.h"
#include "core/hub.h"
#include "core/plugin.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "modules/tools/client_database.h"
#include "ui/dialogs.h"
#include "ui/nickname_history_window.h"
#include "ui/server_tabs.h"
#include "ui/settings_window.h"

#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<FindClientWindow> g_window;
enum Col { ColName, ColServer, ColChannel, ColUid };
constexpr int kRoleIndex = Qt::UserRole;
}  // namespace

void FindClientWindow::open()
{
    if (!g_window)
        g_window = new FindClientWindow(mainWindowWidget());
    showInFront(g_window);
    g_window->query_->setFocus();
}

FindClientWindow::FindClientWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_find_client"));
    setWindowTitle(i18n("DOA Plugin: Find Client"));
    setAttribute(Qt::WA_DeleteOnClose);
    // the server's answer to "Go to Their Channel" (wrong password, channel full, not enough power…)
    connect(&Hub::instance(), &Hub::serverError, this, [this](const ServerErrorEvent& ev) {
        if (joinRc_.isEmpty() || ev.returnCode != joinRc_)
            return;
        joinRc_.clear();
        status_->setText(ev.error == ERROR_ok ? i18n("Joined %1.").arg(joinName_) : i18n("Could not join %1: %2").arg(joinName_, ev.message));
    });

    query_ = new QLineEdit(this);
    query_->setObjectName(QStringLiteral("query"));
    query_->setPlaceholderText(i18n("Nickname (any part) or the start of a unique ID"));
    query_->setClearButtonEnabled(true);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("results"));
    tree_->setHeaderLabels({i18n("Nickname"), i18n("Server"), i18n("Channel / Last seen"), i18n("Unique ID")});
    for (int c = 0; c < tree_->columnCount(); ++c)
        tree_->resizeColumnToContents(c);  // the titles, until there are results
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    status_ = new QLabel(i18n("Double click an online client to go to their channel."), this);
    status_->setObjectName(QStringLiteral("status"));
    status_->setTextFormat(Qt::PlainText);  // names like "<b>x" are no markup
    status_->setWordWrap(true);
    debounce_ = new QTimer(this);
    debounce_->setSingleShot(true);
    debounce_->setInterval(250);

    connect(query_, &QLineEdit::textChanged, debounce_, qOverload<>(&QTimer::start));
    connect(debounce_, &QTimer::timeout, this, &FindClientWindow::search);
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* it) {
        const QVariant v = it ? it->data(ColName, kRoleIndex) : QVariant();
        if (v.isValid() && v.toInt() < results_.size() && results_.at(v.toInt()).online)
            join(results_.at(v.toInt()));
    });
    connect(tree_, &QTreeWidget::customContextMenuRequested, this, &FindClientWindow::showMenu);

    auto* l = new QVBoxLayout(this);
    l->addWidget(query_);
    l->addWidget(tree_, 1);
    l->addWidget(status_);
    sizeToScreen(this, 0.45, 0.45);
}

QList<FoundClient> FindClientWindow::onlineClients()
{
    QList<FoundClient> out;
    ServerState& st = Plugin::instance().state();
    uint64* handlers = nullptr;
    if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
        return out;
    QList<uint64> tabs;
    const uint64 current = ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0;
    for (uint64* p = handlers; *p; ++p)
        if (st.connected(*p) && !prot::isForeignTab(*p))
            *p == current ? tabs.prepend(*p) : tabs.append(*p);
    ts3().freeMemory(handlers);
    // Two of my tabs may be on one server: everyone there is listed once (through the tab in front, if it is one of
    // them), and my own tabs never.
    const MyConnections mine = prot::myConnections();
    QSet<QPair<QString, anyID>> listed;
    for (uint64 sch : std::as_const(tabs)) {
        const QString server = st.serverName(sch), serverUid = st.serverUid(sch);
        anyID* ids = nullptr;
        if (ts3().getClientList(sch, &ids) != ERROR_ok || !ids)
            continue;
        QHash<uint64, QString> channelNames;  // one read per channel, not per client (this runs while typing)
        for (anyID* p = ids; *p; ++p) {
            const QPair<QString, anyID> key{serverUid, *p};
            if (listed.contains(key) || mine.isMyClient(sch, *p) || st.isQuery(sch, *p))
                continue;
            listed.insert(key);
            const uint64 channel = st.channelOf(sch, *p);
            auto name = channelNames.constFind(channel);
            if (name == channelNames.cend())
                name = channelNames.insert(channel, st.channel(sch, channel).name);
            out.append({sch, server, name.value(), st.nickname(sch, *p), st.uid(sch, *p), true, QDateTime::currentDateTime()});
        }
        ts3().freeMemory(ids);
    }
    return out;
}

void FindClientWindow::search()
{
    tree_->clear();
    const QString text = query_->text();
    QList<FoundClient> seen;
    if (ClientDb* db = ClientDatabaseModule::db())
        for (const SeenClient& s : db->search(text, 200))
            seen.append({0, s.serverName, QString(), s.nickname, s.uid, false, s.lastSeen});
    results_ = findClients(text, onlineClients(), seen);
    auto* online = new QTreeWidgetItem(tree_, {i18nc("group: clients who are online now", "Online")});
    auto* before = new QTreeWidgetItem(tree_, {i18n("Seen before")});
    for (int i = 0; i < results_.size(); ++i) {
        const FoundClient& c = results_.at(i);
        auto* it = new QTreeWidgetItem(c.online ? online : before);
        it->setText(ColName, c.nickname);
        it->setText(ColServer, c.serverName);
        it->setText(ColChannel, c.online ? c.channelName : c.lastSeen.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
        it->setText(ColUid, c.uid);
        it->setData(ColName, kRoleIndex, i);
    }
    online->setText(ColName, i18n("Online (%1)").arg(online->childCount()));
    before->setText(ColName, i18n("Seen before (%1)").arg(before->childCount()));
    tree_->expandAll();
    for (int c = 0; c < tree_->columnCount(); ++c)
        tree_->resizeColumnToContents(c);
    status_->setText(text.trimmed().isEmpty() ? i18n("Type a nickname or the start of a unique ID.")
                                              : i18n("%1 result(s). Double click an online client to go to their channel.").arg(results_.size()));
}

void FindClientWindow::join(FoundClient c)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(c.sch)) {
        status_->setText(i18n("Not connected to %1 any more.").arg(c.serverName));
        return;
    }
    // where they are now (they may have moved since the search); connected more than once: the one with this nickname
    uint64 channel = 0;
    for (const ClientInfo& ci : st.clients(c.sch))
        if (ci.uid == c.uid && (!channel || ci.nickname == c.nickname))
            channel = ci.channel;
    if (!channel) {
        status_->setText(i18n("%1 left %2.").arg(c.nickname, c.serverName));
        return;
    }
    // the tab comes to the front a moment later (nothing more happens if this window is closed by then)
    activateServerTab(c.sch, this, [this, c, channel](bool) { joinChannel(c, channel); });
}

void FindClientWindow::joinChannel(const FoundClient& c, uint64 channel)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(c.sch))
        return;
    if (st.myChannel(c.sch) == channel) {
        status_->setText(i18n("You are already in %1's channel.").arg(c.nickname));
        return;
    }
    QString password;
    const ChannelInfo ch = st.channel(c.sch, channel);
    if (ch.password) {
        const auto pw = askPassword(this, ch.name);
        if (!pw)
            return;
        password = *pw;
    }
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    const unsigned e = api.move(c.sch, st.me(c.sch), channel, password, rc);
    if (e != ERROR_ok) {
        status_->setText(i18n("Could not join %1: %2").arg(ch.name, errorText(e)));
        return;
    }
    status_->setText(i18n("Joining %1 (%2)…").arg(ch.name, c.nickname));
    joinRc_ = QString::fromUtf8(rc);  // the answer goes to the status line (see the constructor)
    joinName_ = ch.name;
}

void FindClientWindow::showMenu(const QPoint& pos)
{
    QTreeWidgetItem* it = tree_->itemAt(pos);
    const QVariant v = it ? it->data(ColName, kRoleIndex) : QVariant();
    if (!v.isValid() || v.toInt() >= results_.size())
        return;
    const FoundClient c = results_.at(v.toInt());
    auto* menu = new QMenu(this);  // (not on the stack: plugin shutdown deletes this window, also while a question of the menu is open)
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("findMenu"));
    if (c.online)
        menu->addAction(i18n("Go to Their Channel"), this, [this, c] { join(c); });
    menu->addAction(i18n("Copy Unique ID"), this, [c] { setClipboardText(c.uid); });
    menu->addAction(i18n("Nickname History…"), this, [c] { NicknameHistoryWindow::openUid(c.uid, c.nickname); });
    menu->popup(tree_->viewport()->mapToGlobal(pos));
}

}  // namespace doa
