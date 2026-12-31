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
#include "core/recent_clients.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "ui/ban_manager_window.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>

using namespace doa;

namespace {
// a well-formed myTeamSpeak ID (the base64 text of 32 bytes): the Add dialog refuses anything else
const char* const kMytsid = "AgMEBQYHCAkKCwwNDg8QERITFBUWFxgZGhscHR4fICE=";
// TeamSpeak faked for the Ban List Manager: one connected tab (1); requests are recorded.
int g_rc = 0;
QByteArray g_server = "Server";  // UID and name of the server the tab is connected to
QList<QByteArray> g_listRcs, g_delRcs, g_addRcs;
QList<BanEntry> g_added;
unsigned g_delError = ERROR_ok;

char* heapCopy(const QByteArray& b)
{
    char* p = static_cast<char*>(std::malloc(static_cast<size_t>(b.size()) + 1));
    std::memcpy(p, b.constData(), static_cast<size_t>(b.size()) + 1);
    return p;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
void fakeReturnCode(const char*, char* out, size_t max) { strncpy_s(out, max, ("rc" + QByteArray::number(++g_rc)).constData(), _TRUNCATE); }
unsigned fakeStatus(uint64, int* status)
{
    *status = STATUS_CONNECTION_ESTABLISHED;
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t, char** out)
{
    *out = heapCopy(g_server);
    return ERROR_ok;
}
unsigned fakeBanList(uint64, uint64, unsigned, const char* rc)
{
    g_listRcs << QByteArray(rc);
    return ERROR_ok;
}
QList<QByteArray> g_delAllRcs;
unsigned fakeBanDelAll(uint64, const char* rc)
{
    g_delAllRcs << QByteArray(rc);
    return ERROR_ok;
}
QList<uint64> g_delIds;
unsigned fakeBanDel(uint64, uint64 id, const char* rc)
{
    if (g_delError == ERROR_ok) {
        g_delRcs << QByteArray(rc);
        g_delIds << id;
    }
    return g_delError;
}
unsigned fakeBanAdd(uint64, const char* ip, const char* name, const char* uid, const char* mytsid, uint64 secs, const char* reason, const char* rc)
{
    BanEntry b;
    b.ip = QString::fromUtf8(ip);
    b.name = QString::fromUtf8(name);
    b.uid = QString::fromUtf8(uid);
    b.mytsid = QString::fromUtf8(mytsid);
    b.duration = secs;
    b.reason = QString::fromUtf8(reason);
    g_added << b;
    g_addRcs << QByteArray(rc);
    return ERROR_ok;
}

struct FakeTs3 {
    FakeTs3()
    {
        g_rc = 0;
        g_server = "Server";
        g_listRcs.clear();
        g_delRcs.clear();
        g_delIds.clear();
        g_delAllRcs.clear();
        g_addRcs.clear();
        g_added.clear();
        g_delError = ERROR_ok;
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.createReturnCode = fakeReturnCode;
        f.getConnectionStatus = fakeStatus;
        f.getServerVariableAsString = fakeServerString;
        f.requestBanList = fakeBanList;
        f.bandel = fakeBanDel;
        f.bandelall = fakeBanDelAll;
        f.banadd = fakeBanAdd;
        Plugin::instance().setFunctions(f);
    }
    ~FakeTs3()
    {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName() == QLatin1String("doa_ban_manager"))
                delete w;
        Plugin::instance().state().onConnectStatus(1, STATUS_DISCONNECTED);  // no ban list request stays open
        Plugin::instance().setFunctions(TS3Functions{});
    }
};

BanEntry ban(uint64 id, const QString& name)
{
    BanEntry b;
    b.id = id;
    b.name = name;
    b.created = 1000;
    return b;
}

QWidget* window()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String("doa_ban_manager"))
            return w;
    return nullptr;
}

QString status() { return window()->findChild<QLabel*>("status")->text(); }

// The server sends the list asked for last.
void answerList(const QList<BanEntry>& bans)
{
    ServerState& st = Plugin::instance().state();
    for (const BanEntry& b : bans)
        st.onBan(1, b);
    st.onServerError({1, bans.isEmpty() ? unsigned(ERROR_database_empty_result) : unsigned(ERROR_ok), "ok", QString::fromUtf8(g_listRcs.last()), {}, 0});
}

