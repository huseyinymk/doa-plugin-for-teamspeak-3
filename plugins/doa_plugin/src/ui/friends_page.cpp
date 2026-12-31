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
#include "ui/friends_page.h"

#include "core/hub.h"
#include "logic/i18n.h"
#include "logic/tools/uid.h"
#include "modules/notify/friend_notifier.h"
#include "modules/tools/client_database.h"
#include "ui/dialogs.h"

#include <QCheckBox>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

FriendsPage::FriendsPage(QWidget* parent) : SettingsPage(parent)
{
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("friends"));
    tree_->setHeaderLabels({i18nc("name you give to a friend", "Label"), i18n("Unique ID"), i18n("Last seen")});
    tree_->setRootIsDecorated(false);
    tree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree_->setMinimumHeight(160);
    auto* add = new QPushButton(i18n("Add…"), this);
    add->setObjectName(QStringLiteral("add"));
    auto* edit = new QPushButton(i18n("Edit Label…"), this);
    edit->setObjectName(QStringLiteral("editLabel"));
    auto* remove = new QPushButton(i18n("Remove"), this);
    remove->setObjectName(QStringLiteral("remove"));
    connect(add, &QPushButton::clicked, this, &FriendsPage::addFriend);
    connect(edit, &QPushButton::clicked, this, &FriendsPage::editLabel);
    connect(tree_, &QTreeWidget::itemActivated, this, &FriendsPage::editLabel);
    connect(remove, &QPushButton::clicked, this, [this] {
        QList<int> rows;
        for (QTreeWidgetItem* it : tree_->selectedItems())
            rows << tree_->indexOfTopLevelItem(it);
        std::sort(rows.begin(), rows.end(), std::greater<int>());
        for (int r : rows)
            friends_.removeAt(r);
        listEdited_ = listEdited_ || !rows.isEmpty();
        fill();
    });
    // a friend added or removed from the client menu while this page is open: shown here, so OK does not undo it
    // (unless the list was edited here: then this page's list is the one kept)
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, [this] {
        if (!listEdited_) {
            friends_ = FriendNotifierModule::load().friends;
            fill();
        }
    });
    const auto check = [this](const char* name, const QString& text) {
        auto* c = new QCheckBox(text, this);
        c->setObjectName(QLatin1String(name));
        return c;
    };
    chatLine_ = check("chatLine", i18n("Write a line in the chat"));
    sound_ = check("sound", i18n("Play a sound"));
    tray_ = check("tray", i18n("Show a Windows notification"));
    notifyLeave_ = check("notifyLeave", i18n("Also when a friend leaves"));
    subscribeAll_ = check("subscribeAll", i18n("Subscribe to all channels when I connect"));
    subscribeAll_->setToolTip(i18n("Friends in channels you are not subscribed to are not visible, so DOA Plugin cannot see them come and go."));
    const auto wrapped = [this](const QString& text) {
        auto* label = new QLabel(text, this);
        label->setWordWrap(true);  // long texts must not widen the settings window
        return label;
    };

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    buttons->addStretch(1);
    auto* l = new QVBoxLayout(this);
    l->addWidget(wrapped(i18n("When a friend joins one of the servers you are connected to (or is there when you connect):")));
    l->addWidget(chatLine_);
    l->addWidget(sound_);
    l->addWidget(tray_);
    l->addWidget(notifyLeave_);
    l->addWidget(subscribeAll_);
    l->addWidget(wrapped(i18n("Friends (add them here by unique ID, or right-click a client > DOA Plugin > Add to / Remove from Friends):")));
    l->addWidget(tree_, 1);
    l->addLayout(buttons);
}

void FriendsPage::load()
{
    const FriendsConfig c = FriendNotifierModule::load();
    friends_ = c.friends;
    listEdited_ = false;
    chatLine_->setChecked(c.chatLine);
    sound_->setChecked(c.sound);
    tray_->setChecked(c.tray);
    notifyLeave_->setChecked(c.notifyLeave);
    subscribeAll_->setChecked(c.subscribeAll);
    fill();
}

