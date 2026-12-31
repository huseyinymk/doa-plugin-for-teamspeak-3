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

#include "ui/dialogs.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QTranslator>
#include <QtTest>

using namespace doa;

namespace {
// Qt's own texts the way TeamSpeak shows them on a Turkish Windows (it loads Qt's translations for the language).
class FakeTurkish : public QTranslator {
  public:
    bool isEmpty() const override { return false; }
    QString translate(const char* context, const char* source, const char* = nullptr, int = -1) const override
    {
        static const QHash<QString, QString> tr{
            {QStringLiteral("QLineEdit|&Undo"), QStringLiteral("&Geri Al")},
            {QStringLiteral("QLineEdit|&Copy"), QStringLiteral("&Kopyala")},
            {QStringLiteral("QLineEdit|Select All"), QStringLiteral("Tümünü Seç")},
            {QStringLiteral("QWidgetTextControl|&Copy"), QStringLiteral("&Kopyala")},
            {QStringLiteral("QWidgetTextControl|Select All"), QStringLiteral("Tümünü Seç")},
            {QStringLiteral("QScrollBar|Scroll here"), QStringLiteral("Buraya kaydır")},
            {QStringLiteral("QScrollBar|Top"), QStringLiteral("En üst")},
            {QStringLiteral("QShortcut|Ctrl"), QStringLiteral("Ktrl")},
        };
        return tr.value(QString::fromLatin1(context) + QLatin1Char('|') + QString::fromUtf8(source));
    }
};

QStringList texts(QMenu* m)
{
    QStringList out;
    for (QAction* a : m->actions())
        if (!a->isSeparator())
            out << a->text();
    return out;
}
}  // namespace

class SharedUiTests : public QObject {
    Q_OBJECT
  private slots:
    void editMenusOfDoaWindowsAreEnglish()
    {
        FakeTurkish turkish;
        qApp->installTranslator(&turkish);
        QWidget window;
        window.setObjectName(QStringLiteral("doa_settings"));
        auto* line = new QLineEdit(&window);
        QMenu* menu = line->createStandardContextMenu();
        QVERIFY(texts(menu).first().startsWith(QStringLiteral("&Geri Al")));  // as TeamSpeak shows it
        QVERIFY(translateStandardMenu(menu));
        const QStringList english = texts(menu);
        QVERIFY2(english.first().startsWith(QStringLiteral("&Undo")), qPrintable(english.join('|')));
        QVERIFY(english.contains(QStringLiteral("Select All")) || english.last().startsWith(QStringLiteral("Select All")));
        for (const QString& t : english)
            QVERIFY2(!t.contains(QStringLiteral("Geri")) && !t.contains(QStringLiteral("Kopyala")) && !t.contains(QStringLiteral("Ktrl")),
                     qPrintable(t));
        delete menu;

        // multi-line fields (QWidgetTextControl's menu)
        auto* text = new QPlainTextEdit(&window);
        menu = text->createStandardContextMenu();
        QVERIFY(translateStandardMenu(menu));
        for (const QString& t : texts(menu))
            QVERIFY2(!t.contains(QStringLiteral("Kopyala")) && !t.contains(QStringLiteral("Tümünü")), qPrintable(t));
        delete menu;

        // a scroll bar's menu
        auto* bar = new QScrollBar(Qt::Vertical, &window);
        menu = new QMenu(bar);
        menu->addAction(QScrollBar::tr("Scroll here"));
        menu->addSeparator();
        menu->addAction(QScrollBar::tr("Top"));
        QVERIFY(translateStandardMenu(menu));
        QCOMPARE(texts(menu), (QStringList{QStringLiteral("Scroll here"), QStringLiteral("Top")}));
        delete menu;

        // TeamSpeak's own windows keep their language
        QWidget theirs;
        theirs.setObjectName(QStringLiteral("OptionsDialog"));
        auto* other = new QLineEdit(&theirs);
        menu = other->createStandardContextMenu();
        QVERIFY(!translateStandardMenu(menu));
        QVERIFY(texts(menu).first().startsWith(QStringLiteral("&Geri Al")));
        delete menu;
        // and so do menus that are not Qt's standard ones
        QMenu own(&window);
        own.addAction(QStringLiteral("Tümünü Seç"));
        QVERIFY(!translateStandardMenu(&own));
        qApp->removeTranslator(&turkish);
    }

