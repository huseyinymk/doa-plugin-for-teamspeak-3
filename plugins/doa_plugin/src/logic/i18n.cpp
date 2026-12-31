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
#include "logic/i18n.h"

#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

#include <algorithm>

// The resources live in the static doa_core library: they must be registered explicitly (outside any namespace).
static void doaInitI18nResources() { Q_INIT_RESOURCE(i18n); }

namespace doa {

namespace {
QString g_code = QStringLiteral("en");
QHash<QString, QString> g_texts;  // heap strings: may live on in TeamSpeak's menus after this DLL is gone

QString lookUp(const QString& key, const QString& english)
{
    const auto it = g_texts.constFind(key);
    return it == g_texts.cend() || it->isEmpty() ? english : *it;
}

constexpr QChar kEmbed(0x202B), kRightToLeft(0x200F), kEmbedEnd(0x202C);

// TeamSpeak runs left to right, and Qt draws the texts of buttons, check boxes and menus in the direction of the
// application: without these marks the full stop, "…" and Latin words of a right-to-left sentence are on its wrong side.
// Not for a part of a line, such as " min".
QString embedded(const QString& text)
{
    if (text.startsWith(QLatin1Char(' ')) || text.endsWith(QLatin1Char(' ')))
        return text;
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString& line : lines)
        if (!line.isEmpty())
            line = QString(kEmbed) + kRightToLeft + line + kEmbedEnd;
    return lines.join(QLatin1Char('\n'));
}
}  // namespace

QString i18n(const char* english) { return i18n(QString::fromUtf8(english)); }
QString i18n(const QString& english) { return lookUp(english, english); }
QString i18nc(const char* context, const char* english)
{
    const QString text = QString::fromUtf8(english);
    return lookUp(QString::fromUtf8(context) + QLatin1Char('|') + text, text);
}

const QList<Language>& languages()
{
    const auto u = [](const char* s) { return QString::fromUtf8(s); };
    static const QList<Language> all{
        {u("en"), u("English")},
        {u("ar"), u("العربية"), true},
        {u("az"), u("Azərbaycanca")},
        {u("bn"), u("বাংলা")},
        {u("de"), u("Deutsch")},
        {u("el"), u("Ελληνικά")},
        {u("es"), u("Español")},
        {u("fa"), u("فارسی"), true},
        {u("fr"), u("Français")},
        {u("he"), u("עברית"), true},
        {u("hi"), u("हिन्दी")},
        {u("id"), u("Bahasa Indonesia")},
        {u("it"), u("Italiano")},
        {u("ja"), u("日本語")},
        {u("ko"), u("한국어")},
        {u("mr"), u("मराठी")},
        {u("nl"), u("Nederlands")},
        {u("pl"), u("Polski")},
        {u("pt_BR"), u("Português (Brasil)")},
        {u("ru"), u("Русский")},
        {u("sv"), u("Svenska")},
        {u("ta"), u("தமிழ்")},
        {u("te"), u("తెలుగు")},
        {u("th"), u("ไทย")},
        {u("tr"), u("Türkçe")},
        {u("ur"), u("اردو"), true},
        {u("vi"), u("Tiếng Việt")},
        {u("zh_CN"), u("简体中文")},
        {u("zh_TW"), u("繁體中文")},
    };
    return all;
}

QString matchLanguage(const QStringList& wanted)
{
    for (const QString& w : wanted) {
        const QStringList parts = w.split(QLatin1Char('-'));
        const QString language = parts.first().toLower();
        if (language == QLatin1String("zh")) {
            const bool traditional = !parts.contains(QStringLiteral("Hans")) && std::any_of(parts.cbegin(), parts.cend(), [](const QString& p) {
                return p == QLatin1String("Hant") || p == QLatin1String("TW") || p == QLatin1String("HK") || p == QLatin1String("MO");
            });
            return traditional ? QStringLiteral("zh_TW") : QStringLiteral("zh_CN");
        }
        for (const Language& l : languages())
            if (l.code.section(QLatin1Char('_'), 0, 0) == language)
                return l.code;  // Portuguese of Portugal: Brazil's is closer than English
    }
    return QStringLiteral("en");
}

void setLanguage(const QString& code)
{
    const auto& all = languages();
    const bool known = std::any_of(all.cbegin(), all.cend(), [&](const Language& l) { return l.code == code; });
    g_code = known ? code : matchLanguage(QLocale::system().uiLanguages());
    g_texts.clear();
    if (g_code == QLatin1String("en"))
        return;
    doaInitI18nResources();
    QFile f(QStringLiteral(":/doa/i18n/%1.json").arg(g_code));
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    g_texts.reserve(o.size());
    const bool rtl = rightToLeft();
    for (auto it = o.begin(); it != o.end(); ++it)
        g_texts.insert(it.key(), rtl ? embedded(it.value().toString()) : it.value().toString());
}

QString withoutDirectionMarks(QString text) { return text.remove(kEmbed).remove(kRightToLeft).remove(kEmbedEnd); }

QString currentLanguage() { return g_code; }

bool rightToLeft()
{
    const auto& all = languages();
    return std::any_of(all.cbegin(), all.cend(), [](const Language& l) { return l.code == g_code && l.rightToLeft; });
}

}  // namespace doa
