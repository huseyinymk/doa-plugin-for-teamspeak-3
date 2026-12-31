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
#pragma once

#include "logic/friends/friend_list.h"
#include "ui/settings_window.h"

class QCheckBox;
class QTreeWidget;

namespace doa {

// Settings page "Friend Notifier" (page_friends): tree "friends" (Label, Unique ID, Last seen), buttons "add"
// (dialog doa_friend_add: "uid", "label", "ok"/"cancel"), "editLabel" (or double-click a row; dialog
// doa_friend_label), "remove"; check boxes "chatLine", "sound", "tray", "notifyLeave", "subscribeAll". While the list
// itself is not edited here, it follows changes made elsewhere (client menu "Add to / Remove from Friends").
class FriendsPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit FriendsPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;

  private:
    void fill();
    void addFriend();
    void editLabel();

    QList<Friend> friends_;
    bool listEdited_ = false;  // the list on this page differs from the saved one
    QTreeWidget* tree_ = nullptr;
    QCheckBox* chatLine_ = nullptr;
    QCheckBox* sound_ = nullptr;
    QCheckBox* tray_ = nullptr;
    QCheckBox* notifyLeave_ = nullptr;
    QCheckBox* subscribeAll_ = nullptr;
};

}  // namespace doa
