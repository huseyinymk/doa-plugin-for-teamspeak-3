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
// The testkit against a fake TeamSpeak: commands go in through cmd.txt and answers come back through out.log, as in a
// real end-to-end session.
#include "fake_teamspeak.h"

#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <thread>
#include <windows.h>

namespace {
// closes what a failed test left open, so it fails instead of hanging in a dialog's event loop
class Watchdog : public QObject {
  public:
    explicit Watchdog(int ms = 15000)
    {
        QTimer::singleShot(ms, this, [] {
            while (QWidget* m = QApplication::activeModalWidget()) {
                qWarning("watchdog: closing %s", qPrintable(m->objectName()));
                m->hide();
            }
        });
    }
};
}  // namespace

class TestDriver : public QObject {
    Q_OBJECT

    QScopedPointer<QTemporaryDir> tmp_;
    QScopedPointer<Fake> fake_;
    int serial_ = 0;

    QString kit(const QString& file) const { return tmp_->filePath(QStringLiteral("doa-testkit/") + file); }
    QStringList log() const
    {
        QFile f(kit(QStringLiteral("out.log")));
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).remove('\r').split('\n', Qt::SkipEmptyParts) : QStringList();
    }
    QStringList events() const
    {
        QStringList out;
        for (const QString& l : log())
            if (l.section(' ', 1, 1) == QLatin1String("EVENT"))
                out << l.section(' ', 2);
        return out;
    }
    // writes the commands in one go (one poll reads them all); their ids
    QStringList send(const QStringList& commands)
    {
        QStringList ids;
        QByteArray data;
        for (const QString& c : commands) {
            ids << QStringLiteral("t%1").arg(++serial_);
            data += (ids.last() + ' ' + c + '\n').toUtf8();
        }
        QFile f(kit(QStringLiteral("cmd.txt")));
        if (!f.open(QIODevice::Append) || f.write(data) != data.size())
            qWarning("cmd.txt not written: %s", qPrintable(f.errorString()));
        return ids;
    }
    static bool isAnswer(const QString& l, const QString& id)
    {
        const QString what = l.section(' ', 1, 1);
        return (what == QLatin1String("OK") || what == QLatin1String("FAIL")) && l.section(' ', 2, 2) == id;
    }
    // "OK <payload>" / "FAIL <why>" of that command; empty: no answer in time
    QString answer(const QString& id, int ms = 5000)
    {
        // counted in turns of the event loop, not by the clock: a busy machine may stall the process for seconds
        for (int waited = 0; waited <= ms; waited += 20) {
            for (const QString& l : log())
                if (isAnswer(l, id))
                    return (l.section(' ', 1, 1) + ' ' + l.section(' ', 3)).trimmed();
            QTest::qWait(20);
        }
        QFile sent(kit(QStringLiteral("cmd.txt")));
        sent.open(QIODevice::ReadOnly);
        qWarning("no answer to %s in %d ms\ncmd.txt: %s\nout.log:\n%s", qPrintable(id), ms, sent.readAll().constData(), qPrintable(log().join('\n')));
        return {};
    }
    QString cmd(const QString& command, int ms = 5000) { return answer(send({command}).first(), ms); }
    int answers(const QString& id) const
    {
        const QStringList all = log();
        return static_cast<int>(std::count_if(all.begin(), all.end(), [&id](const QString& l) { return isAnswer(l, id); }));
    }
    static bool isForeign(uint64 sch) { return qApp->property("doa_foreign_tabs").toList().contains(QVariant::fromValue<qulonglong>(sch)); }

