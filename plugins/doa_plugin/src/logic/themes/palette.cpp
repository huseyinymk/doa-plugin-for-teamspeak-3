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
#include "logic/themes/palette.h"

#include "logic/text_fold.h"
#include "logic/themes/theme_template.h"

#include <QCryptographicHash>
#include <QFile>
#include <algorithm>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>

namespace doa {

namespace {
QColor parseColor(const QString& s)
{
    static const QRegularExpression rgb(QStringLiteral("^rgb\\((\\d+),(\\d+),(\\d+)\\)$"));
    const QRegularExpressionMatch m = rgb.match(s.trimmed());
    if (m.hasMatch())
        return QColor(m.captured(1).toInt(), m.captured(2).toInt(), m.captured(3).toInt());
    const QColor c(s.trimmed());
    return c.isValid() && s.trimmed().startsWith(QLatin1Char('#')) ? c : QColor();
}

QColor withLightness(const QColor& c, qreal l)
{
    return QColor::fromHslF(c.hslHueF() < 0 ? 0 : c.hslHueF(), c.hslSaturationF(), qBound<qreal>(0.0, l, 1.0)).toRgb();
}

PaletteBase baseOf(const QString& base)
{
    if (base == QLatin1String("black"))
        return PaletteBase::Black;
    if (base == QLatin1String("light"))
        return PaletteBase::Light;
    return PaletteBase::Dark;
}

bool isBuiltIn(const QString& id) { return id == QLatin1String("normal") || id == QLatin1String("dark") || id == QLatin1String("black"); }

// The base palettes never change at run time: built once instead of on every presetColor()/setPresetColor() call.
const QHash<QString, QColor>& cachedBase(PaletteBase base)
{
    static const QHash<QString, QColor> palettes[] = {basePalette(PaletteBase::Dark), basePalette(PaletteBase::Black), basePalette(PaletteBase::Light)};
    return palettes[static_cast<int>(base)];
}
}  // namespace

const QList<ColorRole>& colorRoles()
{
    static const QList<ColorRole> roles = [] {
        QList<ColorRole> out;
        themeImages();  // registers the resources
        QFile f(QStringLiteral(":/doa/themes/roles.json"));
        if (!f.open(QIODevice::ReadOnly))
            return out;
        for (const QJsonValue& v : QJsonDocument::fromJson(f.readAll()).array()) {
            const QJsonObject o = v.toObject();
            out.append({o.value(QStringLiteral("id")).toString(), o.value(QStringLiteral("label")).toString(), o.value(QStringLiteral("kind")).toString(),
                        parseColor(o.value(QStringLiteral("dark")).toString())});
        }
        return out;
    }();
    return roles;
}

QHash<QString, QColor> basePalette(PaletteBase base)
{
    QHash<QString, QColor> p;
    for (const ColorRole& r : colorRoles()) {
        const qreal l = r.dark.lightnessF();
        QColor c = r.dark;
        if (base == PaletteBase::Black) {
            if (r.id == QLatin1String("MainBackground"))
                c = QColor(0, 0, 0);
            else if (r.kind == QLatin1String("background"))
                c = withLightness(r.dark, l * 0.35);
            else if (r.kind == QLatin1String("border"))
                c = withLightness(r.dark, l * 0.6);
        } else if (base == PaletteBase::Light) {
            if (r.kind == QLatin1String("background"))
                c = withLightness(r.dark, 1.0 - l * 0.5);
            else if (r.kind == QLatin1String("border"))
                c = withLightness(r.dark, 0.75 - l);
            else if (r.kind == QLatin1String("text") || r.kind == QLatin1String("icon"))
                c = withLightness(r.dark, 1.0 - l);
        }
        p.insert(r.id, c);
    }
    return p;
}

QJsonObject ThemePreset::toJson() const
{
    QJsonObject c;
    for (auto it = colors.cbegin(); it != colors.cend(); ++it)
        if (it->isValid())
            c.insert(it.key(), it->name(QColor::HexRgb).toUpper());
    return {{QStringLiteral("id"), id}, {QStringLiteral("name"), name}, {QStringLiteral("base"), base}, {QStringLiteral("colors"), c}};
}

ThemePreset ThemePreset::fromJson(const QJsonObject& o)
{
    ThemePreset p;
    p.id = o.value(QStringLiteral("id")).toString();
    // a user preset's id names a folder under styles\doa that DOA writes and deletes: only the form newPresetId()
    // makes ("u" and digits) is accepted, so a hand-edited id can never point elsewhere ("..", "a/b")
    static const QRegularExpression userId(QStringLiteral("^u[0-9]{1,9}\\z"));
    if (!isBuiltIn(p.id) && !userId.match(p.id).hasMatch())
        p.id.clear();
    p.name = o.value(QStringLiteral("name")).toString(p.id);
    p.base = o.value(QStringLiteral("base")).toString();
    if (p.base != QLatin1String("black") && p.base != QLatin1String("light"))
        p.base = QStringLiteral("dark");  // anything else has no palette
    p.builtIn = isBuiltIn(p.id);
    const QJsonObject c = o.value(QStringLiteral("colors")).toObject();
    for (auto it = c.begin(); it != c.end(); ++it) {
        const QColor col = parseColor(it.value().toString());
        if (col.isValid())
            p.colors.insert(it.key(), col);
    }
    return p;
}

QList<ThemePreset> builtInPresets()
{
    ThemePreset normal, dark, black;
    normal.id = QStringLiteral("normal");
    normal.name = QStringLiteral("Normal");
    normal.base = QStringLiteral("normal");
    dark.id = dark.base = QStringLiteral("dark");
    dark.name = QStringLiteral("Dark");
    black.id = black.base = QStringLiteral("black");
    black.name = QStringLiteral("Black");
    normal.builtIn = dark.builtIn = black.builtIn = true;
    return {normal, dark, black};
}

QColor presetColor(const ThemePreset& p, const QString& role)
{
    const QColor own = p.colors.value(role);
    return own.isValid() ? own : cachedBase(baseOf(p.base)).value(role);
}

QHash<QString, QColor> presetPalette(const ThemePreset& p)
{
    if (p.base == QLatin1String("normal"))
        return {};
    QHash<QString, QColor> pal = cachedBase(baseOf(p.base));
    for (auto it = p.colors.cbegin(); it != p.colors.cend(); ++it)
        if (it->isValid() && pal.contains(it.key()))
            pal.insert(it.key(), *it);
    return pal;
}

ThemePreset duplicatePreset(const ThemePreset& p, const QString& name, const QString& id)
{
    ThemePreset c;
    c.id = id;
    c.name = name;
    c.base = p.id == QLatin1String("normal") ? QStringLiteral("light") : (p.builtIn ? p.id : p.base);
    c.colors = p.builtIn ? QHash<QString, QColor>() : p.colors;
    return c;
}

QString newPresetId(const QList<ThemePreset>& all)
{
    for (int n = 1;; ++n) {
        const QString id = QStringLiteral("u%1").arg(n);
        if (std::none_of(all.cbegin(), all.cend(), [&](const ThemePreset& p) { return p.id == id; }))
            return id;
    }
}

bool presetNameFree(const QList<ThemePreset>& all, const QString& name, const QString& exceptId)
{
    const QString n = searchFold(name.trimmed());  // like every other name comparison: case, Turkish İ/ı, NFC
    if (n.isEmpty())
        return false;
    return std::none_of(all.cbegin(), all.cend(), [&](const ThemePreset& p) { return p.id != exceptId && searchFold(p.name.trimmed()) == n; });
}

QString uniquePresetName(const QList<ThemePreset>& all, const QString& wanted)
{
    const QString base = wanted.trimmed();
    if (presetNameFree(all, base, QString()))
        return base;
    for (int n = 2;; ++n) {
        const QString name = QStringLiteral("%1 %2").arg(base, QString::number(n));
        if (presetNameFree(all, name, QString()))
            return name;
    }
}

void setPresetColor(ThemePreset& p, const QString& role, const QColor& color)
{
    const QHash<QString, QColor>& base = cachedBase(baseOf(p.base));
    if (!base.contains(role) || !color.isValid())
        return;
    if (base.value(role).rgb() == color.rgb())
        p.colors.remove(role);
    else
        p.colors.insert(role, color);
}

}  // namespace doa

namespace doa {

QString paletteKey(const QHash<QString, QColor>& palette)
{
    QByteArray all;
    for (const ColorRole& r : colorRoles())
        all += r.id.toUtf8() + '=' + palette.value(r.id).name().toUtf8() + ';';
    return QString::fromLatin1(QCryptographicHash::hash(all, QCryptographicHash::Md5).toHex().left(8));
}

}  // namespace doa
