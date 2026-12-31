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
#include "ui/ban_manager_window.h"

#include "core/action_queue.h"
#include "core/hub.h"
#include "core/plugin.h"
#include "core/recent_clients.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/bans/ban_logic.h"
#include "logic/i18n.h"
#include "logic/info/info_format.h"
#include "logic/text_cut.h"
#include "logic/text_fold.h"
#include "modules/mass_actions/common.h"
#include "ui/dialogs.h"
#include "ui/protection_widgets.h"
#include "ui/settings_window.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollBar>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <limits>
#include <optional>

namespace doa {

namespace {
QPointer<BanManagerWindow> g_window;
enum Col { ColId, ColIp, ColName, ColUid, ColMytsid, ColReason, ColBy, ColCreated, ColExpires, ColLeft, ColEnforced };
constexpr int kRoleIndex = Qt::UserRole;  // row -> index into bans_ (no search per row)
constexpr int kRoleSort = Qt::UserRole + 1;  // ColLeft: when the ban ends
constexpr int kAnswerTimeoutMs = 15000;
constexpr int kFilterDelayMs = 150;  // the list is filtered when typing pauses, not at every key

// "Left" reads "10d 0h 0m", "1h 5m", "permanent": sorted by time, not as text.
class BanItem : public QTreeWidgetItem {
  public:
    bool operator<(const QTreeWidgetItem& other) const override
    {
        if (treeWidget() && treeWidget()->sortColumn() == ColLeft)
            return data(ColLeft, kRoleSort).toLongLong() < other.data(ColLeft, kRoleSort).toLongLong();
        return QTreeWidgetItem::operator<(other);
    }
};

qint64 nowSecs() { return QDateTime::currentSecsSinceEpoch(); }
QString date(qint64 secs) { return QDateTime::fromSecsSinceEpoch(secs).toString(QStringLiteral("yyyy-MM-dd HH:mm")); }

QPushButton* button(QWidget* parent, const char* name, const QString& text)
{
    auto* b = new QPushButton(text, parent);
    b->setObjectName(QLatin1String(name));
    return b;
}

QString banLabel(const BanEntry& b)
{
    for (const QString* s : {&b.uid, &b.name, &b.ip, &b.mytsid})
        if (!s->isEmpty())
            return *s;
    return QStringLiteral("#%1").arg(b.id);
}

// Add / edit dialog. At least one of IP, name, UID, myTeamSpeak ID is required.
std::optional<BanEntry> editBan(QWidget* parent, const BanEntry& initial, const QString& title)
{
    ModalDialog modal(parent);
    QDialog& d = modal.dialog();
    d.setObjectName(QStringLiteral("doa_ban_add"));
    d.setWindowTitle(title);
    auto* ip = new QLineEdit(initial.ip, &d);
    ip->setObjectName(QStringLiteral("ip"));
    ip->setPlaceholderText(i18n("regular expression, e.g. %1").arg(QStringLiteral("203\\.0\\.113\\..*")));
    auto* name = new QLineEdit(initial.name, &d);
    name->setObjectName(QStringLiteral("name"));
    name->setPlaceholderText(i18n("regular expression, e.g. %1").arg(QStringLiteral("Spammer.*")));
    auto* uid = new QLineEdit(initial.uid, &d);
    uid->setObjectName(QStringLiteral("uid"));
    auto* mytsid = new QLineEdit(initial.mytsid, &d);
    mytsid->setObjectName(QStringLiteral("mytsid"));
    mytsid->setPlaceholderText(i18n("44 characters, ending in ="));
    auto* reason = new QLineEdit(initial.reason, &d);
    reason->setObjectName(QStringLiteral("reason"));
    auto* preset = new QComboBox(&d);
    preset->setObjectName(QStringLiteral("duration"));
    const QList<QPair<QString, int>> presets{{i18n("10 minutes"), 600},    {i18n("1 hour"), 3600},
                                             {i18n("1 day"), 86400},       {i18n("7 days"), 604800},
                                             {i18n("30 days"), 2592000},   {i18nc("a ban that never ends", "Permanent"), 0},
                                             {i18n("Custom (minutes)"), -1}};
    for (const auto& [label, secs] : presets)
        preset->addItem(label, static_cast<qlonglong>(secs));
    // an existing timed ban keeps what is left of it unless another duration is picked: editing the reason must
    // neither extend nor shorten it
    const bool isNew = initial.id == 0;
    const qint64 remaining = isNew ? 0 : static_cast<qint64>(remainingDuration(initial, nowSecs()));
    if (remaining > 0)
        preset->insertItem(0, i18n("Keep the remaining time (%1)").arg(formatDuration(remaining)), static_cast<qlonglong>(remaining));
    auto* minutes = new QSpinBox(&d);
    minutes->setObjectName(QStringLiteral("customMinutes"));
    minutes->setRange(1, 5256000);
    minutes->setSuffix(i18n(" min"));
    // a new ban: 1 hour; an edited one: the time left, or permanent as it was
    preset->setCurrentIndex(remaining > 0 ? 0 : preset->findData(static_cast<qlonglong>(isNew ? 3600 : 0)));
    const auto sync = [preset, minutes] { minutes->setEnabled(preset->currentData().toLongLong() < 0); };
    QObject::connect(preset, QOverload<int>::of(&QComboBox::currentIndexChanged), &d, sync);
    sync();
    auto* ok = button(&d, "ok", isNew ? i18nc("button: ban this client", "Ban") : i18n("Save"));
    ok->setDefault(true);
    auto* cancel = button(&d, "cancel", i18n("Cancel"));
    QObject::connect(ok, &QPushButton::clicked, &d, [&d, ip, name, uid, mytsid] {
        if (ip->text().trimmed().isEmpty() && name->text().trimmed().isEmpty() && uid->text().trimmed().isEmpty() && mytsid->text().trimmed().isEmpty()) {
            warningBox(&d, i18n("Enter an IP, a name, a unique ID or a myTeamSpeak ID."));
            return;
        }
        if (!mytsid->text().trimmed().isEmpty() && !isValidMytsid(mytsid->text())) {
            warningBox(&d, i18n("This is not a myTeamSpeak ID: it is a 44-character code ending in \"=\"."));
            return;
        }
        d.accept();
    });
    QObject::connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("IP:"), ip);
    form->addRow(i18n("Name:"), name);
    form->addRow(i18n("Unique ID:"), uid);
    form->addRow(i18n("myTeamSpeak ID:"), mytsid);
    form->addRow(i18n("Reason:"), reason);
    auto* dur = new QHBoxLayout;
    dur->addWidget(preset, 1);
    dur->addWidget(minutes);
    form->addRow(i18n("Duration:"), dur);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(&d);
    l->addLayout(form);
    if (!isNew)
        l->addWidget(new QLabel(i18n("TeamSpeak cannot change a ban: it is removed and added again (new ID)."), &d));
    l->addLayout(buttons);
    sizeToScreen(&d, 0.3, 0.25);
    if (!modal.run())
        return std::nullopt;
    BanEntry b;
    b.ip = ip->text().trimmed();
    b.name = name->text().trimmed();
    b.uid = uid->text().trimmed();
    b.mytsid = mytsid->text().trimmed();
    b.reason = reason->text().trimmed();
    const qint64 secs = preset->currentData().toLongLong();
    if (remaining > 0 && preset->currentIndex() == 0)
        b.duration = remainingDuration(initial, nowSecs());  // "Keep": what is left now, not when the dialog was opened
    else
        b.duration = static_cast<uint64>(secs < 0 ? static_cast<qint64>(minutes->value()) * 60 : secs);
    return b;
}

std::optional<RecentClient> pickRecent(QWidget* parent, const QList<RecentClient>& recent)
{
    ModalDialog modal(parent);
    QDialog& d = modal.dialog();
    d.setObjectName(QStringLiteral("doa_ban_history"));
    d.setWindowTitle(i18n("Ban from History"));
    auto* tree = new QTreeWidget(&d);
    tree->setObjectName(QStringLiteral("recent"));
    tree->setHeaderLabels({i18nc("when the client left the server", "Left at"), i18n("Nickname"), i18n("Unique ID"), QStringLiteral("IP")});
    tree->setRootIsDecorated(false);
    for (int i = 0; i < recent.size(); ++i) {
        const RecentClient& c = recent.at(i);
        auto* it = new QTreeWidgetItem(tree, {c.leftAt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")), c.nickname, c.uid, c.ip});
        it->setData(0, Qt::UserRole, i);
    }
    for (int c = 0; c < 4; ++c)
        tree->resizeColumnToContents(c);
    auto* ban = button(&d, "ban", i18nc("button: ban this client", "Ban…"));
    auto* cancel = button(&d, "cancel", i18n("Cancel"));
    ban->setEnabled(false);
    QObject::connect(tree, &QTreeWidget::currentItemChanged, &d, [ban](QTreeWidgetItem* it) { ban->setEnabled(it); });
    QObject::connect(tree, &QTreeWidget::itemDoubleClicked, &d, &QDialog::accept);
    QObject::connect(ban, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ban);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(&d);
    l->addWidget(new QLabel(recent.isEmpty() ? i18n("Nobody has left this server since DOA Plugin was loaded.")
                                             : i18n("Clients who left this server since DOA Plugin was loaded:"),
                            &d));
    l->addWidget(tree, 1);
    l->addLayout(buttons);
    sizeToScreen(&d, 0.4, 0.4);
    if (!modal.run() || !tree->currentItem())
        return std::nullopt;
    return recent.value(tree->currentItem()->data(0, Qt::UserRole).toInt());
}
}  // namespace

void BanManagerWindow::open(uint64 sch)
{
    if (!Plugin::instance().state().connected(sch)) {
        printToTab(i18n("Connect to a server first."));
        return;
    }
    if (g_window && g_window->sch_ != sch) {
        closeWhenNoDialog(g_window);
        g_window.clear();  // close() only schedules the delete: never show that window again
    }
    if (g_window)
        g_window->closing_ = false;  // wanted again while its last change is still on its way
    if (!g_window)
        g_window = new BanManagerWindow(sch, mainWindowWidget());
    else if (g_window->changes_.isEmpty() && !g_window->batch_)
        g_window->refresh();  // opened again: the list as it is now (a running change reloads it when it is done)
    showInFront(g_window);
}

BanManagerWindow::BanManagerWindow(uint64 sch, QWidget* parent) : QWidget(parent, Qt::Window), sch_(sch)
{
    setObjectName(QStringLiteral("doa_ban_manager"));
    serverUid_ = Plugin::instance().state().serverUid(sch);
    serverName_ = Plugin::instance().state().serverName(sch);
    setWindowTitle(i18n("DOA Plugin: Ban List Manager - %1").arg(serverName_));
    setAttribute(Qt::WA_DeleteOnClose);

    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("search"));
    search_->setPlaceholderText(i18n("Search IP, name, unique ID, myTeamSpeak ID, reason, banned by"));
    search_->setClearButtonEnabled(true);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("bans"));
    tree_->setHeaderLabels({QStringLiteral("ID"), QStringLiteral("IP"), i18n("Name"), i18n("Unique ID"), i18n("myTeamSpeak ID"),
                            i18n("Reason"), i18n("Banned by"), i18n("Created"), i18n("Expires"), i18nc("time left on a ban", "Left"),
                            i18n("Enforcements")});
    tree_->setRootIsDecorated(false);
    tree_->setUniformRowHeights(true);
    tree_->setSortingEnabled(true);
    tree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("status"));
    status_->setTextFormat(Qt::PlainText);  // it names people and their bans
    status_->setWordWrap(true);

    auto* refreshBtn = button(this, "refresh", i18n("Refresh"));
    auto* add = button(this, "add", i18n("Add Ban…"));
    auto* edit = button(this, "edit", i18n("Edit…"));
    auto* remove = button(this, "remove", i18n("Delete Selected"));
    auto* removeAll = button(this, "removeAll", i18n("Delete All…"));
    auto* copy = button(this, "copy", i18n("Copy"));
    auto* exp = button(this, "exportBans", i18n("Export…"));
    auto* imp = button(this, "importBans", i18n("Import…"));
    auto* history = button(this, "history", i18n("Ban from History…"));

    auto* buttons = new QHBoxLayout;
    for (QPushButton* b : {refreshBtn, add, edit, remove, removeAll, copy, exp, imp, history})
        buttons->addWidget(b);
    buttons->addStretch(1);
    auto* l = new QVBoxLayout(this);
    l->addWidget(search_);
    l->addWidget(tree_, 1);
    l->addLayout(buttons);
    l->addWidget(status_);

    filterDelay_ = new QTimer(this);
    filterDelay_->setSingleShot(true);
    filterDelay_->setInterval(kFilterDelayMs);
    connect(search_, &QLineEdit::textChanged, filterDelay_, qOverload<>(&QTimer::start));
    connect(filterDelay_, &QTimer::timeout, this, &BanManagerWindow::applyFilter);
    connect(refreshBtn, &QPushButton::clicked, this, [this] { refresh(); });
    connect(add, &QPushButton::clicked, this, &BanManagerWindow::addNew);
    connect(edit, &QPushButton::clicked, this, &BanManagerWindow::editSelected);
    connect(tree_, &QTreeWidget::itemActivated, this, &BanManagerWindow::editSelected);
    connect(remove, &QPushButton::clicked, this, &BanManagerWindow::removeSelected);
    connect(removeAll, &QPushButton::clicked, this, &BanManagerWindow::removeAll);
    connect(copy, &QPushButton::clicked, this, &BanManagerWindow::copySelected);
    connect(exp, &QPushButton::clicked, this, &BanManagerWindow::exportBans);
    connect(imp, &QPushButton::clicked, this, &BanManagerWindow::importBans);
    connect(history, &QPushButton::clicked, this, &BanManagerWindow::banFromHistory);
    connect(&Hub::instance(), &Hub::serverError, this, &BanManagerWindow::onServerError);
    connect(&Hub::instance(), &Hub::connectStatusChanged, this, [this](uint64 sch, int status) {
        if (sch == sch_ && status == STATUS_DISCONNECTED)
            closeWhenNoDialog(this);  // never while one of its dialogs is open
    });
    sizeToScreen(this, 0.7, 0.55);
    refresh();
}

