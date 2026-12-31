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

#include "logic/text_split.h"

#include <QtTest>

using doa::splitMessage;

// Long messages are split at TeamSpeak's UTF-8 byte limit: never inside a character.
class TextSplitTests : public QObject {
    Q_OBJECT
    const QString emoji_ = QString::fromUtf8("\xF0\x9F\x98\x80");  // 😀: 4 bytes, a surrogate pair
    const QString euro_ = QString::fromUtf8("\xE2\x82\xAC");      // €: 3 bytes

    static void checkParts(const QString& text, int limit)
    {
        const QStringList parts = splitMessage(text, limit);
        QString joined;
        for (const QString& p : parts) {
            QVERIFY(!p.isEmpty());
            QVERIFY2(p.toUtf8().size() <= limit, qPrintable(p));
            QVERIFY(!p.front().isLowSurrogate());
            QVERIFY(!p.back().isHighSurrogate());
            joined += p;
        }
        // nothing lost except the separators the split consumed (one space or newline per cut)
        QVERIFY(joined.size() <= text.size());
        QVERIFY(text.size() - joined.size() < parts.size());
    }

  private slots:
    void oneEmojiOverTheLimitStaysWhole()
    {
        // a single character larger than the limit is sent whole, never half a surrogate pair
        QCOMPARE(splitMessage(emoji_, 3), QStringList{emoji_});
        QCOMPARE(splitMessage(emoji_ + emoji_, 3), (QStringList{emoji_, emoji_}));
    }

    void threeByteCharacters()
    {
        QCOMPARE(splitMessage(euro_.repeated(3), 7), (QStringList{euro_.repeated(2), euro_}));
        QCOMPARE(splitMessage(euro_.repeated(3), 9), QStringList{euro_.repeated(3)});
        QCOMPARE(splitMessage(euro_ + emoji_ + euro_, 7), (QStringList{euro_ + emoji_, euro_}));
    }

    void loneHighSurrogateAtTheEnd()
    {
        // broken UTF-16 (a cut-off pair at the very end) must not crash or loop
        const QString broken = QStringLiteral("ab") + QChar(0xD83D);
        const QStringList parts = splitMessage(broken, 3);
        QCOMPARE(parts.join(QString()), broken);
        for (const QString& p : parts)
            QVERIFY(!p.isEmpty());
        QCOMPARE(splitMessage(QString(QChar(0xD83D)), 1).size(), 1);
    }

    void charactersMadeOfSeveralCodePointsStayWhole()
    {
        // what the reader sees as one character is not cut in two either (a long text without spaces)
        const QString accent = QStringLiteral("e") + QChar(0x0301);                                              // é typed as e + accent: 3 bytes
        const QString skinTone = QString::fromUtf8("\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD");                        // 👍🏽: 8 bytes
        const QString flag = QString::fromUtf8("\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7");                            // 🇹🇷: 8 bytes
        const QString family = QString::fromUtf8("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7");  // 👨‍👩‍👧: 18 bytes
        QCOMPARE(splitMessage(accent.repeated(3), 4), (QStringList{accent, accent, accent}));
        QCOMPARE(splitMessage(accent.repeated(3), 7), (QStringList{accent.repeated(2), accent}));
        QCOMPARE(splitMessage(skinTone.repeated(2), 12), (QStringList{skinTone, skinTone}));
        QCOMPARE(splitMessage(flag.repeated(2), 12), (QStringList{flag, flag}));
        for (int limit : {18, 22, 25, 29, 35})
            QCOMPARE(splitMessage(family.repeated(2), limit), (QStringList{family, family}));
        // longer than a whole part: cut between its code points after all
        const QStringList parts = splitMessage(family, 8);
        QCOMPARE(parts.join(QString()), family);
        for (const QString& p : parts)
            QVERIFY(p.toUtf8().size() <= 8 && !p.front().isLowSurrogate() && !p.back().isHighSurrogate());
    }

    void blankPartsAreLeftOut()
    {
        // every part is a message to everyone: none of them is empty to the reader
        QCOMPARE(splitMessage(QString(20, QLatin1Char('\n')) + QStringLiteral("abc"), 5), QStringList{QStringLiteral("\n\nabc")});
        QCOMPARE(splitMessage(QStringLiteral("abc") + QString(20, QLatin1Char(' ')), 5).size(), 1);
        QVERIFY(splitMessage(QStringLiteral(" \n "), 100).isEmpty());
    }

    void everyPartFitsTheLimit()
    {
        const QString mixed = QString::fromUtf8("Merhaba dünya ") + emoji_ + euro_ + QStringLiteral(" x\n") + emoji_.repeated(5) + QString::fromUtf8(" şğüİı ") +
                              euro_.repeated(4) + QStringLiteral(" end");
        for (int limit = 4; limit <= 40; ++limit)
            checkParts(mixed, limit);
    }
};
DOA_TEST(TextSplitTests)
#include "test_text_split.moc"
