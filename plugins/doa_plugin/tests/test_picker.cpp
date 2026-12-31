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

#include "core/hub.h"
#include "core/plugin.h"
#include "ui/target_picker.h"

#include <QApplication>
#include <QCoreApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>

using namespace doa;

namespace {

class FakeSource : public IPickerSource {
  public:
    bool isConnected = true;
    QList<ClientInfo> list;
    QStringList notes;
    QSet<QString> trustedUids;

    bool connected(uint64) override { return isConnected; }
    anyID me(uint64) override { return 1; }
    QList<ChannelInfo> channels(uint64) override { return {{10, 0, "Lobby", false, true, 0}, {11, 0, "Game", false, false, 0}}; }
    int clientsCalls = 0;
    QList<ClientInfo> clients(uint64) override
    {
        ++clientsCalls;
        return list;
    }
    bool isTrusted(uint64, const ClientInfo& c) override { return trustedUids.contains(c.uid); }
    QSet<anyID> mine;  // my other tabs on this server
    int mineLookups = 0;
    std::function<bool(const ClientInfo&)> myClients(uint64) override
    {
        ++mineLookups;
        return [ids = mine](const ClientInfo& c) { return ids.contains(c.id); };
    }
    void subscribeAll(uint64, std::function<void()> done) override { done(); }
    QList<uint64> noteTabs;  // the tab each note was meant for
    void notify(uint64 sch, const QString& msg) override
    {
        notes << msg;
        noteTabs << sch;
    }
    bool isBusy = false;  // another mass action runs
    bool busy(uint64) override { return isBusy; }
};

ClientInfo client(anyID id, const QString& nick, uint64 channel, bool query = false)
{
    ClientInfo c;
    c.id = id;
    c.nickname = nick;
    c.uid = "U" + nick;
    c.channel = channel;
    c.isQuery = query;
    return c;
}

QTreeWidgetItem* rowOf(TargetPicker* p, const QString& nick)
{
    const auto rows = p->findChild<QTreeWidget*>("targets")->findItems(nick, Qt::MatchExactly | Qt::MatchRecursive);
    return rows.isEmpty() ? nullptr : rows.first();
}

PickerOptions pokeOptions()
{
    PickerOptions o;
    o.title = "Poke All Clients";
    o.actionButtonText = "Poke %1 Clients";
    o.everyone = true;
    o.messageField = true;
    o.messageMax = 100;
    return o;
}

}  // namespace