void BanManagerWindow::closeEvent(QCloseEvent* ev)
{
    // Editing a ban takes two steps (add the changed one, remove the old one): closing the window must not drop the
    // second. It only hides then, and closes when the change is finished (or the connection is lost).
    if (!changes_.isEmpty() && sameServer()) {
        closing_ = true;
        hide();
        ev->ignore();
        return;
    }
    QWidget::closeEvent(ev);
}

void BanManagerWindow::refresh(const QString& doneText)
{
    status_->setText(i18n("Loading the ban list…"));
    const QPointer<BanManagerWindow> self(this);
    Plugin::instance().state().requestBanList(sch_, [self, doneText](const QList<BanEntry>& bans, const QString& error) {
        if (!self)
            return;
        self->bans_ = bans;
        self->listError_ = error;
        self->fill(doneText);
    });
}

void BanManagerWindow::fill(const QString& doneText)
{
    // the user's sort column stays; the first time: newest first
    const int sortColumn = filled_ ? tree_->header()->sortIndicatorSection() : ColCreated;
    const Qt::SortOrder sortOrder = filled_ ? tree_->header()->sortIndicatorOrder() : Qt::DescendingOrder;
    // the rows are made again: the selection and the place in a long list stay
    QSet<qulonglong> chosen;
    for (const QTreeWidgetItem* it : tree_->selectedItems())
        chosen.insert(it->data(ColId, Qt::DisplayRole).toULongLong());
    const int place = tree_->verticalScrollBar()->value();
    tree_->setSortingEnabled(false);
    tree_->clear();
    const qint64 now = nowSecs();
    bool anyMytsid = false;
    QList<QTreeWidgetItem*> items;
    items.reserve(static_cast<int>(bans_.size()));
    searchTexts_.clear();
    searchTexts_.reserve(static_cast<int>(bans_.size()));
    for (int i = 0; i < bans_.size(); ++i) {
        const BanEntry& b = bans_.at(i);
        searchTexts_ << banSearchText(b);
        auto* it = new BanItem;
        it->setData(ColId, Qt::DisplayRole, static_cast<qulonglong>(b.id));
        it->setData(ColId, kRoleIndex, i);
        it->setText(ColIp, b.ip);
        it->setText(ColName, b.name);
        it->setText(ColUid, b.uid);
        it->setText(ColMytsid, b.mytsid);
        it->setText(ColReason, oneLine(b.reason));  // all rows are as high as the first one
        it->setText(ColBy, b.invokerName);
        it->setText(ColCreated, date(static_cast<qint64>(b.created)));
        it->setText(ColExpires, b.duration ? date(static_cast<qint64>(b.created + b.duration)) : i18nc("expiry date of a ban that never ends", "never"));
        it->setText(ColLeft, banRemaining(b, now));
        it->setData(ColLeft, kRoleSort, b.duration ? static_cast<qlonglong>(b.created + b.duration) : std::numeric_limits<qlonglong>::max());
        it->setData(ColEnforced, Qt::DisplayRole, b.enforcements);
        if (!b.lastNickname.isEmpty())
            it->setToolTip(ColName, plainToolTip(i18n("Last nickname: %1").arg(b.lastNickname)));
        anyMytsid = anyMytsid || !b.mytsid.isEmpty();
        items << it;
    }
    tree_->addTopLevelItems(items);
    tree_->setColumnHidden(ColMytsid, !anyMytsid);  // most servers have no such bans
    tree_->header()->setSortIndicator(sortColumn, sortOrder);
    tree_->setSortingEnabled(true);  // sorts by it
    if (!chosen.isEmpty())
        for (QTreeWidgetItem* it : std::as_const(items))
            if (chosen.contains(it->data(ColId, Qt::DisplayRole).toULongLong()))
                it->setSelected(true);
    if (!filled_)
        for (int c = 0; c < tree_->columnCount(); ++c)
            tree_->resizeColumnToContents(c);
    filled_ = true;
    applyFilter();
    tree_->doItemsLayout();  // (the scroll bar knows the new rows only then)
    tree_->verticalScrollBar()->setValue(place);
    const QString list = listError_.isEmpty() ? i18n("Bans: %1.").arg(bans_.size())
                                              : i18n("The ban list did not load completely (%1): %2 bans shown.").arg(listError_, QString::number(bans_.size()));
    status_->setText(doneText.isEmpty() ? list : doneText + QLatin1Char(' ') + list);  // the result of a change is never lost
}