// Some rows arrive, then the server refuses the rest.
void answerListPartly(const QList<BanEntry>& bans)
{
    ServerState& st = Plugin::instance().state();
    for (const BanEntry& b : bans)
        st.onBan(1, b);
    st.onServerError({1, ERROR_client_is_flooding, "client is flooding", QString::fromUtf8(g_listRcs.last()), {}, 0});
}

void answer(const QByteArray& rc, unsigned error = ERROR_ok) { emit Hub::instance().serverError({1, error, "ok", QString::fromUtf8(rc), {}, 0}); }

// Presses a button of a modal dialog once it is open (`fill` first).
void clickLater(const QString& dialog, const QString& button, std::function<void(QWidget*)> fill = {})
{
    QTimer::singleShot(50, [=] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName() == dialog && w->isVisible()) {
                if (fill)
                    fill(w);
                if (auto* b = w->findChild<QPushButton*>(button))
                    b->click();
            }
    });
}

// Types a path into the file dialog and accepts it.
void saveAsLater(const QString& path)
{
    QTimer::singleShot(100, [path] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* d = qobject_cast<QFileDialog*>(w); d && d->isVisible()) {
                if (auto* name = d->findChild<QLineEdit*>("fileNameEdit"))
                    name->setText(path);
                // never anywhere else than in the test's own folder
                QMetaObject::invokeMethod(d, d->selectedFiles().value(0) == path ? "accept" : "reject");
            }
    });
}

QStringList exportedNames(const QString& path)
{
    QStringList out;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly))
        for (const QJsonValue& v : QJsonDocument::fromJson(f.readAll()).array())
            out << v.toObject().value("name").toString();
    return out;
}

void select(uint64 id)
{
    auto* tree = window()->findChild<QTreeWidget*>("bans");
    for (int i = 0; i < tree->topLevelItemCount(); ++i)
        tree->topLevelItem(i)->setSelected(tree->topLevelItem(i)->text(0) == QString::number(id));
}
}  // namespace

class BanManagerTests : public QObject {
    Q_OBJECT
  private slots:
    void cleanup() { setLanguage("en"); }  // also after a test that failed

    void localSendErrorIsShown()
    {
        // the delete could not be sent: the window says why instead of "Working…" for ever
        FakeTs3 fake;
        BanManagerWindow::open(1);
        QVERIFY(window());
        answerList({ban(5, "a")});
        select(5);
        g_delError = ERROR_not_connected;
        clickLater("doa_question", "yes");
        window()->findChild<QPushButton*>("remove")->click();
        QCOMPARE(g_listRcs.size(), 2);  // reloaded at once: nothing is waiting for an answer
        answerList({ban(5, "a")});
        QVERIFY2(status().contains("Could not remove ban #5"), qPrintable(status()));
    }

    void copiedBansCarryNoDirectionMarks()
    {
        // "never" and "permanent" have invisible marks in Arabic: they have no place in a pasted table
        FakeTs3 fake;
        setLanguage("ar");
        BanManagerWindow::open(1);
        answerList({ban(5, "a")});
        select(5);
        window()->findChild<QPushButton*>("copy")->click();
        const QString copied = QApplication::clipboard()->text();
        setLanguage("en");
        QVERIFY2(copied.startsWith("5\t"), qPrintable(copied));
        QCOMPARE(withoutDirectionMarks(copied), copied);
    }

    void copiedCellsStayCells()
    {
        // a table for a spreadsheet: a name chosen by the banned person must not add columns, rows or a formula
        FakeTs3 fake;
        BanManagerWindow::open(1);
        BanEntry b = ban(5, "x\ty\nz");
        b.reason = "=HYPERLINK(\"http://x\")";
        BanEntry quoted = ban(6, "\"=1+1\"");  // a cell in quotes: they would be taken away, and the rest is a formula
        answerList({b, quoted});
        select(6);
        window()->findChild<QPushButton*>("copy")->click();
        QVERIFY2(QApplication::clipboard()->text().split('\t').contains("'\"=1+1\""), qPrintable(QApplication::clipboard()->text()));
        window()->findChild<QTreeWidget*>()->clearSelection();
        select(5);
        window()->findChild<QPushButton*>("copy")->click();
        const QString copied = QApplication::clipboard()->text();
        QCOMPARE(copied.count('\n'), 0);
        const QStringList cells = copied.split('\t');
        QVERIFY2(cells.contains("'=HYPERLINK(\"http://x\")"), qPrintable(copied));
        QVERIFY2(cells.contains("x y z"), qPrintable(copied));
    }