class PickerTests : public QObject {
    Q_OBJECT
  private slots:
    void notConnectedShowsMessage()
    {
        FakeSource src;
        src.isConnected = false;
        TargetPicker* p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p == nullptr);
        QCOMPARE(src.notes, QStringList{"Not connected to a server."});
    }

    void myOtherTabsAreNeverListed()
    {
        // a second tab of mine on the same server is me too: Ban All must never ban my own UID/IP
        FakeSource src;
        src.list = {client(1, "Me", 10), client(2, "A", 10), client(4, "Me2", 11)};
        src.mine = {4};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        QCOMPARE(p->selection().clients().size(), 1);
        QVERIFY(!p->selection().contains(4));
        p->close();
    }

    void meAndQueryClientsAreNeverListed()
    {
        FakeSource src;
        src.list = {client(1, "Me", 10), client(2, "A", 10), client(3, "Bot", 10, true)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        QCOMPARE(p->selection().clients().size(), 1);
        QVERIFY(p->selection().contains(2));
        p->close();
    }

    void leaverSkippedAtExecution()
    {
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 11)};
        PickerResult got;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [&](const PickerResult& r) { got = r; });
        QVERIFY(p);
        src.list = {client(2, "A", 10)};  // B left the server
        p->refresh();
        p->findChild<QPushButton*>("run")->click();
        QCOMPARE(got.targets, QList<anyID>{2});
    }

    void trustedStartUncheckedAndCountsAsExcluded()
    {
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 11)};
        src.trustedUids = {"UB"};
        PickerResult got;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [&](const PickerResult& r) { got = r; });
        QVERIFY(p);
        p->findChild<QPushButton*>("run")->click();
        QCOMPARE(got.targets, QList<anyID>{2});
        QCOMPARE(got.excluded, 1);
    }

    void runDisabledWhenNoneSelected()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        QVERIFY(p->findChild<QPushButton*>("run")->isEnabled());
        p->findChild<QPushButton*>("selectNone")->click();
        QVERIFY(!p->findChild<QPushButton*>("run")->isEnabled());
        p->close();
    }

    void pokeCounterLimits100()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        auto* msg = p->findChild<QLineEdit*>("message");
        QVERIFY(msg);
        QCOMPARE(msg->maxLength(), 100);
        p->close();
    }

    void closingWhileConfirmOpenIsSafe()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        PickerOptions o = pokeOptions();
        o.confirmText = "%1 clients will be poked (%2 excluded). Are you sure?";
        bool accepted = false;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [&](const PickerResult&) { accepted = true; });
        QVERIFY(p);
        // While the confirmation is open the connection drops; afterwards the user would click Yes.
        QTimer::singleShot(100, [] {
            emit doa::Hub::instance().connectStatusChanged(5, STATUS_DISCONNECTED);
            QTimer::singleShot(50, [] {
                for (QWidget* w : QApplication::topLevelWidgets())
                    if (w->objectName() == "doa_confirm" && w->isVisible())
                        if (auto* yes = w->findChild<QPushButton*>("yes"))
                            yes->click();
            });
        });
        p->findChild<QPushButton*>("run")->click();  // blocks in the confirmation
        QTRY_VERIFY(p.isNull());
        QVERIFY(!accepted);
    }

    void trustingFromPickerUnticks()
    {
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        QVERIFY(p->selection().isChecked(3));
        src.trustedUids = {"UB"};  // B was added to the Trusted List (picker context menu)
        p->refresh();
        QVERIFY(!p->selection().isChecked(3));
        p->close();
    }

    void resultCarriesUidsForStaleCheck()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        PickerResult got;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [&](const PickerResult& r) { got = r; });
        p->findChild<QPushButton*>("run")->click();
        QCOMPARE(got.uids.value(2), QString("UA"));
    }

    void enterRunsWhenEnabled()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        PickerOptions o = pokeOptions();
        o.enterRuns = true;
        bool accepted = false;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [&](const PickerResult&) { accepted = true; });
        QVERIFY(p);
        QTest::keyClick(p.data(), Qt::Key_Return);
        QVERIFY(accepted);
    }

    void liveUpdatesAreDebounced()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        const int before = src.clientsCalls;
        for (int i = 0; i < 10; ++i)
            emit doa::Hub::instance().clientMoved(doa::ClientMoveEvent{doa::ClientMoveEvent::Move, 5, 2, 10, 11, 0, 0, {}, {}, {}});
        QCOMPARE(src.clientsCalls, before);  // never inside TeamSpeak's callback
        QTRY_VERIFY(src.clientsCalls > before);
        QTest::qWait(300);
        QCOMPARE(src.clientsCalls - before, 1);  // one refresh for all ten moves
        p->close();
    }

    // ---- details
    void busyQueueKeepsThePickerOpen()
    {
        // "Another action is still running": the typed poke text must not be lost
        FakeSource src;
        src.list = {client(2, "A", 10)};
        src.isBusy = true;
        bool accepted = false;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [&](const PickerResult&) { accepted = true; });
        QVERIFY(p);
        p->findChild<QLineEdit*>("message")->setText("hello");
        p->findChild<QPushButton*>("run")->click();
        QVERIFY(!accepted);
        QCoreApplication::processEvents();
        QVERIFY(p);
        QVERIFY(p->isVisible());
        QCOMPARE(p->findChild<QLineEdit*>("message")->text(), QString("hello"));
        QVERIFY(!src.notes.isEmpty());
        QVERIFY(src.notes.last().contains("still running"));
        QCOMPARE(src.noteTabs.last(), uint64(5));
        src.isBusy = false;  // the other action finished: Run works now
        p->findChild<QPushButton*>("run")->click();
        QVERIFY(accepted);
    }

    void disconnectNoteGoesToThePickersTab()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        emit doa::Hub::instance().connectStatusChanged(5, STATUS_DISCONNECTED);
        QTRY_VERIFY(p.isNull());
        QVERIFY(src.notes.last().startsWith("Disconnected"));
        QCOMPARE(src.noteTabs.last(), uint64(5));
    }

    void liveUpdatesKeepComingOnABusyServer()
    {
        // moves every 100 ms: a debounce would never refresh; the list must still follow
        FakeSource src;
        src.list = {client(2, "A", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        const int before = src.clientsCalls;
        for (int i = 0; i < 12; ++i) {
            emit doa::Hub::instance().clientMoved(doa::ClientMoveEvent{doa::ClientMoveEvent::Move, 5, 2, 10, 11, 0, 0, {}, {}, {}});
            QTest::qWait(100);
        }
        QVERIFY2(src.clientsCalls - before >= 3, qPrintable(QString::number(src.clientsCalls - before)));
        p->close();
    }

    void selectAllAndNoneOnlyTouchSearchedRows()
    {
        FakeSource src;
        src.list = {client(2, "Ali", 10), client(3, "Bob", 10), client(4, "Alp", 11)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        p->findChild<QPushButton*>("selectNone")->click();
        p->findChild<QLineEdit*>("search")->setText("al");
        p->findChild<QPushButton*>("selectAll")->click();
        QVERIFY(p->selection().isChecked(2));
        QVERIFY(p->selection().isChecked(4));
        QVERIFY(!p->selection().isChecked(3));  // not shown: not ticked
        p->findChild<QLineEdit*>("search")->setText("bob");
        p->findChild<QPushButton*>("selectAll")->click();
        p->findChild<QLineEdit*>("search")->setText("alp");
        p->findChild<QPushButton*>("selectNone")->click();
        QVERIFY(p->selection().isChecked(2));
        QVERIFY(p->selection().isChecked(3));
        QVERIFY(!p->selection().isChecked(4));
        p->close();
    }

    void selectNoneUnticksEveryRowTheSearchShows()
    {
        // the search matches Turkish İ/ı; Select None must untick exactly the rows it shows (else they get banned)
        FakeSource src;
        src.list = {client(2, "Ali", 10), client(3, QString::fromUtf8("ALİ"), 10), client(4, QString::fromUtf8("alı"), 10), client(5, "Bob", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        p->findChild<QLineEdit*>("search")->setText("ali");
        const auto* tree = p->findChild<QTreeWidget*>("targets");
        QCOMPARE(tree->topLevelItem(0)->childCount(), 3);
        p->findChild<QPushButton*>("selectNone")->click();
        QCOMPARE(p->selection().checkedIds(), QList<anyID>{5});
        p->findChild<QPushButton*>("selectAll")->click();
        QCOMPARE(p->selection().checkedCount(), 4);
        p->close();
    }

    void newcomerAfterSelectNoneIsNoTarget()
    {
        FakeSource src;
        src.list = {client(2, "Spammer", 10), client(3, "B", 10)};
        PickerResult got;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [&](const PickerResult& r) { got = r; });
        QVERIFY(p);
        p->findChild<QPushButton*>("selectNone")->click();
        rowOf(p, "Spammer")->setCheckState(0, Qt::Checked);
        src.list << client(4, "Passer-by", 10);  // walks in right before Run
        p->findChild<QPushButton*>("run")->click();
        QCOMPARE(got.targets, QList<anyID>{2});
    }

    void rowsFollowTheButtonsAfterATickByHand()
    {
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        rowOf(p, "A")->setCheckState(0, Qt::Unchecked);
        QVERIFY(!p->selection().isChecked(2));
        p->findChild<QPushButton*>("selectAll")->click();
        QVERIFY(p->selection().isChecked(2));
        QCOMPARE(rowOf(p, "A")->checkState(0), Qt::Checked);  // what is shown is what is done
        p->findChild<QPushButton*>("selectNone")->click();
        rowOf(p, "A")->setCheckState(0, Qt::Checked);
        p->findChild<QPushButton*>("selectNone")->click();
        QCOMPARE(rowOf(p, "A")->checkState(0), Qt::Unchecked);
        p->close();
    }

    void enterOnAButtonPressesIt()
    {
        // Tab to Cancel, Enter: must close the window, not move everybody
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 10)};
        PickerOptions o;
        o.title = "Move";
        o.actionButtonText = "Move %1 Clients";
        o.enterRuns = true;
        bool accepted = false;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [&](const PickerResult&) { accepted = true; });
        QVERIFY(p);
        auto* none = p->findChild<QPushButton*>("selectNone");
        none->setFocus();
        QTest::keyClick(none, Qt::Key_Return);
        QVERIFY(!accepted);
        QCOMPARE(p->selection().checkedCount(), 0);
        p->findChild<QPushButton*>("selectAll")->click();
        auto* cancel = p->findChild<QPushButton*>("cancel");
        cancel->setFocus();
        QTest::keyClick(cancel, Qt::Key_Return);
        QVERIFY(!accepted);
        QTRY_VERIFY(!p);
    }

    void renamedClientIsFoundWhileThePickerIsOpen()
    {
        FakeSource src;
        src.list = {client(2, "Guest", 10)};
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        src.list[0].nickname = "Spammer";
        Plugin::instance().onClientUpdated(6, 2, 0, QString());  // (another server's tab)
        QTest::qWait(250);
        QVERIFY(rowOf(p, "Guest"));
        Plugin::instance().onClientUpdated(5, 2, 0, QString());
        QTRY_VERIFY(rowOf(p, "Spammer"));
        p->close();
    }

    void enterInTheSearchFieldRunsNothing()
    {
        // Enter after typing a search must not move every ticked client, also the ones the search hides
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 10)};
        PickerOptions o;
        o.title = "Move";
        o.actionButtonText = "Move %1 Clients";
        o.enterRuns = true;
        bool accepted = false;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [&](const PickerResult&) { accepted = true; });
        QVERIFY(p);
        auto* search = p->findChild<QLineEdit*>("search");
        QTRY_VERIFY(p->focusWidget());
        QVERIFY(p->focusWidget() != search);  // Enter right after opening runs the move
        search->setFocus();
        QTest::keyClicks(search, "a");
        QTest::keyClick(search, Qt::Key_Return);
        QTest::keyClick(search, Qt::Key_Enter);
        QVERIFY(!accepted);
        QVERIFY(p && p->isVisible());
        p->findChild<QTreeWidget*>("targets")->setFocus();
        QTest::keyClick(p->findChild<QTreeWidget*>("targets"), Qt::Key_Return);
        QVERIFY(accepted);
    }

    void serverNamesAreNeverMarkup()
    {
        FakeSource src;
        src.list = {client(2, "A", 10)};
        PickerOptions o = pokeOptions();
        o.description = "Message everyone in \"<b>x\".";
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [](const PickerResult&) {});
        QVERIFY(p);
        bool found = false;
        for (QLabel* l : p->findChildren<QLabel*>())
            if (l->text() == o.description) {
                found = true;
                QCOMPARE(l->textFormat(), Qt::PlainText);
            }
        QVERIFY(found);
        p->close();
    }

    void myTabsAreLookedUpOncePerRefresh()
    {
        FakeSource src;
        for (anyID id = 2; id < 40; ++id)
            src.list << client(id, QString("C%1").arg(id), 10);
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, pokeOptions(), [](const PickerResult&) {});
        QVERIFY(p);
        const int before = src.mineLookups;
        p->refresh();
        QCOMPARE(src.mineLookups - before, 1);
        p->close();
    }

    void channelFilterRestrictsTargets()
    {
        FakeSource src;
        src.list = {client(2, "A", 10), client(3, "B", 11)};
        PickerOptions o = pokeOptions();
        o.everyone = false;
        o.filter = [](const ClientInfo& c) { return c.channel == 11; };
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [](const PickerResult&) {});
        QVERIFY(p);
        QCOMPARE(p->selection().clients().size(), 1);
        QVERIFY(p->selection().contains(3));
        p->close();
    }
};
DOA_TEST(PickerTests)

#include "test_picker.moc"