void BanManagerWindow::applyFilter()
{
    filterDelay_->stop();
    const QString f = searchFold(search_->text().trimmed());  // Turkish İ/ı like every other search
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* it = tree_->topLevelItem(i);
        const bool hide = !f.isEmpty() && !searchTexts_.value(it->data(ColId, kRoleIndex).toInt()).contains(f);
        if (it->isHidden() != hide)
            it->setHidden(hide);
    }
}

void BanManagerWindow::applyTypedFilter()
{
    if (filterDelay_->isActive())
        applyFilter();
}

QList<BanEntry> BanManagerWindow::shown()
{
    applyTypedFilter();
    QList<BanEntry> out;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* it = tree_->topLevelItem(i);
        const int index = it->data(ColId, kRoleIndex).toInt();
        if (!it->isHidden() && index >= 0 && index < bans_.size())
            out << bans_.at(index);
    }
    return out;
}

QList<BanEntry> BanManagerWindow::selected()
{
    applyTypedFilter();
    QList<BanEntry> out;
    for (QTreeWidgetItem* it : tree_->selectedItems()) {
        if (it->isHidden())
            continue;  // selected, then filtered out by the search: not part of what the user sees
        const int index = it->data(ColId, kRoleIndex).toInt();
        if (index >= 0 && index < bans_.size())
            out << bans_.at(index);
    }
    return out;
}

