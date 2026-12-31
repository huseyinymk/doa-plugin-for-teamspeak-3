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
#include "ui/connection_history_window.h"

#include "core/hub.h"
#include "core/plugin.h"
#include "logic/history/address.h"
#include "logic/i18n.h"
#include "logic/info/info_format.h"
#include "logic/text_fold.h"
#include "modules/tools/connection_history.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<ConnectionHistoryWindow> g_window;
enum Col { ColServer, ColAddress, ColIp, ColNick, ColCount, ColFirst, ColLast };
QString when(const QDateTime& t) { return t.isValid() ? t.toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QString(); }
}  // namespace

void ConnectionHistoryWindow::open()
{
    if (!g_window)
        g_window = new ConnectionHistoryWindow(mainWindowWidget());
    showInFront(g_window);
}

ConnectionHistoryWindow::ConnectionHistoryWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_connection_history"));
    setWindowTitle(i18n("DOA Plugin: Connection History"));
    setAttribute(Qt::WA_DeleteOnClose);

    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("search"));
    search_->setPlaceholderText(i18n("Search server, address, IP or nickname"));
    search_->setClearButtonEnabled(true);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("history"));
    tree_->setHeaderLabels({i18n("Server"), i18n("Address"), i18n("IP:Port"), i18n("Nickname"),
                            i18n("Connections"), i18nc("column: date of the first connection", "First"), i18nc("column: date of the latest connection", "Last")});
    tree_->setRootIsDecorated(false);
    tree_->setSortingEnabled(true);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    tree_->setSelectionMode(QAbstractItemView::SingleSelection);
    auto* hint = new QLabel(i18n("Double-click to connect. Right-click for more."), this);

    auto* l = new QVBoxLayout(this);
    l->addWidget(search_);
    l->addWidget(tree_, 1);
    l->addWidget(hint);

    connect(search_, &QLineEdit::textChanged, this, &ConnectionHistoryWindow::applyFilter);
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* it) {
        if (it && !it->isHidden())  // (Enter: the current row stays current when the search hides it)
            connectTo(targetOf(it), false);
    });
    connect(tree_, &QWidget::customContextMenuRequested, this, &ConnectionHistoryWindow::showMenu);
    connect(&Hub::instance(), &Hub::historyChanged, this, &ConnectionHistoryWindow::refresh);
    refresh();
    tree_->sortByColumn(ColLast, Qt::DescendingOrder);
    sizeToScreen(this, 0.55, 0.45);
}

void ConnectionHistoryWindow::refresh()
{
    const QString selected = tree_->currentItem() ? tree_->currentItem()->data(ColServer, Qt::UserRole).toString() : QString();
    tree_->setSortingEnabled(false);
    tree_->clear();
    for (const HistoryEntry& e : ConnectionHistoryModule::store().entries()) {
        auto* it = new QTreeWidgetItem(tree_);
        it->setText(ColServer, e.serverName);
        it->setText(ColAddress, hostWithPort(e.typedHost, e.typedPort));
        it->setText(ColIp, e.resolvedIp.isEmpty() ? i18n("(not resolved)") : hostWithPort(e.resolvedIp, e.resolvedPort));
        it->setData(ColIp, Qt::UserRole, e.resolvedIp.isEmpty() ? QString() : hostWithPort(e.resolvedIp, e.resolvedPort));
        it->setText(ColNick, e.nickname);
        it->setData(ColCount, Qt::DisplayRole, e.count);
        it->setText(ColFirst, when(e.first));
        it->setText(ColLast, when(e.last));
        it->setData(ColServer, Qt::UserRole, e.key);
        it->setData(ColAddress, Qt::UserRole, e.typedHost);
        it->setData(ColAddress, Qt::UserRole + 1, e.typedPort);
        it->setData(ColServer, Qt::UserRole + 1, e.serverName);
        it->setData(ColNick, Qt::UserRole, e.nickname);
        if (e.key == selected)
            tree_->setCurrentItem(it);
    }
    tree_->setSortingEnabled(true);
    for (int c = 0; c < tree_->columnCount(); ++c)
        tree_->resizeColumnToContents(c);
    applyFilter();
}

void ConnectionHistoryWindow::applyFilter()
{
    const QString f = searchFold(search_->text().trimmed());  // case, Turkish İ/ı, NFC
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* it = tree_->topLevelItem(i);
        bool match = f.isEmpty();
        for (int c = 0; !match && c <= ColNick; ++c)
            match = searchFold(it->text(c)).contains(f);
        it->setHidden(!match);
    }
}

ConnectionHistoryWindow::Target ConnectionHistoryWindow::targetOf(const QTreeWidgetItem* it)
{
    Target t;
    const QString host = it->data(ColAddress, Qt::UserRole).toString();
    const auto port = static_cast<quint16>(it->data(ColAddress, Qt::UserRole + 1).toUInt());
    // a name without the default port (most likely none was typed): with a port, TeamSpeak may not ask for the server's
    // DNS record, which can name another one
    t.address = port == kDefaultPort && !parseAddress(host).isIp ? host : hostWithPort(host, port);
    t.label = it->data(ColServer, Qt::UserRole + 1).toString();
    t.nickname = it->data(ColNick, Qt::UserRole).toString();
    t.ipPort = it->data(ColIp, Qt::UserRole).toString();
    return t;
}

void ConnectionHistoryWindow::connectTo(const Target& t, bool newTab)
{
    if (t.address.isEmpty() || !ts3().guiConnect)
        return;
    const QByteArray address = t.address.toUtf8();
    const QByteArray label = t.label.toUtf8();
    const QByteArray nick = t.nickname.toUtf8();
    uint64 sch = 0;
    ts3().guiConnect(newTab ? PLUGIN_CONNECT_TAB_NEW : PLUGIN_CONNECT_TAB_CURRENT, label.constData(), address.constData(), "", nick.constData(), "",
                     "", "", "", "", "", "", "", "", &sch);
}

void ConnectionHistoryWindow::showMenu(const QPoint& pos)
{
    QTreeWidgetItem* it = tree_->itemAt(pos);
    if (!it)
        return;
    // Values, not the item: the list may be rebuilt (a lookup finished) while the menu is open.
    const Target t = targetOf(it);
    auto* menu = new QMenu(this);  // (not on the stack: plugin shutdown deletes this window, also while a question of the menu is open)
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("historyMenu"));
    menu->addAction(i18n("Connect"), this, [this, t] { connectTo(t, false); });
    menu->addAction(i18n("Connect in New Tab"), this, [this, t] { connectTo(t, true); });
    menu->addSeparator();
    menu->addAction(i18n("Copy Address"), this, [t] { setClipboardText(t.address); });
    QAction* copyIp = menu->addAction(i18n("Copy IP:Port"), this, [t] { setClipboardText(t.ipPort); });
    copyIp->setEnabled(!t.ipPort.isEmpty());
    menu->addSeparator();
    const QString key = it->data(ColServer, Qt::UserRole).toString();
    const QString name = it->text(ColServer);
    menu->addAction(i18n("Delete"), this, [this, key, name] {
        if (askYesNo(this, i18n("Remove %1 from the connection history?").arg(name)))
            ConnectionHistoryModule::remove(key);
    });
    menu->popup(tree_->viewport()->mapToGlobal(pos));
}

}  // namespace doa
