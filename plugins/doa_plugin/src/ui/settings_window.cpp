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
#include "ui/settings_window.h"

#include "core/general_settings.h"
#include "core/plugin.h"
#include "logic/i18n.h"
#include "ui/dialogs.h"
#include "ui/menu_icons.h"

#include <algorithm>

#include <QApplication>
#include <QDialogButtonBox>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLayout>
#include <QListWidget>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QEvent>
#include <QMainWindow>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace doa {
namespace {
QPointer<SettingsWindow> g_window;

// The wheel scrolls the page; it changes a list or number field under the mouse only while that has the focus.
class WheelScrollsPage : public QObject {
  public:
    using QObject::QObject;
    bool eventFilter(QObject* o, QEvent* ev) override
    {
        if (ev->type() != QEvent::Wheel || static_cast<QWidget*>(o)->hasFocus())
            return false;
        ev->ignore();  // goes on to the scroll area
        return true;
    }
};
}

QWidget* mainWindowWidget()
{
    // another plugin may have a main window of its own (in no particular order): TeamSpeak's has the server tree
    QWidget* found = nullptr;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (qobject_cast<QMainWindow*>(w) && (!found || w->findChild<QWidget*>(QStringLiteral("ServerTreeView"))))
            found = w;
    return found;
}

QList<PageSpec>& SettingsWindow::specs()
{
    static QList<PageSpec> s;
    return s;
}

namespace {
// The pages in list order, grouped by kind; the page list shows each group's heading (none above the general pages,
// which come first). Headings differ from every page title: a page can be looked up in the list by its title.
struct PageGroup {
    QString heading;
    QStringList pages;
};
const QList<PageGroup>& pageGroups()
{
    static const QList<PageGroup> groups{  // (English: shown through i18n())
        {QString(), {QStringLiteral("general"), QStringLiteral("trusted")}},
        {I18N_NOOP("Protection"),
         {QStringLiteral("antimove"), QStringLiteral("stayaway"), QStringLiteral("antichanneljoin"), QStringLiteral("spamblocker"), QStringLiteral("recording")}},
        {I18N_NOOP("Notifications"), {QStringLiteral("notifier"), QStringLiteral("friends")}},
        {I18N_NOOP("Status"), {QStringLiteral("away")}},
        {I18N_NOOP("Tools"), {QStringLiteral("chatlog"), QStringLiteral("extrainfo")}},
        {I18N_NOOP("Appearance"), {QStringLiteral("themes")}},
    };
    return groups;
}

struct PagePlace {
    int rank = 0;
    QString heading;
};
PagePlace placeOf(const QString& id)
{
    PagePlace p;
    for (const PageGroup& g : pageGroups()) {
        const int i = g.pages.indexOf(id);
        if (i >= 0)
            return {p.rank + i, g.heading};
        p.rank += g.pages.size();
    }
    p.heading = I18N_NOOP("Other");  // unlisted pages go last
    return p;
}

constexpr int kPageRole = Qt::UserRole;  // a page's index in specs(); headings have none
constexpr int kEnglishRole = Qt::UserRole + 1;  // its English title (the icons go by it)
int pageOf(const QListWidgetItem* item)
{
    const QVariant page = item ? item->data(kPageRole) : QVariant();
    return page.isValid() ? page.toInt() : -1;
}
}  // namespace
void SettingsWindow::registerPage(const PageSpec& spec)
{
    QList<PageSpec>& all = specs();
    for (const auto& s : all)
        if (s.id == spec.id)
            return;
    int at = all.size();
    while (at > 0 && placeOf(all.at(at - 1).id).rank > placeOf(spec.id).rank)
        --at;
    all.insert(at, spec);
}

void SettingsWindow::unregisterPage(const QString& id)
{
    QList<PageSpec>& all = specs();
    all.erase(std::remove_if(all.begin(), all.end(), [&](const PageSpec& s) { return s.id == id; }), all.end());
}

void SettingsWindow::reloadAllPages()
{
    if (!g_window)
        return;
    for (SettingsPage* p : std::as_const(g_window->pages_))
        if (p)
            p->reload();
}