// ---- single changes: their own bookkeeping

int BanManagerWindow::beginChange(const QString& doneText)
{
    const int id = ++nextChange_;
    changes_[id].doneText = doneText;
    return id;
}

bool BanManagerWindow::sameServer() const { return mass::onServer(sch_, serverUid_); }

bool BanManagerWindow::send(int change, const What& what, const std::function<unsigned(const QByteArray& rc)>& fn, std::function<void()> afterOk)
{
    Change& c = changes_[change];
    if (!sameServer()) {  // the tab reconnected elsewhere while a dialog was open
        c.errors << i18n("%1: not connected to %2 any more.").arg(what.failed, serverName_);
        return false;
    }
    const QByteArray rc = Plugin::instance().api().createReturnCode();
    if (const unsigned e = fn(rc); e != ERROR_ok) {
        c.errors << QStringLiteral("%1: %2.").arg(what.failed, errorText(e));
        return false;
    }
    ++c.open;
    requests_.insert(QString::fromUtf8(rc), {change, what, std::move(afterOk)});
    return true;
}

void BanManagerWindow::sent(int change)
{
    Change& c = changes_[change];
    if (c.open == 0) {
        finishChange(change);  // nothing went out: say why now
        return;
    }
    status_->setText(i18n("Working…"));
    // an answer that never comes must not leave the change open for ever
    c.timeout = after(kAnswerTimeoutMs, [this, change] {
        if (!changes_.contains(change))
            return;
        for (auto it = requests_.begin(); it != requests_.end();) {
            if (it->change != change) {
                ++it;
                continue;
            }
            changes_[change].errors << i18n("No answer to \"%1\".").arg(it->what.name);
            it = requests_.erase(it);
        }
        changes_[change].open = 0;
        finishChange(change);
    }, this);
}

