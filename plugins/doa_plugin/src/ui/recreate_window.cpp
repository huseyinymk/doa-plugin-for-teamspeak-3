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
#include "ui/recreate_window.h"

#include "core/hub.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/backup/channel_backup.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<RecreateWindow> g_window;
enum Col { ColWhen, ColChannel, ColBy, ColPerms };

QPushButton* button(QWidget* parent, const char* name, const QString& text)
{
    auto* b = new QPushButton(text, parent);
    b->setObjectName(QLatin1String(name));
    return b;
}
}  // namespace

void RecreateWindow::open(uint64 sch)
{
    if (!Plugin::instance().state().connected(sch)) {
        printToTab(i18n("Connect to a server first."));
        return;
    }
    if (!ChannelBackupModule::instance()) {
        printToTab(i18n("Channel backup is not available."));
        return;
    }
    if (g_window && g_window->sch_ != sch) {
        closeWhenNoDialog(g_window);
        g_window.clear();  // close() only schedules the delete: never show that window again
    }
    if (!g_window)
        g_window = new RecreateWindow(sch, mainWindowWidget());
    g_window->fill();
    showInFront(g_window);
}

RecreateWindow::RecreateWindow(uint64 sch, QWidget* parent) : QWidget(parent, Qt::Window), sch_(sch)
{
    setObjectName(QStringLiteral("doa_recreate_channels"));
    serverUid_ = Plugin::instance().state().serverUid(sch);
    setWindowTitle(i18n("DOA Plugin: Recreate Deleted Channels - %1").arg(Plugin::instance().state().serverName(sch)));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* intro = new QLabel(i18n("Channels deleted on this server (the last 50, and the whole last Delete All Channels run). A recreated channel gets its settings, description and "
                                            "permissions back; its missing parent channels and the sub-channels deleted with it come too."),
                             this);
    intro->setWordWrap(true);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("channels"));
    tree_->setHeaderLabels({i18n("Deleted at"), i18n("Channel"), i18nc("column: who deleted the channel", "By"), i18n("Permissions saved")});
    tree_->setRootIsDecorated(false);
    tree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree_->header()->setStretchLastSection(false);
    tree_->header()->setSectionResizeMode(ColChannel, QHeaderView::Stretch);
    moveBack_ = new QCheckBox(i18n("Move the previous occupants back"), this);
    moveBack_->setObjectName(QStringLiteral("moveBack"));
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("status"));
    status_->setWordWrap(true);

    recreate_ = button(this, "recreate", i18n("Recreate"));
    auto* remove = button(this, "remove", i18n("Remove from List"));
    auto* closeBtn = button(this, "close", i18n("Close"));
    connect(recreate_, &QPushButton::clicked, this, &RecreateWindow::recreateSelected);
    connect(remove, &QPushButton::clicked, this, &RecreateWindow::removeSelected);
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);
    connect(tree_, &QTreeWidget::itemActivated, this, &RecreateWindow::recreateSelected);  // double click or Enter

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(recreate_);
    buttons->addWidget(remove);
    buttons->addStretch(1);
    buttons->addWidget(closeBtn);
    auto* l = new QVBoxLayout(this);
    l->addWidget(intro);
    l->addWidget(tree_, 1);
    l->addWidget(moveBack_);
    l->addWidget(status_);
    l->addLayout(buttons);

    connect(&Hub::instance(), &Hub::channelBackupChanged, this, [this](const QString& uid) {
        uid == serverUid_ ? fill() : updateState();  // only one run at a time, on whatever server
    });
    connect(&Hub::instance(), &Hub::connectStatusChanged, this, [this](uint64 sch, int status) {
        if (sch == sch_ && status == STATUS_DISCONNECTED)
            closeWhenNoDialog(this);  // never while one of its dialogs is open
    });
    sizeToScreen(this, 0.45, 0.45);
}

void RecreateWindow::fill()
{
    ChannelBackupModule* m = ChannelBackupModule::instance();
    const QStringList selected = selectedKeys();
    tree_->clear();
    if (!m)
        return;
    const QList<ChannelSnapshot> list = m->deleted(serverUid_);
    for (int i = list.size() - 1; i >= 0; --i) {  // newest first
        const ChannelSnapshot& s = list.at(i);
        auto* item = new QTreeWidgetItem(tree_);
        item->setText(ColWhen, s.deletedAt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        item->setText(ColChannel, s.path.isEmpty() ? s.name : s.path);
        const QString by = s.deletedBy == QLatin1String("the server") ? i18n("the server") : s.deletedBy;  // stored in English
        item->setText(ColBy, s.batch.isEmpty() ? by : i18n("%1 (Delete All Channels)").arg(by));
        item->setText(ColPerms, s.permsKnown ? i18n("Yes (%1)").arg(s.perms.size()) : i18n("No"));
        const QString key = ChannelBackupModule::key(s);
        item->setData(ColWhen, Qt::UserRole, key);
        item->setSelected(selected.contains(key));
    }
    for (int c = 0; c < tree_->columnCount(); ++c)
        if (c != ColChannel)
            tree_->resizeColumnToContents(c);
    updateState();
}

void RecreateWindow::updateState()
{
    ChannelBackupModule* m = ChannelBackupModule::instance();
    const bool running = m && m->recreating();
    recreate_->setEnabled(!running);
    const int count = tree_->topLevelItemCount();
    status_->setText(running      ? i18n("Recreating… the result is shown in the chat.")
                     : count == 0 ? i18n("No deleted channels were recorded on this server.")
                                  : i18n("%1 deleted channel(s). Select the ones to recreate (Ctrl/Shift+click for several).").arg(count));
}

QStringList RecreateWindow::selectedKeys() const
{
    QStringList keys;
    for (const QTreeWidgetItem* item : tree_->selectedItems())
        keys << item->data(ColWhen, Qt::UserRole).toString();
    return keys;
}

void RecreateWindow::recreateSelected()
{
    ChannelBackupModule* m = ChannelBackupModule::instance();
    const QStringList keys = selectedKeys();
    if (!m || keys.isEmpty()) {
        status_->setText(i18n("Select the channels to recreate first."));
        return;
    }
    if (!Plugin::instance().state().connected(sch_)) {
        status_->setText(i18n("Not connected to the server any more."));
        return;
    }
    if (!m->recreating())  // (a double click works also while the button is off)
        m->recreate(sch_, keys, moveBack_->isChecked());
    updateState();
}

void RecreateWindow::removeSelected()
{
    ChannelBackupModule* m = ChannelBackupModule::instance();
    const QStringList keys = selectedKeys();
    if (!m || keys.isEmpty()) {
        status_->setText(i18n("Select the entries to remove first."));
        return;
    }
    const QString question = keys.size() == 1 ? i18n("Remove 1 entry from the list? It cannot be recreated afterwards.")
                                          : i18n("Remove %1 entries from the list? They cannot be recreated afterwards.").arg(keys.size());
    if (!askYesNo(this, question))
        return;
    m->removeDeleted(serverUid_, keys);
}

}  // namespace doa
