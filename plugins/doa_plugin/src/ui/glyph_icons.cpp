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
#include "ui/glyph_icons.h"

#include <QApplication>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include <cmath>

namespace doa {

namespace {
double luminance(const QColor& c)
{
    const auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

double contrast(const QColor& a, const QColor& b)
{
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

QPixmap render(char32_t cp, int size, const QColor& color)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QFont f(glyphFontFamily());
    f.setPixelSize(std::max(8, size * 7 / 8));
    QPainterPath path;
    path.addText(0, 0, f, QString::fromUcs4(&cp, 1));
    const QRectF box = path.boundingRect();
    p.translate(QPointF(size, size) / 2 - box.center());
    // The font's strokes are thin: fill and outline the glyph, which makes every stroke about 1.5x as thick.
    p.fillPath(path, color);
    p.strokePath(path, QPen(color, size / 20.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    return pm;
}
}  // namespace

QString glyphFontFamily()
{
    // Returns Qt's own copy of the name, never our literal: the family ends up in Qt's global font cache, which
    // TeamSpeak clears on exit after this DLL is unloaded (a literal there pointed into the unloaded DLL: crash).
    static const QString family = [] {
        const QStringList all = QFontDatabase().families();
        for (const char* wanted : {"Segoe Fluent Icons", "Segoe MDL2 Assets"}) {
            const int i = all.indexOf(QLatin1String(wanted));
            if (i >= 0)
                return all.at(i);
        }
        return QString();
    }();
    return family;
}

QColor glyphColor(const QPalette& pal, QIcon::Mode mode, QPalette::ColorRole textRole)
{
    const QColor text = pal.color(QPalette::Active, textRole);
    if (mode == QIcon::Selected) {
        const QColor highlight = pal.color(QPalette::Active, QPalette::Highlight);
        const QColor highlighted = pal.color(QPalette::Active, QPalette::HighlightedText);
        return contrast(highlighted, highlight) > contrast(text, highlight) ? highlighted : text;
    }
    if (mode == QIcon::Disabled) {
        QColor c = text;
        c.setAlpha(102);
        return c;
    }
    return text;
}

QIcon glyphIcon(char32_t codepoint, const QPalette& pal, QPalette::ColorRole textRole)
{
    // Plain pixmaps (Qt's own icon engine): copies of these icons live on in TeamSpeak's menus and Qt's style caches
    // until the application exits, after this DLL is gone, so no code of ours may be inside them.
    if (codepoint == 0 || glyphFontFamily().isEmpty())
        return QIcon();
    QIcon icon;
    for (int size : {16, 20, 24, 32, 48})
        for (QIcon::Mode mode : {QIcon::Normal, QIcon::Selected, QIcon::Disabled})
            icon.addPixmap(render(codepoint, size, glyphColor(pal, mode, textRole)), mode);
    return icon;
}

QIcon glyphIcon(char32_t codepoint) { return glyphIcon(codepoint, qApp ? qApp->palette() : QPalette(), QPalette::WindowText); }

}  // namespace doa