void BanManagerWindow::finishChange(int change)
{
    const Change c = changes_.take(change);
    if (c.timeout) {
        c.timeout->stop();
        c.timeout->deleteLater();
    }
    if (closing_) {
        if (!c.errors.isEmpty())  // nobody sees the status line any more
            printToTab(sch_, i18n("Ban List Manager: %1").arg(c.errors.join(QLatin1Char(' '))));
        if (changes_.isEmpty())
            close();
        return;
    }
    refresh(c.errors.isEmpty() ? c.doneText : c.errors.join(QLatin1Char(' ')));  // every answer is in: the list as it is now
}

void BanManagerWindow::onServerError(const ServerErrorEvent& ev)
{
    const auto it = requests_.find(ev.returnCode);
    if (it == requests_.end())
        return;
    const Request req = it.value();
    requests_.erase(it);
    if (!changes_.contains(req.change))
        return;
    if (ev.error != ERROR_ok)
        changes_[req.change].errors << QStringLiteral("%1: %2.").arg(req.what.failed, ev.message);
    else if (req.afterOk)
        req.afterOk();  // e.g. remove the old ban now that its changed copy exists (one more open request)
    if (--changes_[req.change].open <= 0)
        finishChange(req.change);
}

// ---- many changes: the mass-action queue (Flood Protection, flood retries)

