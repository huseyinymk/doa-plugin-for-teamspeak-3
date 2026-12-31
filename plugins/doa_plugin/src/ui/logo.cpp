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
#include "ui/logo.h"

#include "core/plugin.h"
#include "plugin_info.h"
#include "ui/glyph_icons.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPointer>
#include <QSvgRenderer>

static void initLogoResource() { Q_INIT_RESOURCE(logo); }  // outside every namespace, as Qt asks

namespace doa {
namespace {
// DOA's row in the add-on list: the logo goes left of the buttons, as high as the name, author and version lines.
void placeInRow(QWidget* row)
{
    const auto labels = row->findChildren<QLabel*>();
    QLabel *name = nullptr, *logo = nullptr;
    for (QLabel* l : labels) {
        if (l->text() == QLatin1String("<b>" PLUGIN_NAME "</b>"))
            name = l;
        if (l->objectName() == QLatin1String("doa_logo"))
            logo = l;
    }
    if (!name)
        return;
    const auto placeOf = [row](QWidget* w) { return w->mapTo(row, QPoint(0, 0)); };
    int buttons = row->width();
    for (QAbstractButton* b : row->findChildren<QAbstractButton*>())
        if (b->isVisibleTo(row))
            buttons = std::min(buttons, placeOf(b).x());
    const int side = name->fontMetrics().height() * 4;
    const QRect place(buttons - side - side / 5, placeOf(name).y(), side, side);
    bool fits = place.left() >= 0;
    for (QLabel* l : labels)
        if (l != logo && l->isVisibleTo(row) && QRect(placeOf(l), l->sizeHint()).intersects(place))
            fits = false;  // a narrow window: the text goes first
    if (!logo) {
        logo = new QLabel(row);
        logo->setObjectName(QStringLiteral("doa_logo"));
        logo->setAttribute(Qt::WA_TransparentForMouseEvents);
    }
    logo->setGeometry(place);
    logo->setPixmap(logoPixmap(side));
    logo->setVisible(fits);
}

bool isAddonRow(const QWidget* w) { return qstrcmp(w->metaObject()->className(), "com::teamspeak::ui::addons::Addon_Frame") == 0; }

void placeInRowLater(QWidget* w)
{
    postToRuntime([row = QPointer<QWidget>(w)] {  // once TeamSpeak has laid the row out
        if (row)
            placeInRow(row);
    });
}

QPixmap buttonPixmap(const QString& svg, int size)
{
    initLogoResource();
    const int gap = size / 5;  // on both sides: a button puts its text close to the icon, on the left of it in a mirrored window
    QPixmap pm(size + 2 * gap, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QSvgRenderer(svg).render(&p, QRectF(gap, 0, size, size));
    return pm;
}
}  // namespace

QPixmap logoPixmap(int size)
{
    initLogoResource();
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QSvgRenderer(QStringLiteral(":/doa/logo/icon.svg")).render(&p);
    return pm;
}

QPixmap siteLogoPixmap(int size) { return buttonPixmap(QStringLiteral(":/doa/logo/yamakoglu-web.svg"), size); }

QIcon githubIcon(int size, const QPalette& pal)
{
    QIcon icon;
    for (QIcon::Mode mode : {QIcon::Normal, QIcon::Disabled}) {
        QPixmap pm = buttonPixmap(QStringLiteral(":/doa/logo/mark-github-16.svg"), size);
        QPainter p(&pm);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(pm.rect(), glyphColor(pal, mode, QPalette::ButtonText));
        p.end();
        icon.addPixmap(pm, mode);
    }
    return icon;
}

QIcon logoIcon()
{
    static const QIcon icon = [] {
        QIcon i;
        for (int size : {16, 20, 24, 32, 48, 64})
            i.addPixmap(logoPixmap(size));
        return i;
    }();
    return icon;
}

void placeLogo(QObject* obj, QEvent* ev)
{
    const bool shown = ev->type() == QEvent::Show;
    if ((!shown && ev->type() != QEvent::Resize) || !obj->isWidgetType())
        return;
    auto* w = static_cast<QWidget*>(obj);
    if (isAddonRow(w)) {
        placeInRowLater(w);
    } else if (!shown) {
        return;
    } else if (auto* menu = qobject_cast<QMenu*>(w)) {
        for (QAction* a : menu->actions())
            if (a->menu() && a->text().remove(QLatin1Char('&')) == QLatin1String(PLUGIN_NAME)) {
                a->setText(QStringLiteral("DOA Plugin"));  // TeamSpeak takes the full name; the texts say "DOA Plugin > ..."
                a->setIcon(logoIcon());
            }
    } else if (w->isWindow() && w->objectName().startsWith(QLatin1String("doa_"))) {
        w->setWindowIcon(logoIcon());
    }
}

void placeLogoInShownRow()
{
    for (QWidget* w : QApplication::allWidgets())
        if (w->isVisible() && isAddonRow(w))
            placeInRowLater(w);
}

void removeLogos()
{
    for (QWidget* w : QApplication::allWidgets())
        if (w->objectName() == QLatin1String("doa_logo"))
            delete w;
}

}  // namespace doa
