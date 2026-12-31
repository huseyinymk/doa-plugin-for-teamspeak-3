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

#include "logic/protection/spam_filter.h"

#include <QtTest>

using namespace doa;

class SpamFilterTests : public QObject {
    Q_OBJECT

    static SpamFilter enabledFilter(const QStringList& privateWords = {})
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.privateMsgs.blockedWords = privateWords;
        f.setRules(c);
        return f;
    }

  private slots:
    void duplicateIgnoresCaseAndTurkishI()
    {
        // the same text in other letter case is the same message (searchFold, like every other comparison)
        SpamFilter f = enabledFilter();
        QVERIFY(!f.check(1, MsgType::Private, "U", "Hello there", 0).has_value());
        QCOMPARE(f.check(1, MsgType::Private, "U", "HELLO THERE", 1000).value_or("pass"), QString("duplicate"));
        QVERIFY(!f.check(1, MsgType::Private, "U", QString::fromUtf8("İstanbul"), 2000).has_value());
        QCOMPARE(f.check(1, MsgType::Private, "U", QString::fromUtf8("ISTANBUL"), 3000).value_or("pass"), QString("duplicate"));
        QVERIFY(!f.check(1, MsgType::Private, "U", "something else", 4000).has_value());
    }

    void blockedWordsAreFoldedOnce()
    {
        // words with spaces around and empty words in the list
        SpamFilter f = enabledFilter({"  Reklam ", "", "   ", QString::fromUtf8("KIZIL")});
        QCOMPARE(f.check(1, MsgType::Private, "U", "bu bir reklam", 0).value_or("pass"), QString("blocked word"));
        QCOMPARE(f.check(1, MsgType::Private, "V", QString::fromUtf8("kızıl elma"), 0).value_or("pass"), QString("blocked word"));
        QVERIFY(!f.check(1, MsgType::Private, "W", "nothing here", 0).has_value());
        // new rules replace the folded words
        SpamConfig c = f.rules();
        c.privateMsgs.blockedWords = QStringList{"other"};
        f.setRules(c);
        QVERIFY(!f.check(1, MsgType::Private, "X", "bu bir reklam", 0).has_value());
        QCOMPARE(f.check(1, MsgType::Private, "Y", "OTHER", 0).value_or("pass"), QString("blocked word"));
    }

    void invisibleCharactersAndTagsHideNothing()
    {
        SpamFilter f = enabledFilter({"badword"});
        SpamConfig c = f.rules();
        c.privateMsgs.blockEmpty = true;
        c.privateMsgs.blockDuplicates = true;
        f.setRules(c);
        const QString zeroWidth(QChar(0x200B)), softHyphen(QChar(0x00AD));
        for (const QString& text : {"bad" + zeroWidth + "word", "bad" + softHyphen + "word", QString("bad[b][/b]word"), QString("b[color=#ff0000]ad[/color]word")})
            QCOMPARE(f.check(1, MsgType::Private, "U", text, 0).value_or("pass"), QString("blocked word"));
        QCOMPARE(f.check(1, MsgType::Private, "U", zeroWidth, 0).value_or("pass"), QString("empty"));
        QVERIFY(!f.check(1, MsgType::Private, "U", "buy this", 0).has_value());
        QCOMPARE(f.check(1, MsgType::Private, "U", "buy" + zeroWidth + " this", 1000).value_or("pass"), QString("duplicate"));
        QVERIFY(!f.check(1, MsgType::Private, "U", QString::fromUtf8("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9 hi"), 2000).has_value());  // a joined emoji is fine
    }

    void historyForgetsQuietSenders()
    {
        // one bucket per tab, type and sender: senders who went quiet must not stay in memory for ever
        SpamFilter f = enabledFilter();
        for (int i = 0; i < 100; ++i)
            QVERIFY(!f.check(1, MsgType::Private, QStringLiteral("U%1").arg(i), "hi", 1000).has_value());
        QCOMPARE(f.trackedSenders(), 100);
        QVERIFY(!f.check(1, MsgType::Private, "late", "hi", 10 * 60 * 1000).has_value());
        QCOMPARE(f.trackedSenders(), 1);
    }

    void recentSendersAreKept()
    {
        SpamFilter f = enabledFilter();
        QVERIFY(!f.check(1, MsgType::Private, "A", "one", 0).has_value());
        QVERIFY(!f.check(1, MsgType::Private, "B", "two", 61000).has_value());  // A's entry is 61 s old: swept
        QCOMPARE(f.trackedSenders(), 1);
        QCOMPARE(f.check(1, MsgType::Private, "B", "TWO", 62000).value_or("pass"), QString("duplicate"));  // B's kept
    }
};
DOA_TEST(SpamFilterTests)
#include "test_spam_filter.moc"