void BanManagerWindow::runBatch(const QString& title, const QList<BanEntry>& bans, bool remove, const QString& doneText)
{
    if (!sameServer()) {  // the tab reconnected elsewhere while a dialog was open
        status_->setText(i18n("Not connected to %1 any more: nothing was changed.").arg(serverName_));
        return;
    }
    const uint64 sch = sch_;
    QList<ActionStep> steps;
    for (const BanEntry& b : bans)
        steps.append({remove ? QStringLiteral("#%1").arg(b.id) : banLabel(b), [sch, b, remove](const QByteArray& rc) {
                          IServerApi& api = Plugin::instance().api();
                          if (remove)
                              return api.banDelete(sch, b.id, rc);
                          BanEntry ban = b;
                          ban.duration = remainingDuration(b, nowSecs());  // a long import is sent bit by bit: what is left now
                          return api.banAdd(sch, ban, rc);
                      }});
    const QPointer<BanManagerWindow> self(this);
    const bool started = mass::runSteps(sch, title, steps, 0, [self, doneText](const ActionSummary& s) {
        if (!self)
            return;
        self->batch_ = false;
        const bool partly = s.failed || s.cancelled;
        QString text = partly ? i18n("%1 of %2 done").arg(s.ok).arg(s.ok + s.failed + s.cancelled) : doneText;
        for (auto it = s.failuresByError.cbegin(); it != s.failuresByError.cend(); ++it)
            text += QStringLiteral("; %1: %2").arg(it.key(), QString::number(it.value().size()));
        if (s.cancelled)
            text += i18n("; %1 cancelled").arg(s.cancelled);
        self->refresh(partly ? text + QLatin1Char('.') : text);
    });
    batch_ = started;
    status_->setText(started ? i18n("Working… (%1 requests; Mass Actions > Cancel Running Action stops it)").arg(steps.size())
                             : i18n("Another action is still running: nothing was changed. Try again once it has finished."));
}