void FriendsPage::apply()
{
    FriendsConfig c;
    c.friends = friends_;
    c.chatLine = chatLine_->isChecked();
    c.sound = sound_->isChecked();
    c.tray = tray_->isChecked();
    c.notifyLeave = notifyLeave_->isChecked();
    c.subscribeAll = subscribeAll_->isChecked();
    listEdited_ = false;  // saved: from now on the page follows the stored list again
    FriendNotifierModule::save(c);
}

void FriendsPage::editLabel()
{
    QTreeWidgetItem* item = tree_->currentItem();
    const int row = item ? tree_->indexOfTopLevelItem(item) : -1;
    if (row < 0 || row >= friends_.size())
        return;
    const std::optional<QString> label =
        askText(this, QStringLiteral("doa_friend_label"), i18n("Label of this friend (empty: their nickname):"), friends_.at(row).label);
    if (!label || label->trimmed() == friends_.at(row).label)
        return;
    friends_[row].label = label->trimmed();
    listEdited_ = true;
    fill();
    tree_->setCurrentItem(tree_->topLevelItem(row));
}

void FriendsPage::fill()
{
    tree_->clear();
    ClientDb* db = ClientDatabaseModule::db();
    ClientDatabaseModule::recordEveryoneHere();
    for (const Friend& f : std::as_const(friends_)) {
        auto* it = new QTreeWidgetItem(tree_);
        QString label = f.label, seen = i18nc("when a friend was last seen", "never");
        if (db)
            if (const auto last = db->lastSeen(f.uid)) {
                seen = QStringLiteral("%1 (%2, %3)").arg(last->last.toString(QStringLiteral("yyyy-MM-dd HH:mm")), last->nickname, last->serverName);
                if (label.isEmpty())
                    label = last->nickname;
            }
        it->setText(0, label.isEmpty() ? i18n("(no label)") : label);
        it->setText(1, f.uid);
        it->setText(2, seen);
    }
    for (int c = 0; c < tree_->columnCount(); ++c)
        tree_->resizeColumnToContents(c);
}

void FriendsPage::addFriend()
{
    ModalDialog modal(this);
    QDialog& d = modal.dialog();
    d.setObjectName(QStringLiteral("doa_friend_add"));
    d.setWindowTitle(i18n("Add Friend"));
    auto* uid = new QLineEdit(&d);
    uid->setObjectName(QStringLiteral("uid"));
    uid->setPlaceholderText(i18n("e.g. %1").arg(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLTE=")));
    auto* label = new QLineEdit(&d);
    label->setObjectName(QStringLiteral("label"));
    label->setPlaceholderText(i18n("optional"));
    auto* ok = new QPushButton(i18n("Add"), &d);
    ok->setObjectName(QStringLiteral("ok"));
    ok->setDefault(true);
    auto* cancel = new QPushButton(i18n("Cancel"), &d);
    cancel->setObjectName(QStringLiteral("cancel"));
    connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    connect(ok, &QPushButton::clicked, &d, [&d, uid, this] {
        if (!isValidUid(uid->text())) {
            warningBox(&d, i18n("That is not a unique ID (28 characters ending with \"=\")."));
            return;
        }
        if (std::any_of(friends_.cbegin(), friends_.cend(), [&](const Friend& f) { return f.uid == uid->text().trimmed(); })) {
            warningBox(&d, i18n("That client is already a friend."));
            return;
        }
        d.accept();
    });
    auto* form = new QFormLayout;
    form->addRow(i18n("Unique ID:"), uid);
    form->addRow(i18nc("name you give to a friend", "Label:"), label);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(&d);
    l->addLayout(form);
    l->addLayout(buttons);
    sizeToScreen(&d, 0.3, 0.12);
    if (!modal.run())
        return;
    friends_.append({uid->text().trimmed(), label->text().trimmed()});
    listEdited_ = true;
    fill();
}

}  // namespace doa
