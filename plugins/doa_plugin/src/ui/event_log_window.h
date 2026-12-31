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

#include "logic/info/event_ring.h"
#include "teamspeak/public_definitions.h"

#include <QHash>
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QSpinBox;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace doa {

// Tools > Event Log… (objectName doa_event_log): live list of TeamSpeak events. Records only while open.
// Children: tree "events", text filter "filter", "pause", "clear", "limit", type boxes "type_<Type>".
class EventLogWindow : public QWidget {
    Q_OBJECT
  public:
    static void open();
    ~EventLogWindow() override;

  private:
    explicit EventLogWindow(QWidget* parent);
    void onEvent(uint64 sch, const QString& type, const QString& text);
    bool passes(const EventRow& row) const;
    QTreeWidgetItem* makeItem(const EventRow& row);  // not in the tree yet
    void rebuild();
    void updatePauseText();

    EventRing ring_;
    QList<EventRow> held_;  // arrived while paused
    QHash<QString, QCheckBox*> types_;
    QHash<quint64, QTreeWidgetItem*> items_;  // row serial -> shown item
    QLineEdit* filter_ = nullptr;
    QCheckBox* pause_ = nullptr;
    QSpinBox* limit_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QTimer* filterDelay_ = nullptr;
    QString filterFold_;  // the filter the list shows now, folded
};

}  // namespace doa
