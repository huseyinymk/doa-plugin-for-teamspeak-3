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

#include "logic/protection/configs.h"

#include <QHash>
#include <QList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLineEdit;
class QListWidget;
class QRadioButton;
class QSpinBox;

namespace doa {

// "Enabled on: All servers / Only selected servers" (connected servers + servers already in the list).
class ServerScopeWidget : public QWidget {
    Q_OBJECT
  public:
    explicit ServerScopeWidget(QWidget* parent = nullptr);
    void setScope(const ServerScope& s);
    ServerScope scope() const;

  private:
    QRadioButton* all_ = nullptr;
    QRadioButton* selected_ = nullptr;
    QListWidget* list_ = nullptr;
};

// [x] <title>   (Poke | Private message)   [text]
class NotifyActionWidget : public QWidget {
    Q_OBJECT
  public:
    NotifyActionWidget(const QString& title, const QString& placeholders, QWidget* parent = nullptr);
    void setAction(const NotifyAction& a);
    NotifyAction action() const;

  private:
    QCheckBox* enabled_ = nullptr;
    QComboBox* kind_ = nullptr;
    QLineEdit* text_ = nullptr;
    QString full_;  // the message a poke has no room for
};

// Channels of the current server with check boxes. A ticked channel that does not exist any more is listed by its id
// until it is unticked (a deleted channel may come back: Undo Delete All Channels).
class ChannelChecklist : public QWidget {
    Q_OBJECT
  public:
    explicit ChannelChecklist(QWidget* parent = nullptr);
    void load(uint64 sch, const QList<uint64>& checked);
    QList<uint64> checked() const;
    void channelsRecreated(const QHash<uint64, uint64>& oldToNew);  // the ticks follow

  private:
    QListWidget* list_ = nullptr;
    uint64 sch_ = 0;
};

// Editor for a GuardRule (Stay Away / Anti Channel Join).
class GuardRuleWidget : public QWidget {
    Q_OBJECT
  public:
    explicit GuardRuleWidget(bool allowMoveTo, QWidget* parent = nullptr);
    void setRule(uint64 sch, const GuardRule& r);
    GuardRule rule() const;  // `enabled` is not part of this widget (kept from setRule); the target only for Move to

  private:
    void updateEnabled();
    void showUnknownAction();
    bool allowMoveTo_ = true;
    GuardRule base_;
    QComboBox* action_ = nullptr;
    QComboBox* target_ = nullptr;
    QLineEdit* kickReason_ = nullptr;
    NotifyActionWidget* message_ = nullptr;
    QGroupBox* escalate_ = nullptr;
    QSpinBox* escalateCount_ = nullptr;
    QSpinBox* escalateMinutes_ = nullptr;
    QLineEdit* escalateReason_ = nullptr;
    QCheckBox* exemptTrusted_ = nullptr;
};

uint64 currentServerHandler();

// A tooltip that shows `text` as it is. Qt renders a tooltip with a tag in its first line as HTML; names and messages
// come from other people (their markup would be shown, and an image in it loaded from a local or network path).
QString plainToolTip(const QString& text);

}  // namespace doa
