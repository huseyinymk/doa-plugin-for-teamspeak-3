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
#include "ui/nickname_history_window.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/tools/client_database.h"
#include "ui/client_notes_window.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<NicknameHistoryWindow> g_window;
QString when(const QDateTime& t) { return t.toString(QStringLiteral("yyyy-MM-dd HH:mm")); }
}  // namespace

void NicknameHistoryWindow::open(uint64 sch, anyID client)
{
    const ClientInfo c = Plugin::instance().state().client(sch, client);
    if (c.uid.isEmpty()) {
        printToTab(sch, i18n("That client is not known (left the server?)."));
        return;
    }
    ClientDatabaseModule::recordClient(sch, client);  // the current name is part of the history
    openUid(c.uid, c.nickname);
}

void NicknameHistoryWindow::openUid(const QString& uid, const QString& nickname)
{
    if (!ClientDatabaseModule::db()) {
        printToTab(i18n("The client database could not be opened (see the DOA Plugin log)."));
        return;
    }
    ClientDatabaseModule::recordEveryoneHere();
    if (g_window)
        g_window->close();
    g_window = new NicknameHistoryWindow(uid, nickname, mainWindowWidget());
    showInFront(g_window);
}

NicknameHistoryWindow::NicknameHistoryWindow(const QString& uid, const QString& nickname, QWidget* parent)
    : QWidget(parent, Qt::Window), uid_(uid), nickname_(nickname)
{
    setObjectName(QStringLiteral("doa_nickname_history"));
    setWindowTitle(i18n("DOA Plugin: Nickname History - %1").arg(nickname));
    setAttribute(Qt::WA_DeleteOnClose);

    uidLabel_ = new QLabel(i18n("Unique ID: %1").arg(uid), this);
    uidLabel_->setObjectName(QStringLiteral("uid"));
    uidLabel_->setTextFormat(Qt::PlainText);
    uidLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("names"));
    tree_->setHeaderLabels({i18n("Nickname"), i18n("First seen"), i18n("Last seen"), i18n("Server")});
    tree_->setRootIsDecorated(false);
    tree_->setSortingEnabled(true);
    auto* copyUid = new QPushButton(i18n("Copy Unique ID"), this);
    copyUid->setObjectName(QStringLiteral("copyUid"));
    auto* notes = new QPushButton(i18n("Client Notes…"), this);
    notes->setObjectName(QStringLiteral("notes"));
    auto* closeBtn = new QPushButton(i18n("Close"), this);
    closeBtn->setObjectName(QStringLiteral("close"));
    connect(copyUid, &QPushButton::clicked, this, [this] { setClipboardText(uid_); });
    connect(notes, &QPushButton::clicked, this, [this] { ClientNotesWindow::openUid(uid_, nickname_); });
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(copyUid);
    buttons->addWidget(notes);
    buttons->addStretch(1);
    buttons->addWidget(closeBtn);
    auto* l = new QVBoxLayout(this);
    l->addWidget(uidLabel_);
    l->addWidget(tree_, 1);
    l->addLayout(buttons);
    fill();
    sizeToScreen(this, 0.4, 0.35);
}

void NicknameHistoryWindow::fill()
{
    tree_->clear();
    ClientDb* db = ClientDatabaseModule::db();
    if (!db)
        return;
    for (const NickRow& r : db->history(uid_)) {
        auto* it = new QTreeWidgetItem(tree_);
        it->setText(0, r.nickname);
        it->setText(1, when(r.first));
        it->setText(2, when(r.last));
        it->setText(3, r.serverName);
    }
    tree_->sortByColumn(2, Qt::DescendingOrder);
    for (int c = 0; c < tree_->columnCount(); ++c)
        tree_->resizeColumnToContents(c);
}

}  // namespace doa
