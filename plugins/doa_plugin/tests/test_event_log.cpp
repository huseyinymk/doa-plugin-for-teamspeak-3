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

#include "fake_server.h"

#include "core/event_log.h"
#include "core/plugin.h"
#include "ui/event_log_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTreeWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>
#include <memory>

using namespace doa;

namespace {
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t, char** out)
{
    *out = static_cast<char*>(std::malloc(7));
    std::memcpy(*out, "Server", 7);
    return ERROR_ok;
}

struct Window {
    Window()
    {
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.getServerVariableAsString = fakeServerString;
        Plugin::instance().setFunctions(f);
        EventLogWindow::open();
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_event_log"))
                w = t;
    }
    ~Window()
    {
        delete w;
        Plugin::instance().setFunctions(TS3Functions{});
    }
    QStringList rows() const
    {
        QStringList out;
        auto* tree = w->findChild<QTreeWidget*>("events");
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            out << tree->topLevelItem(i)->text(3);
        return out;
    }
    QWidget* w = nullptr;
};

// as TeamSpeak's events arrive (an event addressed to the tab: no server-wide check needed)
void logEvent(const QString& type, const QString& text) { evlog::emitEvent(1, type, text, true); }
}  // namespace

class EventLogTests : public QObject {
    Q_OBJECT
  private slots:
    void toolTipsArePlainText()
    {
        // a tool tip that looks like HTML is shown as such: a message could make TeamSpeak load a picture from a share
        Window window;
        logEvent("Message", "[private] Ali: <img src=\"//example.invalid/share/x.png\">");
        QTreeWidgetItem* row = window.w->findChild<QTreeWidget*>("events")->topLevelItem(0);
        QVERIFY(row);
        QVERIFY2(!row->toolTip(3).contains("<img"), qPrintable(row->toolTip(3)));
        QVERIFY(row->toolTip(3).contains("example.invalid"));
    }
    void aMessageWithManyLinesIsOneRow()
    {
        // every row is as high as the first one
        Window window;
        logEvent("Message", "one\ntwo" + QString("\n\u2028").repeated(50) + "end");
        logEvent("Move", "A switched");
        auto* tree = window.w->findChild<QTreeWidget*>("events");
        QCOMPARE(tree->topLevelItemCount(), 2);
        QVERIFY2(tree->visualItemRect(tree->topLevelItem(1)).height() < 3 * tree->fontMetrics().height(), qPrintable(QString::number(tree->visualItemRect(tree->topLevelItem(1)).height())));
        QCOMPARE(tree->topLevelItem(0)->text(3), QString("one two end"));
        QVERIFY(tree->topLevelItem(0)->toolTip(3).contains("one\ntwo"));  // as it was written
    }
    void aLostConnectionSaysWhichServer()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 first = s.addTab(1, 10), second = s.addTab(2, 10);
        Plugin& p = Plugin::instance();
        p.onConnectStatus(first, STATUS_CONNECTION_ESTABLISHED, 0);  // (the window is opened later)
        EventLogWindow::open();
        const std::unique_ptr<QWidget> w(FakeServer::window("doa_event_log"));
        auto* tree = w->findChild<QTreeWidget*>("events");
        s.disconnectTab(first);
        p.onConnectStatus(second, STATUS_CONNECTION_ESTABLISHED, 0);
        s.disconnectTab(second);
        QCOMPARE(tree->topLevelItemCount(), 3);
        for (int i = 0; i < 3; ++i)
            QVERIFY2(tree->topLevelItem(i)->text(1) == "Server", qPrintable(tree->topLevelItem(i)->text(3)));
    }
    void aChannelMovedOutIsNotUnderAnything()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        EventLogWindow::open();
        const std::unique_ptr<QWidget> w(FakeServer::window("doa_event_log"));
        Plugin& p = Plugin::instance();
        p.onChannelMoved(tab, 20, 0, 5, "Ali");
        p.onChannelMoved(tab, 20, 0, 0, QString());
        p.onChannelMoved(tab, 20, 10, 5, "Ali");
        QStringList rows;
        for (int i = 0; i < 3; ++i)
            rows << w->findChild<QTreeWidget*>("events")->topLevelItem(i)->text(3);
        QCOMPARE(rows, (QStringList{"Channel Room moved to the top level by Ali", "Channel Room moved to the top level", "Channel Room moved under Lobby by Ali"}));
    }
    void whatOnlyMySecondTabSeesIsLoggedToo()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 first = s.addTab(1, 10), second = s.addTab(2, 20);
        s.addClient(5, "Guest", 20);
        s.tabs[first].subscribed = {10};
        s.tabs[second].subscribed = {20};
        EventLogWindow::open();
        QWidget* w = FakeServer::window("doa_event_log");
        w->findChild<QCheckBox*>("type_Talk")->setChecked(true);
        const auto rows = [&] {
            QStringList out;
            auto* tree = w->findChild<QTreeWidget*>("events");
            for (int i = 0; i < tree->topLevelItemCount(); ++i)
                out << tree->topLevelItem(i)->text(3);
            tree->clear();
            return out;
        };
        Plugin& p = Plugin::instance();
        p.filterText(second, TextMessageTarget_CHANNEL, 5, "Guest", "uid-5", "hello");
        QCOMPARE(rows().size(), 1);
        p.onTalkStatus(second, STATUS_TALKING, false, 5);
        QCOMPARE(rows().size(), 1);
        p.onClientUpdated(second, 5, 0, QString());
        QCOMPARE(rows().size(), 1);
        p.onClientMove(s.enter(second, 5, 0, 20));
        QCOMPARE(rows().size(), 1);
        // both tabs in that channel: each of them gets the event, one of them logs it
        s.clients[1].channel = 20;
        s.tabs[first].subscribed = {10, 20};
        for (uint64 tab : {first, second}) {
            p.filterText(tab, TextMessageTarget_CHANNEL, 5, "Guest", "uid-5", "hello");
            p.onTalkStatus(tab, STATUS_TALKING, false, 5);
            p.onClientUpdated(tab, 5, 0, QString());
            p.onClientMove(s.enter(tab, 5, 10, 20));
        }
        QCOMPARE(rows().size(), 4);
        delete w;
    }

    void hiddenTalkRowsDoNotPushOthersOut()
    {
        Window win;
        QVERIFY(win.w);
        QVERIFY(!evlog::talkWanted());  // "Talk" is off: TeamSpeak's talk events are not even formatted
        win.w->findChild<QSpinBox*>("limit")->setValue(100);
        logEvent("Move", "A switched");
        for (int i = 0; i < 200; ++i)
            logEvent("Talk", QStringLiteral("B talks %1").arg(i));
        auto* talk = win.w->findChild<QCheckBox*>("type_Talk");
        talk->setChecked(true);
        QVERIFY(evlog::talkWanted());
        QCOMPARE(win.rows(), QStringList{"A switched"});
    }

    void pauseKeepsEventsForLater()
    {
        Window win;
        logEvent("Move", "first");
        auto* pause = win.w->findChild<QCheckBox*>("pause");
        pause->setChecked(true);
        logEvent("Move", "second");
        logEvent("Poke", "third");
        QCOMPARE(win.rows(), QStringList{"first"});  // the list stands still
        QVERIFY(pause->text().contains('2'));
        pause->setChecked(false);
        QCOMPARE(win.rows(), (QStringList{"first", "second", "third"}));
    }

    void talkRowsHeldWhilePausedGoWithTalk()
    {
        // recorded while paused, then Talk is switched off: they must not push the visible rows out on resume
        Window win;
        win.w->findChild<QSpinBox*>("limit")->setValue(100);
        logEvent("Move", "A switched");
        auto* talk = win.w->findChild<QCheckBox*>("type_Talk");
        auto* pause = win.w->findChild<QCheckBox*>("pause");
        talk->setChecked(true);
        pause->setChecked(true);
        for (int i = 0; i < 100; ++i)
            logEvent("Talk", QStringLiteral("B talks %1").arg(i));
        talk->setChecked(false);
        pause->setChecked(false);
        QCOMPARE(win.rows(), QStringList{"A switched"});
    }

    void filterMatchesTextAndServer()
    {
        Window win;
        logEvent("Move", QString::fromUtf8("İpek switched"));
        logEvent("Move", "Bob switched");
        auto* filter = win.w->findChild<QLineEdit*>("filter");
        filter->setText("ipek");
        QTRY_COMPARE(win.rows().size(), 1);
        QCOMPARE(win.rows().first(), QString::fromUtf8("İpek switched"));
        logEvent("Move", "Carl switched");  // new rows follow the filter too
        logEvent("Move", "ipek again");
        QCOMPARE(win.rows(), (QStringList{QString::fromUtf8("İpek switched"), "ipek again"}));
        filter->setText("server");  // the server's name
        QTRY_COMPARE(win.rows().size(), 4);
    }
};
DOA_TEST(EventLogTests)
#include "test_event_log.moc"