// ---- actions

void BanManagerWindow::addNew()
{
    const auto b = editBan(this, BanEntry{}, i18n("Add Ban"));
    if (!b)
        return;  // cancelled: nothing was sent, the status line stays
    const int change = beginChange(i18n("Ban added."));
    send(change, {i18nc("name of a request to the server", "ban %1").arg(banLabel(*b)), i18n("Could not ban %1").arg(banLabel(*b))}, [this, ban = *b](const QByteArray& rc) { return Plugin::instance().api().banAdd(sch_, ban, rc); });
    sent(change);
}

void BanManagerWindow::editSelected()
{
    const QList<BanEntry> sel = selected();
    if (sel.size() != 1) {
        status_->setText(i18n("Select one ban to edit."));
        return;
    }
    const BanEntry current = sel.first();
    const auto changed = editBan(this, current, i18n("Edit Ban #%1").arg(current.id));
    if (!changed)
        return;
    // The changed ban is added first; the old one is removed only when the server accepted it (a refused change
    // must not leave the person unbanned).
    const uint64 oldId = current.id;
    const int change = beginChange(i18n("Ban changed."));
    send(change, {i18nc("name of a request to the server", "add the changed ban"), i18n("Could not add the changed ban")}, [this, ban = *changed](const QByteArray& rc) { return Plugin::instance().api().banAdd(sch_, ban, rc); },
         [this, change, oldId] {
             send(change,
                  {i18nc("name of a request to the server", "remove the old ban #%1").arg(oldId), i18n("Could not remove the old ban #%1").arg(oldId)},
                  [this, oldId](const QByteArray& rc) { return Plugin::instance().api().banDelete(sch_, oldId, rc); });
         });
    sent(change);
}

void BanManagerWindow::removeSelected()
{
    const QList<BanEntry> sel = selected();
    if (sel.isEmpty() || !askYesNo(this, i18n("Delete %1 selected ban(s)?").arg(sel.size())))
        return;
    if (sel.size() > 1) {
        runBatch(i18n("Delete Bans"), sel, true, i18n("Deleted %1.").arg(sel.size()));
        return;
    }
    const uint64 id = sel.first().id;
    const int change = beginChange(i18n("Deleted 1."));
    send(change, {i18nc("name of a request to the server", "remove ban #%1").arg(id), i18n("Could not remove ban #%1").arg(id)}, [this, id](const QByteArray& rc) { return Plugin::instance().api().banDelete(sch_, id, rc); });
    sent(change);
}

void BanManagerWindow::removeAll()
{
    if (!listError_.isEmpty()) {
        warningBox(this, i18n("The ban list did not load completely (%1). Refresh it first.").arg(listError_));
        return;
    }
    if (bans_.isEmpty() || !confirmTyped(this, i18n("Delete ALL bans (%1) of %2? This cannot be undone (export them first if you may need them).")
                                                   .arg(bans_.size())
                                                   .arg(serverName_)))
        return;
    const int change = beginChange(i18n("All bans deleted."));
    send(change, {i18nc("name of a request to the server", "delete all bans"), i18n("Could not delete the bans")}, [this](const QByteArray& rc) { return Plugin::instance().api().banDeleteAll(sch_, rc); });
    sent(change);
}

// A cell of a table to paste into a spreadsheet: names and reasons come from other people, so they must not start a new
// cell or row, nor a formula (a cell in quotes loses them: what is in them counts).
static QString tableCell(QString text)
{
    text = oneLine(text);
    return !text.isEmpty() && QStringLiteral("=+-@\"").contains(text.at(0)) ? QLatin1Char('\'') + text : text;
}

void BanManagerWindow::copySelected()
{
    applyTypedFilter();
    QStringList lines;
    for (QTreeWidgetItem* it : tree_->selectedItems()) {
        if (it->isHidden())
            continue;  // like Delete and Export: only what the search shows
        QStringList cells;
        for (int c = 0; c < tree_->columnCount(); ++c)
            if (!tree_->isColumnHidden(c))
                cells << tableCell(c == ColExpires || c == ColLeft ? withoutDirectionMarks(it->text(c)) : it->text(c));  // ("never", "permanent")
        lines << cells.join(QLatin1Char('\t'));
    }
    if (lines.isEmpty())
        return;
    setClipboardText(lines.join(QLatin1Char('\n')));
    status_->setText(i18n("Copied %1 ban(s).").arg(lines.size()));
}

