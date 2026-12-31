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

#include "core/module.h"
#include "logic/tools/multi_select.h"

#include <QAbstractItemView>
#include <QList>
#include <QPointer>

class QTreeView;

namespace doa {

// Multi-select move. TeamSpeak's server trees ("ServerTreeView") get ExtendedSelection (Ctrl/Shift+click);
// channel menu "Move Selected Clients Here" moves the selected clients. The selection is read through the tree's model
// roles (256 type, 257 id, 258 name) and checked against TeamSpeak's client list (names read again at the click): a row
// that disagrees (renamed at the wrong moment) is left out with a note; when several rows and none agree, the tree
// cannot be trusted and the feature turns itself off for the session.
class MultiMoveModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("multi_move"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    void attachTrees();
    void detachTrees();
    static QList<SelectedRow> selectedClientRows(const QTreeView* tree, uint64 sch);
    static QHash<uint64, QString> clientNames(const QTreeView* tree);  // client id -> name of every client row now
    QTreeView* visibleTree() const;
    void moveSelected(uint64 sch, uint64 channel, const QList<SelectedRow>& rows);
    void disable(uint64 sch, const QString& why);

    struct Attached {
        QPointer<QTreeView> tree;
        QAbstractItemView::SelectionMode original = QAbstractItemView::SingleSelection;
    };
    QList<Attached> attached_;
    bool disabled_ = false;
    // A right click selects the clicked channel (Qt clears the client selection): what was selected just before, with
    // the UIDs of that moment (a client id may belong to someone else by the time the menu item is clicked).
    QList<SelectedRow> rightClickRows_;
    QPointer<QTreeView> rightClickTree_;
    qint64 rightClickAt_ = 0;
};

}  // namespace doa
