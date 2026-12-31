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
#include "modules/tools/multi_move.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "modules/mass_actions/common.h"
#include "ui/settings_window.h"

#include <QMouseEvent>
#include <QTreeView>

namespace doa {

namespace {
constexpr int kRoleType = 256, kRoleId = 257, kRoleName = 258;
constexpr int kTypeClient = 2;
constexpr qint64 kRightClickValidMs = 60000;
ServerState& st() { return Plugin::instance().state(); }
}  // namespace

void MultiMoveModule::init()
{
    after(1500, [this] { attachTrees(); }, this);
}

void MultiMoveModule::shutdown() { detachTrees(); }

QList<MenuItemSpec> MultiMoveModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Move Selected Clients Here"), QString(), false, [this](uint64 sch, uint64 channel) {
                 if (disabled_) {
                     printToTab(sch, i18n("Multi-select move is turned off for this session (the server tree did not match TeamSpeak's client list)."));
                     return;
                 }
                 attachTrees();
                 QTreeView* tree = visibleTree();
                 QList<SelectedRow> rows;
                 if (tree && rightClickTree_ == tree && monoMs() - rightClickAt_ < kRightClickValidMs)
                     rows = rightClickRows_;
                 if (rows.isEmpty() && tree)
                     rows = selectedClientRows(tree, sch);
                 rightClickRows_.clear();
                 if (rows.isEmpty()) {
                     printToTab(sch, i18n("Select clients in the server tree first (Ctrl+click)."));
                     return;
                 }
                 moveSelected(sch, channel, withCurrentNames(rows, clientNames(tree)));  // someone may have renamed since
             },
             I18N_NOOP("Move All Clients from Server Here…")}};  // with the other moves, not at the bottom
}

void MultiMoveModule::onConnectStatusChange(uint64, int, unsigned)
{
    after(1000, [this] { attachTrees(); }, this);  // a new tab has its own tree
}

void MultiMoveModule::attachTrees()
{
    if (disabled_)
        return;
    QWidget* mw = mainWindowWidget();
    if (!mw)
        return;
    attached_.erase(std::remove_if(attached_.begin(), attached_.end(), [](const Attached& a) { return a.tree.isNull(); }), attached_.end());
    for (QTreeView* tree : mw->findChildren<QTreeView*>(QStringLiteral("ServerTreeView"))) {
        if (std::any_of(attached_.cbegin(), attached_.cend(), [tree](const Attached& a) { return a.tree == tree; }))
            continue;
        Attached a{tree, tree->selectionMode()};
        if (a.original != QAbstractItemView::ExtendedSelection)
            tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
        tree->viewport()->installEventFilter(this);
        attached_.append(a);
    }
}

void MultiMoveModule::detachTrees()
{
    for (const Attached& a : std::as_const(attached_))
        if (a.tree) {
            a.tree->viewport()->removeEventFilter(this);
            a.tree->setSelectionMode(a.original);
        }
    attached_.clear();
    rightClickRows_.clear();
}

bool MultiMoveModule::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button() == Qt::RightButton) {
        if (auto* tree = qobject_cast<QTreeView*>(watched->parent())) {
            rightClickRows_ = selectedClientRows(tree, mass::currentSch());  // the tree in view is the current tab's
            rightClickTree_ = tree;
            rightClickAt_ = monoMs();
        }
    }
    return false;
}

QList<SelectedRow> MultiMoveModule::selectedClientRows(const QTreeView* tree, uint64 sch)
{
    QList<SelectedRow> rows;
    if (!tree || !tree->selectionModel())
        return rows;
    for (const QModelIndex& i : tree->selectionModel()->selectedIndexes()) {
        if (i.column() != 0)
            continue;
        SelectedRow r{i.data(kRoleType).toInt(), i.data(kRoleId).toULongLong(), i.data(kRoleName).toString(), QString()};
        if (r.type != kTypeClient)
            continue;
        if (sch && r.id <= 0xFFFF)
            r.uid = st().uid(sch, static_cast<anyID>(r.id));
        rows.append(r);
    }
    return rows;
}

QHash<uint64, QString> MultiMoveModule::clientNames(const QTreeView* tree)
{
    QHash<uint64, QString> out;
    const QAbstractItemModel* model = tree ? tree->model() : nullptr;
    if (!model)
        return out;
    QList<QModelIndex> todo{QModelIndex()};  // every row of the tree, without recursion
    while (!todo.isEmpty()) {
        const QModelIndex parent = todo.takeLast();
        for (int r = 0; r < model->rowCount(parent); ++r) {
            const QModelIndex i = model->index(r, 0, parent);
            if (i.data(kRoleType).toInt() == kTypeClient)
                out.insert(i.data(kRoleId).toULongLong(), i.data(kRoleName).toString());
            else if (model->hasChildren(i))
                todo.append(i);
        }
    }
    return out;
}

QTreeView* MultiMoveModule::visibleTree() const
{
    for (const Attached& a : attached_)
        if (a.tree && a.tree->isVisible())
            return a.tree;
    return nullptr;
}

void MultiMoveModule::moveSelected(uint64 sch, uint64 channel, const QList<SelectedRow>& rows)
{
    if (!st().connected(sch))
        return;
    QHash<anyID, KnownClient> known;  // the selected ones, as they are now
    for (const SelectedRow& r : rows) {
        const anyID id = r.id <= 0xFFFF ? static_cast<anyID>(r.id) : anyID(0);
        const QString uid = id ? st().uid(sch, id) : QString();
        if (!uid.isEmpty() && !st().isQuery(sch, id))
            known.insert(id, {st().nickname(sch, id), uid});
    }
    const SelectionMap sel = mapSelection(rows, known, st().me(sch));
    if (selectionUntrusted(sel)) {
        disable(sch, QStringLiteral("none of %1 selected rows matched TeamSpeak's client list").arg(sel.mismatched.size()));
        return;
    }
    if (!sel.mismatched.isEmpty())  // renamed between the selection and the click: never move someone else
        printToTab(sch, i18n("Not moved (the server tree showed another nickname for that client id): %1.").arg(sel.mismatched.join(QStringLiteral(", "))));
    const QString channelName = st().channel(sch, channel).name;
    const QString title = i18n("Move Selected Clients to %1").arg(channelName);
    QList<ActionStep> steps;
    int already = 0;
    std::optional<QString> password;
    for (anyID id : sel.ids) {
        if (st().channelOf(sch, id) == channel) {
            ++already;
            continue;
        }
        if (!password && !(password = mass::passwordForMove(sch, channel, title)))
            return;
        const QString uid = known.value(id).uid;
        steps.append({known.value(id).nickname, [sch, id, channel, uid, password = *password](const QByteArray& rc) {
                          if (!mass::stillSameClient(sch, id, uid))
                              return kStepSkipped;
                          return Plugin::instance().api().move(sch, id, channel, password, rc);
                      }});
    }
    if (steps.isEmpty()) {
        if (sel.ids.isEmpty() && sel.mismatched.isEmpty())
            printToTab(sch, i18n("None of the selected clients can be moved (only other clients are moved)."));
        else if (!sel.ids.isEmpty())
            printToTab(sch, i18n("The selected clients are already in %1.").arg(channelName));
        return;
    }
    mass::runSteps(sch, title, steps, already);
}

void MultiMoveModule::disable(uint64 sch, const QString& why)
{
    disabled_ = true;
    detachTrees();
    logWarning(id(), QStringLiteral("Multi-select move turned off: %1").arg(why));
    printToTab(sch, i18n("Multi-select move was turned off for this session: the server tree did not match TeamSpeak's client list. Nothing was moved."));
}

}  // namespace doa