void BanManagerWindow::exportBans()
{
    if (!filled_)
        return;  // "Loading the ban list…"
    const QList<BanEntry> sel = selected();
    const QList<BanEntry> which = sel.isEmpty() ? shown() : sel;  // like Delete: only what the search shows
    if (sel.isEmpty() && !listError_.isEmpty() &&
        !askYesNo(this, i18n("The ban list did not load completely (%1): only the %2 ban(s) shown would be exported.\n\nExport them anyway?")
                            .arg(listError_, QString::number(which.size()))))
        return;
    const QString path = askSaveFile(this, i18n("Export Bans"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/bans.json"),
                                     QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    const QJsonArray a = doa::exportBans(which, nowSecs());
    QSaveFile f(path);  // an export that fails half-way never replaces an older one
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(a).toJson()) < 0 || !f.commit()) {
        status_->setText(i18n("Could not write %1: %2").arg(path, f.errorString()));
        return;
    }
    status_->setText(i18n("Exported %1 ban(s) to %2.").arg(a.size()).arg(path));
}

void BanManagerWindow::importBans()
{
    if (!filled_)
        return;  // "Loading the ban list…"
    if (!listError_.isEmpty()) {  // the duplicate check needs the whole list
        warningBox(this, i18n("The ban list did not load completely (%1). Refresh it first.").arg(listError_));
        return;
    }
    const QString path = askOpenFile(this, i18n("Import Bans"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                     QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        status_->setText(i18n("Could not read %1.").arg(path));
        return;
    }
    QString error;
    const auto list = parseBanExport(f.readAll(), &error);
    if (!list) {
        status_->setText(i18n("Nothing was imported: %1 is %2.").arg(QFileInfo(path).fileName(), error));
        return;
    }
    const ImportPlan plan = planImport(*list, bans_, nowSecs());
    if (plan.add.isEmpty()) {
        status_->setText(i18n("Nothing to import (%1 already banned, %2 expired, %3 unreadable).").arg(plan.duplicates).arg(plan.expired).arg(plan.invalid));
        return;
    }
    if (!askYesNo(this, i18n("Add %1 ban(s) to %2?\n%3 already banned here, %4 expired and %5 unreadable ones are skipped.")
                            .arg(QString::number(plan.add.size()), serverName_, QString::number(plan.duplicates), QString::number(plan.expired),
                                 QString::number(plan.invalid))))
        return;
    runBatch(i18n("Import Bans"), plan.add, false,
             i18n("Imported %1 (%2 already banned, %3 expired and %4 unreadable skipped).").arg(plan.add.size()).arg(plan.duplicates).arg(plan.expired).arg(plan.invalid));
}

void BanManagerWindow::banFromHistory()
{
    const auto picked = pickRecent(this, RecentClients::instance().list(Plugin::instance().state().serverUid(sch_)));
    if (!picked)
        return;
    BanEntry b;
    b.uid = picked->uid;
    b.ip = picked->ip.isEmpty() ? QString() : QRegularExpression::escape(picked->ip);
    const auto ban = editBan(this, b, i18nc("window title: ban this client", "Ban %1").arg(picked->nickname));
    if (!ban)
        return;  // cancelled: nothing was sent, the status line stays
    QList<BanEntry> rules{*ban};
    if (!ban->uid.isEmpty() && !ban->ip.isEmpty()) {
        // Two rules, like TeamSpeak's own "ban client": one rule with both would let them in again with a new address, or
        // with a new identity.
        rules.first().ip.clear();
        BanEntry address;
        address.ip = ban->ip;
        address.duration = ban->duration;
        address.reason = ban->reason;
        rules << address;
    }
    const int change = beginChange(i18n("Ban added."));
    for (const BanEntry& rule : std::as_const(rules))
        send(change, {i18nc("name of a request to the server", "ban %1").arg(picked->nickname), i18n("Could not ban %1").arg(picked->nickname)}, [this, rule](const QByteArray& rc) { return Plugin::instance().api().banAdd(sch_, rule, rc); });
    sent(change);
}

}  // namespace doa