void SettingsWindow::channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    if (!g_window)
        return;
    for (SettingsPage* p : std::as_const(g_window->pages_))
        if (p)
            p->channelsRecreated(serverUid, oldToNew);
}

void SettingsWindow::closeEvent(QCloseEvent* ev)
{
    if (!kept_)
        for (SettingsPage* p : pages_)
            if (p)
                p->cancel();
    QWidget::closeEvent(ev);
}

QStringList SettingsWindow::pageTitles()
{
    QStringList titles;
    for (const auto& s : specs())
        titles << s.title;
    return titles;
}

SettingsWindow* SettingsWindow::current() { return g_window; }

SettingsWindow::SettingsWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_settings"));
    setWindowTitle(i18n("DOA Plugin Settings"));
    setAttribute(Qt::WA_DeleteOnClose);
    resize(900, 640);

    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("pages"));

    stack_ = new QStackedWidget(this);
    QString group;
    for (int page = 0; page < specs().size(); ++page) {
        const PageSpec& s = specs().at(page);
        if (const QString heading = placeOf(s.id).heading; heading != group) {
            group = heading;
            auto* h = new QListWidgetItem(i18n(heading), list_);
            h->setFlags(Qt::NoItemFlags);  // cannot be chosen; the arrow keys step over it
            QFont bold = list_->font();
            bold.setBold(true);
            h->setFont(bold);
            h->setTextAlignment(Qt::AlignLeft | Qt::AlignBottom);
            h->setSizeHint(QSize(0, QFontMetrics(bold).height() * 7 / 4));  // some room above
        }
        auto* item = new QListWidgetItem(i18n(s.title), list_);  // icons: refreshPageIcons() with the list's own colours
        item->setData(kEnglishRole, s.title);
        item->setData(kPageRole, page);
        stack_->addWidget(new QWidget(stack_));  // placeholder, real page created on first view
        pages_.append(nullptr);
    }
    // wide enough for the longest page title
    list_->setFixedWidth(std::max(180, list_->sizeHintForColumn(0) + 2 * list_->frameWidth() + 24));
    connect(list_, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) { select(pageOf(item)); });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel, this);
    // Explicit texts: Qt's standard button labels follow the Windows language, not the chosen one.
    buttons->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("ok"));
    buttons->button(QDialogButtonBox::Ok)->setText(i18n("OK"));
    buttons->button(QDialogButtonBox::Apply)->setObjectName(QStringLiteral("apply"));
    buttons->button(QDialogButtonBox::Apply)->setText(i18n("Apply"));
    buttons->button(QDialogButtonBox::Cancel)->setObjectName(QStringLiteral("cancel"));
    buttons->button(QDialogButtonBox::Cancel)->setText(i18n("Cancel"));
    connect(buttons->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, [this] {
        applyAll();
        kept_ = true;
        close();
    });
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &SettingsWindow::applyAll);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &QWidget::close);

    auto* body = new QHBoxLayout;
    body->addWidget(list_);
    body->addWidget(stack_, 1);
    auto* root = new QVBoxLayout(this);
    root->addLayout(body, 1);
    root->addWidget(buttons);
}

void SettingsWindow::select(int index)
{
    if (index < 0 || index >= pages_.size())
        return;
    if (!pages_[index]) {
        SettingsPage* page = specs().at(index).make();
        page->setObjectName(QStringLiteral("page_") + specs().at(index).id);
        page->load();
        auto* wheel = new WheelScrollsPage(page);
        for (QWidget* w : page->findChildren<QWidget*>())
            if (qobject_cast<QComboBox*>(w) || qobject_cast<QAbstractSpinBox*>(w)) {
                w->setFocusPolicy(Qt::StrongFocus);  // not by the wheel
                w->installEventFilter(wheel);
            }
        // Scrolls when the window is smaller than the page (small screens, long pages).
        auto* scroll = new QScrollArea(stack_);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(page);
        QWidget* old = stack_->widget(index);
        stack_->insertWidget(index, scroll);
        stack_->removeWidget(old);
        old->deleteLater();
        pages_[index] = page;
    }
    stack_->setCurrentIndex(index);
    fitTo(pages_[index]);
}

