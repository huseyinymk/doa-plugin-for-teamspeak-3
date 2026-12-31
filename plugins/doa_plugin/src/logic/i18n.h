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

#include <QList>
#include <QString>
#include <QStringList>

// Marks a text that is stored in English and shown through i18n(const QString&) later (menu items, page titles, tables).
#define I18N_NOOP(text) QStringLiteral(text)

namespace doa {

// The texts of the interface are written in English in the code; i18n() gives the one of the chosen language, or the
// English one when there is no translation. The translations are resources/i18n/<code>.json, kept complete by
// scripts/update-translations.ps1, which finds every i18n("…"), i18nc("…", "…") and I18N_NOOP("…") in the sources.
QString i18n(const char* english);
QString i18n(const QString& english);
// For a short text that means two things: `context` tells the translator which ("time left on a ban", "Left").
QString i18nc(const char* context, const char* english);

struct Language {
    QString code;  // "de", "pt_BR"
    QString name;  // in the language itself
    bool rightToLeft = false;
};
const QList<Language>& languages();  // English first, the others by code

// The first of these languages ("tr-TR", "zh-Hant-HK": as Windows lists them) that there is a translation for, else "en".
QString matchLanguage(const QStringList& wanted);

void setLanguage(const QString& code);  // empty or unknown: the language of Windows
QString currentLanguage();              // a code of languages()
bool rightToLeft();                     // Arabic, Hebrew, Persian and Urdu windows are mirrored

// Right-to-left texts carry invisible marks that keep their punctuation in place: remove them from a text that is
// stored, exported, copied or logged.
QString withoutDirectionMarks(QString text);

}  // namespace doa
