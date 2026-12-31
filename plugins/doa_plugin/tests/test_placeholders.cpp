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
#include "test_registry.h"

#include "logic/protection/placeholders.h"

#include <QtTest>

using doa::fillPlaceholders;

// Braces in the texts the user types (and in nicknames) that are not placeholders. The normal cases are in test_protection.
class PlaceholderTests : public QObject {
    Q_OBJECT
    const QHash<QString, QString> vars_{{"nickname", "Ali"}, {"empty", ""}};

  private slots:
    void bracesAroundAPlaceholderStay()
    {
        QCOMPARE(fillPlaceholders("{{nickname}}", vars_), QString("{Ali}"));
        QCOMPARE(fillPlaceholders("{ {nickname} }", vars_), QString("{ Ali }"));
        QCOMPARE(fillPlaceholders("}{nickname}{", vars_), QString("}Ali{"));
        QCOMPARE(fillPlaceholders("{x{nickname}", vars_), QString("{xAli"));
    }

    void unfinishedAndUnknownOnesStayAsWritten()
    {
        for (const char* text : {"{nickname", "nickname}", "{", "}", "{}", "{Nickname}", "{ nickname }", ""})
            QCOMPARE(fillPlaceholders(text, vars_), QString(text));
    }

    void severalAndEmptyValues()
    {
        QCOMPARE(fillPlaceholders("{nickname}{nickname}", vars_), QString("AliAli"));
        QCOMPARE(fillPlaceholders("[{empty}]", vars_), QString("[]"));
        QCOMPARE(fillPlaceholders("no variables {nickname}", {}), QString("no variables {nickname}"));
    }
};
DOA_TEST(PlaceholderTests)
#include "test_placeholders.moc"