#define UP(n) QVERIFY(cmd(QStringLiteral("up " #n)).startsWith(QLatin1String("OK")))
#define VERIFY_FAIL(answered, text) \
    do { \
        const QString a_ = (answered); \
        QVERIFY2(a_.startsWith(QLatin1String("FAIL")) && a_.contains(QLatin1String(text)), qPrintable(QStringLiteral("answer: ") + a_)); \
    } while (false)

  private slots:
    void init()
    {
        tmp_.reset(new QTemporaryDir);
        fake_.reset(new Fake(tmp_->path()));
        QVERIFY(QTest::qWaitForWindowExposed(&fake_->win));
        ts3plugin_setFunctionPointers(Fake::functions());
        ts3plugin_registerPluginID("tk7");
        QCOMPARE(ts3plugin_init(), 0);
    }
    void cleanup()
    {
        fake_->holdDisconnect = false;
        const QList<uint64> open = fake_->status.keys();
        for (uint64 sch : open)
            if (fake_->status.value(sch) != STATUS_DISCONNECTED)
                fake_->lost(sch);
        cmd(QStringLiteral("down"), 12000);
        ts3plugin_shutdown();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        fake_.reset();
    }

    // ---- tabs whose connection is gone
    void downClosesTabsOfLostConnections()
    {
        const uint64 user = fake_->schOf(QStringLiteral("real server"));
        UP(2);
        QCOMPARE(fake_->tabs->count(), 4);
        fake_->lost(fake_->schOf(QStringLiteral("Bot2")));
        fake_->lost(fake_->schOf(QStringLiteral("DOA-Tester")));
        QVERIFY(cmd(QStringLiteral("down")).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(fake_->tabs->count(), 1);
        QCOMPARE(fake_->indexOf(user), 0);
    }
    void upClosesTheDeadTabFirst()
    {
        UP(2);
        const uint64 dead = fake_->schOf(QStringLiteral("Bot1"));
        fake_->lost(dead);
        UP(2);
        QCOMPARE(fake_->indexOf(dead), -1);
        QCOMPARE(fake_->tabs->count(), 4);
        QVERIFY(fake_->schOf(QStringLiteral("Bot1")) > dead);
    }
    void aReconnectedBotIsStillABot()
    {
        UP(1);
        const uint64 bot = fake_->schOf(QStringLiteral("Bot1"));
        fake_->lost(bot);
        QVERIFY(isForeign(bot));  // DOA must never take it for one of my tabs
        fake_->setStatus(bot, STATUS_CONNECTING);
        fake_->established(bot);
        QVERIFY(isForeign(bot));
        UP(1);
        QCOMPARE(fake_->tabs->count(), 3);  // no second Bot1
        QCOMPARE(fake_->schOf(QStringLiteral("Bot1")), bot);
    }
    void aClosedTabIsForgotten()
    {
        UP(1);
        const uint64 bot = fake_->schOf(QStringLiteral("Bot1"));
        fake_->lost(bot);
        fake_->closeTab(fake_->indexOf(bot));
        QTest::qWait(400);
        fake_->openTab(QStringLiteral("another server"), QStringLiteral("ts.example.org"), STATUS_CONNECTION_ESTABLISHED, -1, bot);  // the same handle
        QVERIFY(!isForeign(bot));
        ts3plugin_onTextMessageEvent(bot, 1, 2, 3, "someone", "uid", "private", 0);
        QVERIFY(!events().join('\n').contains(QLatin1String("private")));
        QVERIFY(cmd(QStringLiteral("down")).startsWith(QLatin1String("OK")));
        QVERIFY(fake_->indexOf(bot) >= 0);
    }
    void aTabTheUserTookIsNoTestTab_data()
    {
        QTest::addColumn<int>("upTo");
        QTest::newRow("connecting") << static_cast<int>(STATUS_CONNECTING);
        QTest::newRow("connected") << static_cast<int>(STATUS_CONNECTION_ESTABLISHED);
    }
    void aTabTheUserTookIsNoTestTab()
    {
        // a leftover tab that the user connects to a real server is the user's
        QFETCH(int, upTo);
        QObject here;
        UP(1);
        const uint64 taken = fake_->schOf(QStringLiteral("Bot1"));
        fake_->lost(taken);
        fake_->host[taken] = QStringLiteral("ts.example.com");
        for (int st = STATUS_CONNECTING; st <= upTo; ++st)
            fake_->setStatus(taken, st);
        QVERIFY(!isForeign(taken));
        ts3plugin_onTextMessageEvent(taken, 1, 2, 3, "someone", "uid", "private", 0);
        QVERIFY(!events().join('\n').contains(QLatin1String("private")));
        int quits = 0;
        connect(fake_->quit, &QAction::triggered, &here, [&] { ++quits; });
        VERIFY_FAIL(cmd(QStringLiteral("quit")), "real server");
        QCOMPARE(quits, 0);
        UP(1);  // another tab for Bot1
        QVERIFY(fake_->schOf(QStringLiteral("Bot1")) != taken);
        QVERIFY(cmd(QStringLiteral("down")).startsWith(QLatin1String("OK")));
        QVERIFY(fake_->indexOf(taken) >= 0);
        QCOMPARE(fake_->status.value(taken), upTo);
    }

    // ---- tabs that moved while "down" waited
    void downClosesNoTabThatTookAnotherPlace()
    {
        UP(1);
        const uint64 bot = fake_->schOf(QStringLiteral("Bot1"));
        const QString id = send({QStringLiteral("down")}).first();
        QTRY_COMPARE(fake_->status.value(bot), static_cast<int>(STATUS_DISCONNECTED));
        const uint64 late = fake_->openTab(QStringLiteral("late"), QStringLiteral("ts.example.net"), STATUS_CONNECTION_ESTABLISHED, 1);
        QVERIFY(answer(id).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(fake_->tabs->count(), 2);
        QVERIFY(fake_->indexOf(late) >= 0);
        QCOMPARE(fake_->indexOf(bot), -1);
    }

    // ---- a queued action that opens a modal window, and a tab switch in the same poll
    void aQueuedActionNeverRunsInsideATabSwitch()
    {
        Watchdog dog;
        UP(1);
        QDialog dlg(&fake_->win);
        dlg.setObjectName(QStringLiteral("some_dialog"));
        QString whileOpen;
        connect(fake_->doaMenu->addAction(QStringLiteral("Open")), &QAction::triggered, &dlg, [&] {
            QTimer::singleShot(50, &dlg, [&] {
                whileOpen = QStringLiteral("answer: ") + cmd(QStringLiteral("menubar"), 2000);
                dlg.reject();
            });
            dlg.exec();
        });
        const QStringList ids = send({QStringLiteral("topmenu Open"), QStringLiteral("tab")});
        QVERIFY(answer(ids.at(0)).startsWith(QLatin1String("OK")));
        QVERIFY(answer(ids.at(1)).startsWith(QLatin1String("OK")));
        QTRY_VERIFY(!whileOpen.isEmpty());
        QVERIFY2(whileOpen.startsWith(QLatin1String("answer: OK")), qPrintable(whileOpen));
    }

    // ---- quit
    void quitCancelsItsOwnDialogFirst()
    {
        Watchdog dog(4000);
        QDialog dlg(&fake_->win);
        dlg.setObjectName(QStringLiteral("some_dialog"));
        bool inAction = false, quitInside = false;
        int quits = 0;
        QString quitId;
        connect(fake_->doaMenu->addAction(QStringLiteral("Open")), &QAction::triggered, &dlg, [&] {
            inAction = true;
            QTimer::singleShot(500, &dlg, [&] { quitId = send({QStringLiteral("quit")}).first(); });
            dlg.exec();
            inAction = false;
        });
        connect(fake_->quit, &QAction::triggered, &dlg, [&] {
            ++quits;
            quitInside = inAction;
        });
        QCOMPARE(cmd(QStringLiteral("topmenu Open")), QStringLiteral("OK modal"));
        QVERIFY(!quitId.isEmpty());
        QVERIFY(answer(quitId).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(quits, 1);
        QVERIFY(!quitInside);  // TeamSpeak unloads the testkit while it quits
        QVERIFY(!dlg.isVisible());
        QCOMPARE(dlg.result(), static_cast<int>(QDialog::Rejected));
    }
    void quitCancelsALeftoverDoaDialog()
    {
        Watchdog dog;
        QDialog dlg(&fake_->win);
        dlg.setObjectName(QStringLiteral("doa_confirm"));
        int quits = 0;
        connect(fake_->quit, &QAction::triggered, &dlg, [&] { ++quits; });
        dlg.open();  // not under a testkit command: DOA opens the windows of its context menu items later
        QVERIFY(cmd(QStringLiteral("quit")).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(quits, 1);
        QVERIFY(!dlg.isVisible());
    }
    void quitRefusesBehindSomeoneElsesDialog()
    {
        Watchdog dog;
        QDialog dlg(&fake_->win);
        dlg.setObjectName(QStringLiteral("OptionsDialog"));
        int quits = 0;
        connect(fake_->quit, &QAction::triggered, &dlg, [&] { ++quits; });
        dlg.open();
        VERIFY_FAIL(cmd(QStringLiteral("quit")), "OptionsDialog");
        QVERIFY(dlg.isVisible());
        QCOMPARE(quits, 0);
        QVERIFY(cmd(QStringLiteral("quit force")).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(quits, 1);
        QVERIFY(!dlg.isVisible());
    }
    void quitRefusesWithARealServer()
    {
        QObject here;
        fake_->openTab(QStringLiteral("busy"), QStringLiteral("ts.example.com"), STATUS_CONNECTION_ESTABLISHED);
        int quits = 0;
        connect(fake_->quit, &QAction::triggered, &here, [&] { ++quits; });
        VERIFY_FAIL(cmd(QStringLiteral("quit")), "real server");
        QCOMPARE(quits, 0);
    }
    void topMenuNeverRunsOnARealServer()
    {
        // DOA's top menu acts on the shown tab: "Ban All Clients" must not reach a server the testkit did not open
        QObject here;
        UP(0);
        int runs = 0;
        connect(fake_->doaMenu->addAction(QStringLiteral("Run")), &QAction::triggered, &here, [&] { ++runs; });
        QVERIFY(cmd(QStringLiteral("topmenu Run")).startsWith(QLatin1String("OK")));
        QCOMPARE(runs, 1);
        fake_->openTab(QStringLiteral("busy"), QStringLiteral("ts.example.com"), STATUS_CONNECTION_ESTABLISHED);  // (now in front)
        VERIFY_FAIL(cmd(QStringLiteral("topmenu Run")), "real server");
        QCOMPARE(runs, 1);
    }
    void nothingRunsAfterQuit()
    {
        // a tab switch lets TeamSpeak process its events: the queued Quit must not run inside it
        QObject here;
        UP(0);
        int quits = 0;
        connect(fake_->quit, &QAction::triggered, &here, [&] { ++quits; });
        const QStringList ids = send({QStringLiteral("quit"), QStringLiteral("tab")});
        QVERIFY(answer(ids.at(0)).startsWith(QLatin1String("OK")));
        VERIFY_FAIL(answer(ids.at(1)), "quitting");
        QTRY_COMPARE(quits, 1);
    }

    // ---- a window behind a modal one
    void aBlockedWindowIsNotOperated()
    {
        Watchdog dog;
        QDialog back(&fake_->win);
        back.setObjectName(QStringLiteral("back"));
        auto* go = new QPushButton(QStringLiteral("Go"), &back);
        go->setObjectName(QStringLiteral("go"));
        int clicks = 0;
        connect(go, &QPushButton::clicked, &back, [&] { ++clicks; });
        back.show();
        QCOMPARE(cmd(QStringLiteral("dialog back click go")), QStringLiteral("OK clicked"));
        QCOMPARE(clicks, 1);

        QDialog front(&back);
        front.setObjectName(QStringLiteral("front"));
        auto* yes = new QPushButton(QStringLiteral("Yes"), &front);
        yes->setObjectName(QStringLiteral("yes"));
        int yesClicks = 0;
        connect(yes, &QPushButton::clicked, &front, [&] { ++yesClicks; });
        front.open();  // window modal for "back"
        for (const QString& c : {QStringLiteral("dialog back click go"), QStringLiteral("dialog back accept"), QStringLiteral("dialog back close")})
            VERIFY_FAIL(cmd(c), "front");
        QCOMPARE(clicks, 1);
        QVERIFY(back.isVisible());
        QCOMPARE(cmd(QStringLiteral("dialog front click yes")), QStringLiteral("OK clicked"));
        QCOMPARE(yesClicks, 1);

        // a window opened from the modal one is usable
        QDialog child(&front);
        child.setObjectName(QStringLiteral("child"));
        auto* ok = new QPushButton(QStringLiteral("OK"), &child);
        ok->setObjectName(QStringLiteral("ok"));
        child.show();
        QCOMPARE(cmd(QStringLiteral("dialog child click ok")), QStringLiteral("OK clicked"));
        QCOMPARE(cmd(QStringLiteral("dialog back get go")), QStringLiteral("OK Go"));  // reading is fine
        child.close();
        front.close();
        QCOMPARE(cmd(QStringLiteral("dialog back close")), QStringLiteral("OK closed"));
    }
    void aWindowIsBlockedExactlyWhenQtBlocksIt_data()
    {
        QTest::addColumn<bool>("applicationModal");
        QTest::newRow("window modal") << false;
        QTest::newRow("application modal") << true;
    }
    void aWindowIsBlockedExactlyWhenQtBlocksIt()
    {
        // the testkit's answer against a real mouse click, which Qt drops for a blocked window
        QFETCH(bool, applicationModal);
        Watchdog dog;
        QDialog back(&fake_->win), sibling(&fake_->win), unrelated, front(&back), child(&front);
        QHash<QDialog*, int> clicks;
        const QList<QPair<QDialog*, QString>> all = {{&back, QStringLiteral("back")}, {&sibling, QStringLiteral("sibling")}, {&unrelated, QStringLiteral("unrelated")},
                                                     {&front, QStringLiteral("front")}, {&child, QStringLiteral("child")}};
        for (const auto& w : all) {
            w.first->setObjectName(w.second);
            w.first->resize(200, 100);
            auto* go = new QPushButton(QStringLiteral("Go"), w.first);
            go->setObjectName(QStringLiteral("go"));
            go->setGeometry(0, 0, 100, 40);
            connect(go, &QPushButton::clicked, w.first, [&clicks, d = w.first] { ++clicks[d]; });
        }
        back.show();
        sibling.show();
        unrelated.show();
        front.setWindowModality(applicationModal ? Qt::ApplicationModal : Qt::WindowModal);
        front.show();
        child.show();
        QStringList blocked;
        for (const auto& w : all) {
            clicks.clear();
            QTest::mouseClick(w.first->windowHandle(), Qt::LeftButton, {}, QPoint(50, 20));
            const bool reachable = clicks.value(w.first) == 1;
            if (!reachable)
                blocked << w.second;
            const QString a = cmd(QStringLiteral("dialog %1 click go").arg(w.second));
            QVERIFY2(a.startsWith(QLatin1String("OK")) == reachable, qPrintable(QStringLiteral("%1: Qt %2, testkit: %3").arg(w.second, QLatin1String(reachable ? "clicks" : "blocks"), a)));
        }
        QCOMPARE(blocked.join(','), applicationModal ? QStringLiteral("back,sibling,unrelated") : QStringLiteral("back,sibling"));
    }
    void menusAreBlockedByAModalWindow()
    {
        Watchdog dog;
        UP(0);
        int runs = 0;
        QDialog modal(&fake_->win);
        modal.setObjectName(QStringLiteral("blocker"));
        connect(fake_->doaMenu->addAction(QStringLiteral("Run")), &QAction::triggered, &modal, [&] { ++runs; });
        connect(fake_->options, &QAction::triggered, &modal, [&] { ++runs; });
        fake_->tree(fake_->schOf(QStringLiteral("DOA-Tester")))->fired = [&](QMenu*) { ++runs; };
        const QStringList all = {QStringLiteral("topmenu Run"), QStringLiteral("tsmenu Tools > Options"), QStringLiteral("ctxmenu channel Room | Do It"),
                                 QStringLiteral("treeclick channel Room"), QStringLiteral("treeselect Bot1"), QStringLiteral("chat hello")};
        modal.setModal(true);
        modal.show();
        for (const QString& c : all)
            VERIFY_FAIL(cmd(c), "blocker");
        QCOMPARE(runs, 0);
        QVERIFY(fake_->typed.isEmpty());
        modal.close();
        for (const QString& c : all) {
            const QString yes = cmd(c);
            QVERIFY2(yes.startsWith(QLatin1String("OK")), qPrintable(c + ": " + yes));
        }
        QCOMPARE(runs, 3);
        QCOMPARE(fake_->typed, QStringList{QStringLiteral("hello")});
    }

    // ---- the server's errors
    void aRefusedBotIsExplained()
    {
        fake_->refuse.insert(QStringLiteral("Bot2"), QStringLiteral("connection failed, you are banned"));
        const QString no = cmd(QStringLiteral("up 2"));
        VERIFY_FAIL(no, "Bot2");
        VERIFY_FAIL(no, "you are banned");
        const QString all = events().join('\n');
        QVERIFY2(all.contains(QLatin1String("SERVER_ERROR")) && all.contains(QLatin1String("you are banned")), qPrintable(all));
        fake_->refuse.clear();
        UP(2);
        QCOMPARE(fake_->tabs->count(), 4);  // the refused tab is gone
    }
    void onlyErrorsOfTestTabsAreLogged()
    {
        UP(0);
        const uint64 tester = fake_->schOf(QStringLiteral("DOA-Tester"));
        ts3plugin_onServerErrorEvent(fake_->schOf(QStringLiteral("real server")), "secret", 512, "", "");
        ts3plugin_onServerErrorEvent(tester, "fine", ERROR_ok, "", "");
        ts3plugin_onServerErrorEvent(tester, "doa's own", 768, "PR:other:1", "");  // another plugin's request: it handles the answer
        QVERIFY(!events().join('\n').contains(QLatin1String("SERVER_ERROR")));
        ts3plugin_onServerErrorEvent(tester, "invalid channelID", 768, nullptr, "more");
        ts3plugin_onServerPermissionErrorEvent(tester, "insufficient client permissions", 2568, "", 44);
        const QString all = events().join('\n');
        QVERIFY2(all.contains(QStringLiteral("SERVER_ERROR sch=%1 err=768 msg=invalid channelID").arg(tester)), qPrintable(all));
        QVERIFY2(all.contains(QLatin1String("err=2568 msg=insufficient client permissions")), qPrintable(all));
    }
    void theContextMenuIsClosedBeforeItsActionRuns()
    {
        Watchdog dog;
        UP(0);
        int runs = 0;
        bool open = true;
        fake_->tree(fake_->schOf(QStringLiteral("DOA-Tester")))->fired = [&](QMenu* menu) {
            ++runs;
            open = menu->isVisible() || QApplication::activePopupWidget();
        };
        QCOMPARE(cmd(QStringLiteral("ctxmenu channel Room | Do It")), QStringLiteral("OK triggered"));
        QCOMPARE(runs, 1);
        QVERIFY(!open);
    }
    void ctxTextsReadsOnlyTheChildsMenu()
    {
        QDialog w(&fake_->win);
        w.setObjectName(QStringLiteral("w"));
        w.resize(200, 100);
        auto* plain = new QLabel(QStringLiteral("no menu"), &w);
        plain->setObjectName(QStringLiteral("plain"));
        auto* edit = new QWidget(&w);
        edit->setObjectName(QStringLiteral("edit"));
        edit->setGeometry(0, 40, 50, 20);
        edit->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(edit, &QWidget::customContextMenuRequested, edit, [edit](const QPoint& p) {
            QMenu m(edit);
            m.addAction(QStringLiteral("&Copy\tCtrl+C"));
            m.addSeparator();
            m.addAction(QStringLiteral("Save && &Close"));
            m.exec(edit->mapToGlobal(p));
        });
        w.show();
        QCOMPARE(cmd(QStringLiteral("dialog w ctxtexts edit")), QStringLiteral("OK &Copy\tCtrl+C ; Save && &Close"));
        QVERIFY(!QApplication::activePopupWidget());
        QMenu other;
        other.addAction(QStringLiteral("Someone else's"));
        other.popup(QPoint(300, 300));
        VERIFY_FAIL(cmd(QStringLiteral("dialog w ctxtexts plain")), "no context menu");
        QVERIFY(other.isVisible());
        other.close();
    }

    // ---- a second init without an unload
    void aRestartAnswersUp()
    {
        fake_->holdConnect = true;
        const QString up = send({QStringLiteral("up 1")}).first();
        QTRY_COMPARE(fake_->tabs->count(), 2);
        QCOMPARE(ts3plugin_init(), 0);
        QVERIFY(answer(up, 1000).startsWith(QLatin1String("FAIL")));
        fake_->holdConnect = false;
        fake_->established(fake_->schOf(QStringLiteral("DOA-Tester")));
        UP(1);
        QCOMPARE(fake_->tabs->count(), 3);
    }
    void aRestartAnswersMkChannel()
    {
        UP(0);
        fake_->holdChannels = true;
        const QString ch = send({QStringLiteral("mkchannel Room X")}).first();
        QTRY_COMPARE(fake_->newChannel, QStringLiteral("Room X"));
        QCOMPARE(ts3plugin_init(), 0);
        QVERIFY(answer(ch, 1000).startsWith(QLatin1String("FAIL")));
        fake_->holdChannels = false;
        QCOMPARE(cmd(QStringLiteral("mkchannel Room X")), QStringLiteral("OK 77"));
    }
    void aRestartAnswersDown()
    {
        UP(0);
        fake_->holdDisconnect = true;
        const QString down = send({QStringLiteral("down")}).first();
        QTest::qWait(600);
        QCOMPARE(ts3plugin_init(), 0);
        QVERIFY(answer(down, 1000).startsWith(QLatin1String("FAIL")));
        QCOMPARE(answers(down), 1);
        fake_->holdDisconnect = false;
        QVERIFY(cmd(QStringLiteral("down")).startsWith(QLatin1String("OK")));
        QTRY_COMPARE(fake_->tabs->count(), 1);
    }
    void aCommandIsAnsweredOnce()
    {
        Watchdog dog;
        QDialog dlg(&fake_->win);
        dlg.setObjectName(QStringLiteral("some_dialog"));
        connect(fake_->doaMenu->addAction(QStringLiteral("Open")), &QAction::triggered, &dlg, [&] {
            QTimer::singleShot(50, &dlg, [&] {
                ts3plugin_init();  // while the action runs and is not answered yet
                dlg.reject();
            });
            dlg.exec();
        });
        const QString id = send({QStringLiteral("topmenu Open")}).first();
        QVERIFY(!answer(id).isEmpty());
        QTest::qWait(500);
        QCOMPARE(answers(id), 1);
    }

    void anAnswerIsNotLostWhileTheLogIsLocked()
    {
        QVERIFY(cmd(QStringLiteral("menubar")).startsWith(QLatin1String("OK")));
        const std::wstring path = QDir::toNativeSeparators(kit(QStringLiteral("out.log"))).toStdWString();
        const QString id = send({QStringLiteral("menubar")}).first();
        // another program (a virus scanner, a backup) has the log open for itself for a moment
        const HANDLE lock = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(lock != INVALID_HANDLE_VALUE);
        std::thread release([lock] {
            Sleep(250);
            CloseHandle(lock);
        });
        QTest::qWait(400);
        release.join();
        QVERIFY(answer(id, 500).startsWith(QLatin1String("OK")));
    }
    void copyingAFileOntoItselfKeepsIt()
    {
        const QString path = kit(QStringLiteral("keep.txt"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("content");
        f.close();
        for (const QString& dst : {path, QDir::toNativeSeparators(path).toUpper(), kit(QStringLiteral("x/../keep.txt"))}) {
            VERIFY_FAIL(cmd(QStringLiteral("copyfile %1 | %2").arg(path, dst)), "same file");
            QVERIFY2(QFile::exists(path), qPrintable(dst));
        }
        const QString copy = kit(QStringLiteral("sub/copy.txt"));
        for (int i = 0; i < 2; ++i)  // a new file, then over it
            QCOMPARE(cmd(QStringLiteral("copyfile %1 | %2").arg(path, copy)), QStringLiteral("OK copied"));
        QVERIFY(QFile::exists(copy));
        QCOMPARE(QDir(kit(QStringLiteral("sub"))).entryList(QDir::Files), QStringList{QStringLiteral("copy.txt")});
    }
    void aFailedCopyKeepsTheOldFile()
    {
        const QString src = kit(QStringLiteral("locked.txt")), dst = kit(QStringLiteral("old.txt"));
        for (const QString& p : {src, dst}) {
            QFile f(p);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("content");
        }
        const HANDLE lock = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(src).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(lock != INVALID_HANDLE_VALUE);
        const QString no = cmd(QStringLiteral("copyfile %1 | %2").arg(src, dst));
        CloseHandle(lock);
        VERIFY_FAIL(no, "copy failed");
        QVERIFY(QFile::exists(dst));
    }

    // ---- command lines and event lines
    void extraSpacesAndTabsInACommand()
    {
        UP(0);
        QCOMPARE(cmd(QStringLiteral(" chat hi")), QStringLiteral("OK"));
        QCOMPARE(cmd(QStringLiteral("chat\thi  there")), QStringLiteral("OK"));
        QCOMPARE(fake_->typed, (QStringList{QStringLiteral("hi"), QStringLiteral("hi  there")}));

        QDialog w(&fake_->win);
        w.setObjectName(QStringLiteral("w"));
        auto* edit = new QLineEdit(&w);
        edit->setObjectName(QStringLiteral("edit"));
        w.show();
        QCOMPARE(cmd(QStringLiteral("dialog  w set\tedit two  spaces")), QStringLiteral("OK"));
        QCOMPARE(edit->text(), QStringLiteral("two  spaces"));
        QCOMPARE(cmd(QStringLiteral("dialog w set edit")), QStringLiteral("OK"));
        QCOMPARE(edit->text(), QString());
    }
    void placeholdersInTextsStayText()
    {
        UP(0);
        const uint64 tester = fake_->schOf(QStringLiteral("DOA-Tester"));
        fake_->nick[tester] = QStringLiteral("me %3 %4 %5");
        ts3plugin_onTextMessageEvent(tester, 1, 2, 3, "a %5", "uid", "100%1", 0);
        ts3plugin_onClientBanFromServerEvent(tester, 1, 10, 0, 0, 2, "b %3", "uid", 60, "c %4");
        ts3plugin_onClientMoveMovedEvent(tester, 1, 10, 11, 0, 2, "d %2", "uid", "");
        const QStringList all = events();
        QVERIFY2(all.contains(QStringLiteral("TEXT mode=1 to=me %3 %4 %5 toId=2 from=a %5 msg=100%1")), qPrintable(all.join('\n')));
        QVERIFY2(all.contains(QStringLiteral("BANNED who=me %3 %4 %5 by=b %3 time=60 reason=c %4")), qPrintable(all.join('\n')));
        QVERIFY2(all.contains(QStringLiteral("MOVED who=me %3 %4 %5 from=10 to=11 by=d %2")), qPrintable(all.join('\n')));

        QDialog w(&fake_->win);
        w.setObjectName(QStringLiteral("w"));
        auto* tree = new QTreeWidget(&w);
        tree->setObjectName(QStringLiteral("rows"));
        auto* row = new QTreeWidgetItem(tree, {QStringLiteral("50%2 %3")});
        row->setCheckState(0, Qt::Checked);
        w.show();
        QCOMPARE(cmd(QStringLiteral("dialog w tree rows")), QStringLiteral("OK 50%2 %3[1]"));
    }

    // ---- state: microphone, speakers, away and recording of every client
    void stateShowsEveryClientsStatus()
    {
        UP(0);
        fake_->strings[{5, CLIENT_NICKNAME}] = QStringLiteral("Bot1");
        fake_->ints[{5, CLIENT_INPUT_MUTED}] = 1;
        fake_->ints[{5, CLIENT_AWAY}] = 1;
        fake_->strings[{5, CLIENT_AWAY_MESSAGE}] = QStringLiteral("back at 5");
        fake_->ints[{6, CLIENT_OUTPUT_MUTED}] = 1;
        fake_->ints[{6, CLIENT_IS_RECORDING}] = 1;
        fake_->ints[{6, CLIENT_IS_MUTED}] = 1;
        const QString a = cmd(QStringLiteral("state"));
        QVERIFY(a.startsWith(QLatin1String("OK {")));
        const QJsonArray clients = QJsonDocument::fromJson(a.mid(3).toUtf8()).object().value(QStringLiteral("clients")).toArray();
        QCOMPARE(clients.size(), 2);
        const QJsonObject one = clients.at(0).toObject(), two = clients.at(1).toObject();
        QCOMPARE(one.value(QStringLiteral("nick")).toString(), QStringLiteral("Bot1"));
        QCOMPARE(one.value(QStringLiteral("muted")).toInt(-1), 0);
        QCOMPARE(one.value(QStringLiteral("micMuted")).toInt(-1), 1);
        QCOMPARE(one.value(QStringLiteral("speakersMuted")).toInt(-1), 0);
        QCOMPARE(one.value(QStringLiteral("away")).toInt(-1), 1);
        QCOMPARE(one.value(QStringLiteral("awayMessage")).toString(), QStringLiteral("back at 5"));
        QCOMPARE(one.value(QStringLiteral("recording")).toInt(-1), 0);
        QCOMPARE(two.value(QStringLiteral("muted")).toInt(-1), 1);
        QCOMPARE(two.value(QStringLiteral("micMuted")).toInt(-1), 0);
        QCOMPARE(two.value(QStringLiteral("speakersMuted")).toInt(-1), 1);
        QCOMPARE(two.value(QStringLiteral("away")).toInt(-1), 0);
        QCOMPARE(two.value(QStringLiteral("recording")).toInt(-1), 1);
    }
};

// QtTest's own output on stdout does not show up (see doa_tests): the result goes through a file
int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString out = tmp.filePath(QStringLiteral("result.txt"));
    QStringList args{QString::fromLocal8Bit(argv[0]), QStringLiteral("-o"), out + QStringLiteral(",txt")};
    for (int i = 1; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    tk::Driver::waitDivisor = 10;
    TestDriver t;
    const int rc = QTest::qExec(&t, args);
    QFile f(out);
    if (f.open(QIODevice::ReadOnly))
        std::fwrite(f.readAll().constData(), 1, static_cast<size_t>(f.size()), stdout);
    std::printf("doa_testkit_tests: %s\n", rc == 0 ? "passed" : "FAILED");
    std::fflush(stdout);
    return rc;
}

#include "test_driver.moc"
