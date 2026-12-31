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
#include "logic/themes/theme_template.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#include <algorithm>

// The resources live in the static doa_core library: they must be registered explicitly (outside any namespace).
static void doaInitThemeResources()
{
    static bool done = false;
    if (!done) {
        done = true;
        Q_INIT_RESOURCE(themes);
    }
}

namespace doa {

namespace {
const QString& themesRoot()
{
    static const QString r = QString::fromLatin1(":/doa/themes/");
    return r;
}
}  // namespace

QString renderTemplate(const QString& tpl, const QHash<QString, QColor>& palette)
{
    QString out;
    out.reserve(tpl.size());
    int pos = 0;
    while (true) {
        const int start = tpl.indexOf(QLatin1String("{{"), pos);
        if (start < 0)
            break;
        const int end = tpl.indexOf(QLatin1String("}}"), start + 2);
        if (end < 0)
            break;
        out += tpl.midRef(pos, start - pos);
        const auto it = palette.constFind(tpl.mid(start + 2, end - start - 2));
        if (it == palette.cend() || !it->isValid())
            out += tpl.midRef(start, end + 2 - start);  // unknown: unchanged
        else
            out += it->name(QColor::HexRgb).toUpper();
        pos = end + 2;
    }
    out += tpl.midRef(pos);
    return out;
}

QString themeTemplate(const QString& relativePath)
{
    doaInitThemeResources();
    QFile f(themesRoot() + relativePath);
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(f.readAll());  // a heap copy: nothing points into the resource data
}

QStringList themeImages()
{
    doaInitThemeResources();
    return QDir(themesRoot() + QStringLiteral("gfx")).entryList(QDir::Files, QDir::Name);
}

QString themedTemplate(QString teamSpeaks, const QHash<QString, QColor>& palette)
{
    static const QRegularExpression blue(QStringLiteral("color:\\s*blue\\b"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression red(QStringLiteral("color:\\s*(dark)?red\\b"), QRegularExpression::CaseInsensitiveOption);
    return teamSpeaks.replace(blue, QStringLiteral("color: ") + palette.value(QStringLiteral("Link")).name())
        .replace(red, QStringLiteral("color: ") + palette.value(QStringLiteral("Bad")).name());
}

QString plainStyle(QString css) { return css.remove(QLatin1Char('\r')).trimmed(); }

bool isChatStyle(const QString& css, const QString& doaMark, const QStringList& teamSpeakStyles)
{
    if (css.isEmpty())
        return false;
    if (!doaMark.isEmpty() && css.startsWith(doaMark))
        return true;
    const bool anyKnown = std::any_of(teamSpeakStyles.cbegin(), teamSpeakStyles.cend(), [](const QString& s) { return !s.isEmpty(); });
    return !anyKnown || teamSpeakStyles.contains(plainStyle(css));
}

}  // namespace doa