    void enterConfirmsOnceTheWordIsTyped()
    {
        const auto type = [](const QString& word) {
            QTimer::singleShot(50, [word] {
                for (QWidget* w : QApplication::topLevelWidgets())
                    if (w->objectName() == QLatin1String("doa_confirm_typed") && w->isVisible()) {
                        auto* field = w->findChild<QLineEdit*>(QStringLiteral("word"));
                        QTest::keyClicks(field, word);
                        QTest::keyClick(field, Qt::Key_Return);
                    }
            });
            return confirmTyped(nullptr, QStringLiteral("Sure?"));
        };
        QVERIFY(!type(QStringLiteral("DELET")));  // Enter too early cancels
        QVERIFY(type(QStringLiteral("DELETE")));
    }

    void questionDoesNotBlock()
    {
        int answer = -1;
        QObject context;
        QPointer<QDialog> d = askYesNoLater(nullptr, QStringLiteral("Kick it?"), true, &context, [&](bool yes) { answer = yes ? 1 : 0; });
        QVERIFY(d);
        QVERIFY(d->isVisible());
        QCOMPARE(d->objectName(), QStringLiteral("doa_question"));
        QCOMPARE(answer, -1);  // returned at once, nothing answered yet
        d->findChild<QPushButton*>(QStringLiteral("yes"))->click();
        QCOMPARE(answer, 1);
        QTRY_VERIFY(!d);  // deletes itself

        d = askYesNoLater(nullptr, QStringLiteral("Kick it?"), true, &context, [&](bool yes) { answer = yes ? 1 : 0; });
        d->close();  // the window's close button: No
        QCOMPARE(answer, 0);
        QTRY_VERIFY(!d);

        // the asker is gone (plugin stopped, tab closed): the answer goes nowhere
        answer = -1;
        auto* gone = new QObject;
        d = askYesNoLater(nullptr, QStringLiteral("Kick it?"), true, gone, [&](bool yes) { answer = yes ? 1 : 0; });
        delete gone;
        d->findChild<QPushButton*>(QStringLiteral("yes"))->click();
        QCOMPARE(answer, -1);
        QTRY_VERIFY(!d);
    }

    void passwordPromptDoesNotBlock()
    {
        QObject context;
        std::optional<QString> got;
        bool called = false;
        QPointer<QDialog> d = askPasswordLater(nullptr, QStringLiteral("Room"), &context, [&](std::optional<QString> pw) {
            called = true;
            got = pw;
        });
        QVERIFY(d && d->isVisible());
        QCOMPARE(d->objectName(), QStringLiteral("doa_password"));
        QVERIFY(!called);
        d->findChild<QLineEdit*>(QStringLiteral("password"))->setText(QStringLiteral("s3cret"));
        d->findChild<QPushButton*>(QStringLiteral("ok"))->click();
        QVERIFY(called);
        QCOMPARE(got, std::optional<QString>(QStringLiteral("s3cret")));
        QTRY_VERIFY(!d);

        called = false;
        d = askPasswordLater(nullptr, QStringLiteral("Room"), &context, [&](std::optional<QString> pw) {
            called = true;
            got = pw;
        });
        d->findChild<QPushButton*>(QStringLiteral("cancel"))->click();
        QVERIFY(called);
        QVERIFY(!got);
        QTRY_VERIFY(!d);
    }
};
DOA_TEST(SharedUiTests)
#include "test_shared_ui.moc"