void SettingsWindow::applyAll()
{
    for (SettingsPage* p : pages_)
        if (p)
            p->apply();
}

void SettingsWindow::languageChanged()
{
    if (!Plugin::instance().ready())
        return;  // (stopped while "Settings restored" was open)
    const QString before = currentLanguage();
    setLanguage(GeneralSettings::load(Plugin::instance().settings()).language);  // menus follow when they are shown, windows when they are opened
    if (currentLanguage() == before)
        return;
    // after Apply the window stays open: once more, in the new language (after OK it is gone by then)
    postToRuntime([] {
        if (!g_window || !g_window->isVisible())
            return;
        delete g_window.data();
        showPage(QStringLiteral("general"));
    });
}

void SettingsWindow::showPage(const QString& id)
{
    if (!g_window)
        g_window = new SettingsWindow(mainWindowWidget());
    int page = 0;
    for (int i = 0; i < specs().size(); ++i)
        if (specs().at(i).id == id)
            page = i;
    for (int row = 0; row < g_window->list_->count(); ++row)
        if (pageOf(g_window->list_->item(row)) == page)
            g_window->list_->setCurrentRow(row);
    g_window->select(page);
    showInFront(g_window);
}

}  // namespace doa

namespace doa {

// Grows the window so the page fits without scrolling, up to 90% of the screen (the scroll area handles the rest).
void SettingsWindow::fitTo(QWidget* page)
{
    if (!page)
        return;
    layout()->activate();                          // also before the first show(): gives the stack its real size
    const QSize chrome = size() - stack_->size();  // page list, margins, buttons
    QSize want = page->sizeHint() + chrome + QSize(4, 4);
    if (QScreen* s = screen()) {
        const QRect avail = s->availableGeometry();
        want = want.boundedTo(QSize(avail.width() * 9 / 10, avail.height() * 9 / 10));
    }
    resize(size().expandedTo(want));
}

}  // namespace doa

namespace doa {

void sizeToScreen(QWidget* w, double widthShare, double heightShare)
{
    QScreen* s = w->screen();
    if (!s && mainWindowWidget())
        s = mainWindowWidget()->screen();
    if (!s)
        return;
    const QRect avail = s->availableGeometry();
    w->resize(static_cast<int>(avail.width() * widthShare), static_cast<int>(avail.height() * heightShare));
}

}  // namespace doa

namespace doa {

void SettingsWindow::refreshPageIcons()
{
    // In the list's own (style-sheet polished) colours: dark icons on a light theme, light on a dark one; the
    // selected row uses whatever stands out against the selection colour.
    list_->ensurePolished();
    for (int i = 0; i < list_->count(); ++i)
        if (pageOf(list_->item(i)) >= 0)
            list_->item(i)->setIcon(menuIcon(list_->item(i)->data(kEnglishRole).toString(), list_->palette(), QPalette::Text));
    // wide enough for the longest title plus its icon
    list_->setFixedWidth(std::max(180, list_->sizeHintForColumn(0) + 2 * list_->frameWidth() + 24));
}

void SettingsWindow::showEvent(QShowEvent* ev)
{
    refreshPageIcons();
    QWidget::showEvent(ev);
}

void SettingsWindow::changeEvent(QEvent* ev)
{
    if (ev->type() == QEvent::PaletteChange || ev->type() == QEvent::StyleChange)
        refreshPageIcons();
    QWidget::changeEvent(ev);
}

}  // namespace doa

namespace doa {

void closeWhenNoDialog(QWidget* w)
{
    if (!w)
        return;
    // a modal dialog of this window (at any depth: dialogs are separate windows, so not isAncestorOf)
    bool ownDialog = false;
    for (QWidget* top : QApplication::topLevelWidgets()) {
        if (top == w || !top->isVisible() || !top->isModal())
            continue;
        for (QObject* o = top->parent(); o && !ownDialog; o = o->parent())
            ownDialog = o == w;
    }
    if (ownDialog) {
        after(250, [p = QPointer<QWidget>(w)] { closeWhenNoDialog(p); }, w);
        return;
    }
    w->close();
}

}  // namespace doa