    void lastNicknameIsNoMarkup()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        BanEntry b = ban(5, "a");
        b.lastNickname = "<img src=//a.bc/x>";
        answerList({b});
        QStringList tips;
        for (int c = 0; c < window()->findChild<QTreeWidget*>()->columnCount(); ++c)
            tips << window()->findChild<QTreeWidget*>()->topLevelItem(0)->toolTip(c);
        const QString all = tips.join(QString());
        QVERIFY2(all.contains("a.bc") && !all.contains("<img"), qPrintable(all));
    }

    void cancelledAddKeepsTheRunningChange()
    {
        // a delete is waiting for the server; an Add is opened and cancelled: the delete's result is still shown
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "a"), ban(6, "b")});
        select(5);
        clickLater("doa_question", "yes");
        window()->findChild<QPushButton*>("remove")->click();
        QCOMPARE(g_delRcs.size(), 1);
        clickLater("doa_ban_add", "cancel");
        window()->findChild<QPushButton*>("add")->click();
        QVERIFY(g_added.isEmpty());
        answer(g_delRcs.last());
        QCOMPARE(g_listRcs.size(), 2);
        answerList({ban(6, "b")});
        QVERIFY2(status().startsWith("Deleted 1."), qPrintable(status()));
    }

    void addSendsMyTeamSpeakId()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({});
        clickLater("doa_ban_add", "ok", [](QWidget* d) { d->findChild<QLineEdit*>("mytsid")->setText(kMytsid); });
        window()->findChild<QPushButton*>("add")->click();
        QCOMPARE(g_added.size(), 1);
        QCOMPARE(g_added.first().mytsid, QString(kMytsid));
        QVERIFY(g_added.first().uid.isEmpty());
        answer(g_addRcs.last());
        answerList({});
        QVERIFY2(status().startsWith("Ban added."), qPrintable(status()));
    }

    void editKeepsTheTimeLeftOfAnOldTimedBan()
    {
        // a 7-day ban created 4 days ago, edited without touching the duration: 3 days are left (once, not twice)
        FakeTs3 fake;
        BanManagerWindow::open(1);
        const qint64 now = QDateTime::currentSecsSinceEpoch();
        BanEntry b = ban(9, "spammer");
        b.created = static_cast<uint64>(now - 4 * 86400);
        b.duration = 7 * 86400;
        BanEntry expired = ban(10, "old");
        expired.created = static_cast<uint64>(now - 2 * 86400);
        expired.duration = 86400;
        answerList({b, expired});
        select(9);
        clickLater("doa_ban_add", "ok", [](QWidget* d) { d->findChild<QLineEdit*>("reason")->setText("new reason"); });
        window()->findChild<QPushButton*>("edit")->click();
        QCOMPARE(g_added.size(), 1);
        QCOMPARE(g_added.first().reason, QString("new reason"));
        const qint64 sent = static_cast<qint64>(g_added.first().duration);
        QVERIFY2(qAbs(sent - 3 * 86400) <= 60, qPrintable(QString::number(sent)));
        answer(g_addRcs.last());  // accepted: the old ban goes
        QCOMPARE(g_delIds, QList<uint64>{9});
        answer(g_delRcs.last());
        answerList({b, expired});
        // an expired ban edited keeps one minute (never one second)
        select(10);
        clickLater("doa_ban_add", "ok");
        window()->findChild<QPushButton*>("edit")->click();
        QCOMPARE(g_added.size(), 2);
        QCOMPARE(g_added.last().duration, uint64(60));
    }

    void editCountsTheTimeLeftWhenItIsSaved()
    {
        // the Edit dialog stood open for 3 seconds: the ban must not get them on top
        FakeTs3 fake;
        BanManagerWindow::open(1);
        BanEntry b = ban(9, "spammer");
        b.created = static_cast<uint64>(QDateTime::currentSecsSinceEpoch() - 1000);
        b.duration = 5000;
        answerList({b});
        select(9);
        clickLater("doa_ban_add", "ok", [](QWidget*) { QThread::msleep(3000); });
        window()->findChild<QPushButton*>("edit")->click();
        QCOMPARE(g_added.size(), 1);
        const qint64 left = static_cast<qint64>(b.created + b.duration) - QDateTime::currentSecsSinceEpoch();
        const qint64 sent = static_cast<qint64>(g_added.first().duration);
        QVERIFY2(qAbs(sent - left) <= 2, qPrintable(QStringLiteral("%1, not %2").arg(sent).arg(left)));
    }

    void closingTheWindowStillFinishesAnEdit()
    {
        // an edit is "add the changed ban", then "remove the old one". The window is closed in between: the old ban must
        // still go (a ban made shorter would otherwise keep running as it was, and nobody would know)
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(9, "spammer")});
        select(9);
        clickLater("doa_ban_add", "ok", [](QWidget* d) { d->findChild<QComboBox*>("duration")->setCurrentIndex(0); });
        window()->findChild<QPushButton*>("edit")->click();
        QCOMPARE(g_added.size(), 1);
        window()->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!window() || !window()->isVisible());  // gone for the user
        answer(g_addRcs.last());
        QCOMPARE(g_delIds, QList<uint64>{9});
        answer(g_delRcs.last());
        QTRY_VERIFY(!window());  // and now really
    }

    void reopenedWhileAnEditFinishes()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(9, "spammer")});
        select(9);
        clickLater("doa_ban_add", "ok");
        window()->findChild<QPushButton*>("edit")->click();
        window()->close();
        BanManagerWindow::open(1);
        QVERIFY(window() && window()->isVisible());
        answer(g_addRcs.last());
        answer(g_delRcs.last());
        QTest::qWait(30);
        QVERIFY(window() && window()->isVisible());  // the user wants to see it again
        answerList({ban(10, "spammer")});
        QVERIFY2(status().startsWith("Ban changed."), qPrintable(status()));
    }

    void anotherServerOnTheTabGetsNoChange()
    {
        // the tab reconnected to another server while the dialog was open: ban #5 there is somebody else
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "a"), ban(6, "b")});
        const auto elsewhere = [](QWidget*) {
            g_server = "Other";
            Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);  // (drops the cached server)
        };
        select(5);
        clickLater("doa_question", "yes", elsewhere);
        window()->findChild<QPushButton*>("remove")->click();
        QVERIFY(g_delIds.isEmpty());
        clickLater("doa_ban_add", "ok");
        select(5);
        window()->findChild<QPushButton*>("edit")->click();
        QVERIFY(g_added.isEmpty());
        // several at once go through the mass-action queue: the same
        auto* tree = window()->findChild<QTreeWidget*>("bans");
        tree->selectAll();
        clickLater("doa_question", "yes");
        window()->findChild<QPushButton*>("remove")->click();
        QTest::qWait(30);
        QVERIFY(g_delIds.isEmpty());
    }

    void namesInTheListAreNoMarkup()
    {
        // Qt shows a tooltip with a tag as HTML; a picture in it would be loaded from wherever the name says
        FakeTs3 fake;
        BanManagerWindow::open(1);
        BanEntry b = ban(5, "a");
        b.lastNickname = "<img src=//x/y>";
        answerList({b});
        const QString tip = window()->findChild<QTreeWidget*>("bans")->topLevelItem(0)->toolTip(2);
        QVERIFY2(tip.contains("Last nickname") && !tip.contains("<img"), qPrintable(tip));
        QCOMPARE(window()->findChild<QLabel*>("status")->textFormat(), Qt::PlainText);  // ("Could not ban <img…>: …")
    }

    void sortedRowsStillSelectTheirBan()
    {
        // rows carry their ban's index: after sorting by name the selected row is still the right ban
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "zeta"), ban(6, "alpha"), ban(7, "mid")});
        auto* tree = window()->findChild<QTreeWidget*>("bans");
        tree->sortByColumn(2, Qt::AscendingOrder);
        QCOMPARE(tree->topLevelItem(0)->text(2), QString("alpha"));
        tree->topLevelItem(0)->setSelected(true);
        clickLater("doa_question", "yes");
        window()->findChild<QPushButton*>("remove")->click();
        QCOMPARE(g_delIds, QList<uint64>{6});
        answer(g_delRcs.last());
        // the reload keeps the user's sort column
        answerList({ban(5, "zeta"), ban(7, "mid")});
        QCOMPARE(tree->topLevelItem(0)->text(2), QString("mid"));
    }

    void resultIsShownAlsoWhenTheListIsIncomplete()
    {
        // the ban was refused and the reload fails too: both are said
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "a")});
        clickLater("doa_ban_add", "ok", [](QWidget* d) { d->findChild<QLineEdit*>("name")->setText("Spammer"); });
        window()->findChild<QPushButton*>("add")->click();
        answer(g_addRcs.last(), ERROR_parameter_invalid);
        answerListPartly({ban(5, "a")});
        QVERIFY2(status().contains("Could not ban Spammer"), qPrintable(status()));
        QVERIFY2(status().contains("did not load completely"), qPrintable(status()));
    }

    void leftColumnSortsByTime()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        const qint64 now = QDateTime::currentSecsSinceEpoch();
        const auto timed = [now](uint64 id, const QString& name, qint64 left) {
            BanEntry b = ban(id, name);
            b.created = static_cast<uint64>(now - 100000);
            b.duration = static_cast<uint64>(100000 + left);
            return b;
        };
        answerList({timed(1, "10 days", 864000), ban(2, "permanent"), timed(3, "45 minutes", 2703), timed(4, "1 hour", 3900), timed(5, "expired", -500)});
        auto* tree = window()->findChild<QTreeWidget*>("bans");
        tree->sortByColumn(9, Qt::AscendingOrder);
        QStringList names;
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            names << tree->topLevelItem(i)->text(2);
        QCOMPARE(names, (QStringList{"expired", "45 minutes", "1 hour", "10 days", "permanent"}));
    }

    void banFromHistoryHoldsForTheIdentityAndTheAddress()
    {
        // one rule with both only holds when both match: a new address (or a new identity) would get in
        FakeTs3 fake;
        RecentClient c;
        c.nickname = "spammer";
        c.uid = "U1=";
        c.ip = "10.0.0.7";
        c.leftAt = QDateTime::currentDateTime();
        RecentClients::instance().add("Server", c);
        BanManagerWindow::open(1);
        answerList({});
        clickLater("doa_ban_history", "ban", [](QWidget* w) {
            auto* tree = w->findChild<QTreeWidget*>("recent");
            tree->setCurrentItem(tree->topLevelItem(0));
            clickLater("doa_ban_add", "ok");
        });
        window()->findChild<QPushButton*>("history")->click();
        QCOMPARE(g_added.size(), 2);
        QCOMPARE(g_added.at(0).uid, QString("U1="));
        QCOMPARE(g_added.at(0).ip, QString());
        QCOMPARE(g_added.at(1).uid, QString());
        QCOMPARE(g_added.at(1).ip, QString("10\\.0\\.0\\.7"));
        QCOMPARE(g_added.at(1).duration, g_added.at(0).duration);
        QCOMPARE(g_added.at(1).reason, g_added.at(0).reason);
    }

    void refreshKeepsTheSelectionAndThePlace()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        QList<BanEntry> many;
        for (int i = 1; i <= 300; ++i)
            many << ban(static_cast<uint64>(i), QString::number(i));
        answerList(many);
        auto* tree = window()->findChild<QTreeWidget*>("bans");
        tree->sortByColumn(0, Qt::AscendingOrder);
        select(200);
        tree->scrollToItem(tree->selectedItems().first());
        const int place = tree->verticalScrollBar()->value();
        QVERIFY(place > 0);
        window()->findChild<QPushButton*>("refresh")->click();
        answerList(many);
        QCOMPARE(tree->selectedItems().size(), 1);
        QCOMPARE(tree->selectedItems().first()->text(0), QString("200"));
        QCOMPARE(tree->verticalScrollBar()->value(), place);
    }

    void nothingIsExportedOrImportedBeforeTheListIsThere()
    {
        FakeTs3 fake;
        QTemporaryDir dir;
        BanManagerWindow::open(1);
        const QString path = dir.filePath("bans.json");
        bool asked = false;
        for (const char* button : {"exportBans", "importBans"}) {
            QTimer::singleShot(100, [&asked] {
                for (QWidget* w : QApplication::topLevelWidgets())
                    if (auto* d = qobject_cast<QFileDialog*>(w); d && d->isVisible()) {
                        asked = true;
                        d->reject();
                    }
            });
            window()->findChild<QPushButton*>(button)->click();
            QTest::qWait(150);
            QVERIFY2(!asked, button);
            QVERIFY2(status().contains("Loading"), qPrintable(status()));
        }
    }

    void deleteAllNeedsTheTypedWordAndTheSameServer()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "a"), ban(6, "b")});
        auto* button = window()->findChild<QPushButton*>("removeAll");
        QString question;
        bool okIsOn = true;
        clickLater("doa_confirm_typed", "cancel", [&](QWidget* d) {
            question = d->findChild<QLabel*>()->text();
            d->findChild<QLineEdit*>("word")->setText("delete");  // not the word asked for: OK stays off
            okIsOn = d->findChild<QPushButton*>("ok")->isEnabled();
        });
        button->click();
        QVERIFY(!okIsOn);
        QVERIFY(g_delAllRcs.isEmpty());
        QVERIFY2(question.contains("2") && question.contains("Server"), qPrintable(question));
        // the tab is on another server by the time the word is typed
        clickLater("doa_confirm_typed", "ok", [](QWidget* d) {
            d->findChild<QLineEdit*>("word")->setText("DELETE");
            g_server = "Elsewhere";
            Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);
        });
        button->click();
        QVERIFY(g_delAllRcs.isEmpty());
        QVERIFY(window());
        g_server = "Server";
        Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);
        answerList({ban(5, "a"), ban(6, "b")});
        clickLater("doa_confirm_typed", "ok", [](QWidget* d) { d->findChild<QLineEdit*>("word")->setText("DELETE"); });
        button->click();
        QCOMPARE(g_delAllRcs.size(), 1);
        QVERIFY(g_delIds.isEmpty());
        answer(g_delAllRcs.last());
        answerList({});
        QVERIFY2(status().contains("All bans deleted."), qPrintable(status()));
    }

    void exportCoversWhatTheSearchShows()
    {
        FakeTs3 fake;
        QTemporaryDir dir;
        BanManagerWindow::open(1);
        answerList({ban(5, "alpha one"), ban(6, "beta"), ban(7, "ALPHA two")});
        window()->findChild<QLineEdit*>("search")->setText("alpha");  // exported right away: the search counts already
        const QString path = dir.filePath("shown.json");
        saveAsLater(path);
        window()->findChild<QPushButton*>("exportBans")->click();
        QStringList names = exportedNames(path);
        names.sort();
        QCOMPARE(names, (QStringList{"ALPHA two", "alpha one"}));
        QVERIFY2(status().startsWith("Exported 2 ban(s)"), qPrintable(status()));
        // a selected ban: only that one
        select(6);
        window()->findChild<QLineEdit*>("search")->clear();
        const QString one = dir.filePath("one.json");
        saveAsLater(one);
        window()->findChild<QPushButton*>("exportBans")->click();
        QCOMPARE(exportedNames(one), QStringList{"beta"});
    }

    void exportOfAnIncompleteListAsksFirst()
    {
        FakeTs3 fake;
        QTemporaryDir dir;
        BanManagerWindow::open(1);
        answerListPartly({ban(5, "a")});
        const QString path = dir.filePath("part.json");
        clickLater("doa_question", "no");
        saveAsLater(path);  // (no save dialog may open)
        window()->findChild<QPushButton*>("exportBans")->click();
        QTest::qWait(150);
        QVERIFY(!QFile::exists(path));
        clickLater("doa_question", "yes");
        QTimer::singleShot(150, [path] { saveAsLater(path); });
        window()->findChild<QPushButton*>("exportBans")->click();
        QCOMPARE(exportedNames(path), QStringList{"a"});
    }

    void openingItAgainReloadsTheList()
    {
        FakeTs3 fake;
        BanManagerWindow::open(1);
        answerList({ban(5, "a")});
        QCOMPARE(g_listRcs.size(), 1);
        BanManagerWindow::open(1);
        QCOMPARE(g_listRcs.size(), 2);
        answerList({ban(5, "a"), ban(6, "b")});
        QCOMPARE(window()->findChild<QTreeWidget*>("bans")->topLevelItemCount(), 2);
        // not while a change waits for the server: its own reload follows, and "Working…" stays until then
        select(6);
        clickLater("doa_question", "yes");
        window()->findChild<QPushButton*>("remove")->click();
        BanManagerWindow::open(1);
        QCOMPARE(g_listRcs.size(), 2);
        QCOMPARE(status(), QString::fromUtf8("Working…"));
        answer(g_delRcs.last());
        QCOMPARE(g_listRcs.size(), 3);
    }
};
DOA_TEST(BanManagerTests)
#include "test_ban_manager.moc"
