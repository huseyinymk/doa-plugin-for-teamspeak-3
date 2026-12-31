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

#include "core/commands.h"
#include "core/crash_guard.h"
#include "core/event_bus.h"
#include "core/event_log.h"
#include "core/gui_thread.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/module.h"
#include "core/plugin.h"
#include "core/return_codes.h"
#include "log_file.h"
#include "plugin_info.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLineEdit>
#include <QMimeData>
#include <QPointer>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QToolTip>
#include <QTreeWidget>
#include <QWidget>
#include <QtTest>
#include <memory>
#include <stdexcept>

namespace {

class CountingModule : public doa::Module {
  public:
    explicit CountingModule(QString id, bool throws = false) : id_(std::move(id)), throws_(throws) {}
    QString id() const override { return id_; }
    void onConnectStatusChange(uint64, int, unsigned) override
    {
        ++calls;
        if (throws_) throw std::runtime_error("boom");
    }
    int calls = 0;

  private:
    QString id_;
    bool throws_;
};

void touch(const QString& path)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
}

// The log file is named by the date: a test that names it too must not run across midnight.
void notAcrossMidnight()
{
    if (QTime::currentTime() > QTime(23, 59, 50))
        QTest::qWait(11000);
}

}  // namespace

class CoreTests : public QObject {
    Q_OBJECT
  private slots:
    void crashGuardDisablesThrowingModule()
    {
        CountingModule bad("bad", true), good("good");
        doa::EventBus bus;
        bus.add(&bad);
        bus.add(&good);
        bus.each("onConnectStatusChange", [](doa::Module* m) { m->onConnectStatusChange(1, 4, 0); });
        QCOMPARE(bad.calls, 1);
        QCOMPARE(good.calls, 1);
        QVERIFY(!bad.enabled());
        QVERIFY(good.enabled());
        QVERIFY(bad.disabledReason().contains("boom"));
    }

    void eventBusSkipsDisabled()
    {
        CountingModule bad("bad", true);
        doa::EventBus bus;
        bus.add(&bad);
        bus.each("x", [](doa::Module* m) { m->onConnectStatusChange(1, 4, 0); });
        bus.each("x", [](doa::Module* m) { m->onConnectStatusChange(1, 4, 0); });
        QCOMPARE(bad.calls, 1);
    }

    void styleCacheKeepsNoTextOfOurLists_data()
    {
        QTest::addColumn<QString>("appSheet");
        QTest::addColumn<QString>("widgetSheet");
        QTest::newRow("no style sheet") << QString() << QString();
        QTest::newRow("style sheet without item rules") << QStringLiteral("QLabel { color: red; }") << QString();
        QTest::newRow("style sheet with item rules") << QStringLiteral("QTreeView::item { padding: 3px; border: 1px solid red; }") << QString();
        QTest::newRow("style sheet of one widget") << QString() << QStringLiteral("QTreeView::item { padding: 3px; border: 1px solid red; }");
    }
    void styleCacheKeepsNoTextOfOurLists()
    {
        // Every QCommonStyle keeps a copy of the last list entry it laid out until the style itself dies, which for the
        // application's style is after this DLL is gone. A text literal of ours in there crashes TeamSpeak at exit
        // (in ~QCommonStylePrivate of the QStyleSheetStyle). Here: heap text, whose owners can be counted.
        QFETCH(QString, appSheet);
        QFETCH(QString, widgetSheet);
        qApp->setStyleSheet(appSheet);
        QWidget other;  // a widget of TeamSpeak's with its own style sheet outlives our windows
        other.setStyleSheet(widgetSheet);
        const QString text = QString::fromLatin1("an entry of a DOA list ").repeated(2);
        {
            auto tree = std::make_unique<QTreeWidget>(widgetSheet.isEmpty() ? nullptr : &other);
            tree->setHeaderHidden(true);
            new QTreeWidgetItem(tree.get(), {text});
            tree->resize(400, 100);
            tree->grab();
        }
        QVERIFY2(!text.isDetached(), "the test proves nothing: no style kept the entry");
        doa::releaseStyleCache();
        const bool released = text.isDetached();  // the only owner left is this test
        qApp->setStyleSheet(QString());
        QVERIFY(released);
    }

    void clipboardKeepsNoTextOfOurs()
    {
        // Ctrl+C in an edit field puts the field's own text on the clipboard: a default text is a literal of this DLL, and
        // Qt reads it when TeamSpeak exits (it hands the clipboard over to Windows then), after the DLL is gone (crash)
        static const QString literal = QStringLiteral("a default text of a DOA edit field");
        QClipboard* clipboard = QGuiApplication::clipboard();
        const auto sharesLiteral = [&] { return clipboard->mimeData()->text().constData() == literal.constData(); };
        {
            QLineEdit field(literal);
            field.selectAll();
            field.copy();
        }
        QVERIFY2(sharesLiteral(), "the test proves nothing: the field copied its text");
        doa::Plugin::instance().shutdown();
        QVERIFY(!sharesLiteral());
        QCOMPARE(clipboard->text(), literal);  // the user can still paste it

        // what is not ours stays as it is: other formats would be lost
        auto* rich = new QMimeData;
        rich->setText(QString::fromLatin1("copied from a chat tab"));
        rich->setHtml(QString::fromLatin1("<b>copied</b> from a chat tab"));
        clipboard->setMimeData(rich);
        doa::Plugin::instance().shutdown();
        QVERIFY(clipboard->mimeData()->hasHtml());
        clipboard->clear();
    }

    void toolTipGoesWithThePlugin()
    {
        // Qt's tool tip window is nobody's child and shares the text (a literal of this DLL): shown while the plugin
        // stops, or just closed and waiting for its deferred delete, it would free that text after the DLL is gone
        const auto tips = [] {
            int n = 0;
            for (QWidget* w : QApplication::topLevelWidgets())
                n += w->inherits("QTipLabel");
            return n;
        };
        for (const bool closed : {false, true}) {
            QWidget window;
            window.setObjectName(QStringLiteral("doa_test"));
            window.show();
            QToolTip::showText(QPoint(5, 5), QStringLiteral("What this option does"), &window);
            QCOMPARE(tips(), 1);
            if (closed)
                window.close();
            QCOMPARE(tips(), 1);
            window.setObjectName(QString());  // deleted by this test
            doa::Plugin::instance().shutdown();
            QCOMPARE(tips(), 0);
            QVERIFY(!QToolTip::isVisible());
        }
    }

    void dataFolderCanBeMoved()
    {
        // end-to-end tests start TeamSpeak with "--doa-data=<folder>", so they never touch the user's own DOA data
        const QString exe = QStringLiteral("ts3client_win64.exe");
        QCOMPARE(doa::dataDirFor(QStringLiteral("C:/Users/Ali Öz/TS3Client/"), {exe}), QStringLiteral("C:/Users/Ali Öz/TS3Client/doa-plugin"));
        QCOMPARE(doa::dataDirFor(QStringLiteral("C:/cfg"), {exe, QStringLiteral("-x"), QStringLiteral("--doa-data=D:\\e2e data\\")}), QStringLiteral("D:/e2e data"));
        QCOMPARE(doa::dataDirFor(QStringLiteral("C:/cfg"), {exe, QStringLiteral("--doa-data=relative/dir")}), QStringLiteral("C:/cfg/doa-plugin"));  // only an absolute folder counts
        QCOMPARE(doa::dataDirFor(QStringLiteral("C:/cfg"), {exe, QStringLiteral("--doa-data=")}), QStringLiteral("C:/cfg/doa-plugin"));
    }

    void loggerFileNameUsesDate() { QCOMPARE(doa::Logger::fileNameFor(QDate(2026, 11, 23)), QString("doa-2026-11-23.log")); }

    void loggerDeletesOldFiles()
    {
        notAcrossMidnight();
        QTemporaryDir dir;
        const QDate today = QDate::currentDate();
        const QString oldFile = dir.filePath(doa::Logger::fileNameFor(today.addDays(-20)));
        const QString newFile = dir.filePath(doa::Logger::fileNameFor(today.addDays(-3)));
        const QString other = dir.filePath("other.txt");
        touch(oldFile);
        touch(newFile);
        touch(other);
        doa::Logger::init(dir.path(), 14);
        QVERIFY(!QFile::exists(oldFile));
        QVERIFY(QFile::exists(newFile));
        QVERIFY(QFile::exists(other));
        doa::Logger::log(doa::Logger::Level::Info, "test", "hello");
        QFile today_(dir.filePath(doa::Logger::fileNameFor(today)));
        QVERIFY(today_.open(QIODevice::ReadOnly));
        const QString content = QString::fromUtf8(today_.readAll());
        QVERIFY(content.contains("INFO [test] hello"));
        QVERIFY(content.contains(PLUGIN_NAME " v" PLUGIN_VERSION " started"));
        doa::Logger::shutdown();
    }

    void theLogNamesTheTimeOfThisBuild()
    {
        // it tells which build is installed: not the time when one of its source files was compiled last
        QTemporaryDir dir;
        doa::Logger::init(dir.path());
        doa::Logger::shutdown();
        const QString log = readLogs(dir.path());
        const QRegularExpressionMatch m = QRegularExpression("started \\(built (\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d)\\)").match(log);
        QVERIFY2(m.hasMatch(), qPrintable(log));
        const QDateTime built = QDateTime::fromString(m.captured(1), "yyyy-MM-dd HH:mm:ss");
        const QDateTime written = QFileInfo(QCoreApplication::applicationFilePath()).lastModified();
        QVERIFY2(qAbs(built.secsTo(written)) < 300, qPrintable(m.captured(1) + " / " + written.toString(Qt::ISODate)));
    }

    void loggerKeepsTheFileOpenUntilShutdown()
    {
        // one open file instead of opening and closing it for every line; every line is on disk at once
        notAcrossMidnight();
        QTemporaryDir dir;
        doa::Logger::init(dir.path(), 14);
        doa::Logger::log(doa::Logger::Level::Info, "test", "first");
        doa::Logger::log(doa::Logger::Level::Info, "test", "second");
        const QString path = dir.filePath(doa::Logger::fileNameFor(QDate::currentDate()));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QString content = QString::fromUtf8(f.readAll());
        f.close();
        QVERIFY(content.contains("[test] first\r\n"));
        QVERIFY(content.contains("[test] second"));
        QVERIFY(!QFile::remove(path));  // still open (Windows does not delete an open file)
        doa::Logger::shutdown();
        QVERIFY(QFile::remove(path));  // closed at shutdown
        doa::Logger::log(doa::Logger::Level::Info, "test", "after shutdown");
        QVERIFY(!QFile::exists(path));
    }

    void twoProcessesShareTheLog()
    {
        // TeamSpeak started twice: both keep the file open, no line overwrites another
        notAcrossMidnight();
        QTemporaryDir dir;
        doa::Logger::init(dir.path(), 14);
        doa::Logger::log(doa::Logger::Level::Info, "test", "mine 1");
        QFile other(dir.filePath(doa::Logger::fileNameFor(QDate::currentDate())));
        QVERIFY(other.open(QIODevice::Append | QIODevice::Text | QIODevice::Unbuffered));
        other.write("a line of the other process\n");
        doa::Logger::log(doa::Logger::Level::Info, "test", "mine 2");
        other.close();
        doa::Logger::shutdown();
        QVERIFY(other.open(QIODevice::ReadOnly | QIODevice::Text));
        const QByteArray log = other.readAll();
        for (const char* line : {"mine 1\n", "a line of the other process\n", "mine 2\n"})
            QVERIFY2(log.contains(line), log.constData());
    }

    void shutdownClosesDoaWindows()
    {
        QPointer<QWidget> doaWindow = new QWidget;
        doaWindow->setObjectName("doa_test");
        doaWindow->show();
        QPointer<QWidget> other = new QWidget;
        other->setObjectName("someone_else");
        doa::closeDoaWindows();
        // Must be deleted synchronously: after ts3plugin_shutdown the DLL is unloaded, a later
        // deferred delete would run destructor code that no longer exists.
        QVERIFY(doaWindow.isNull());
        QVERIFY(!other.isNull());
        delete other;
    }

    void afterRunsOnce()
    {
        int n = 0;
        doa::after(10, [&] { ++n; });
        QTRY_COMPARE(n, 1);
        QTest::qWait(50);
        QCOMPARE(n, 1);
    }

    void afterTimerDiesWithShutdown()
    {
        bool ran = false;
        QPointer<QTimer> t = doa::after(80, [&] { ran = true; });
        QVERIFY(t);
        doa::Plugin::instance().shutdown();
        QVERIFY(t.isNull());
        QTest::qWait(150);
        QVERIFY(!ran);
    }

    void shutdownDeletesRuntimeObjects()
    {
        QPointer<QObject> helper = new QObject(doa::runtimeParent());
        doa::Plugin::instance().shutdown();
        QVERIFY(helper.isNull());
    }

    void runOnGuiDirectWhenOnGuiThread()
    {
        bool ran = false;
        doa::runOnGui([&] { ran = true; });
        QVERIFY(ran);
    }

    void runOnGuiQueuesFromWorker()
    {
        QThread* ranOn = nullptr;
        QThread* worker = QThread::create([&] { doa::runOnGui([&] { ranOn = QThread::currentThread(); }); });
        worker->start();
        worker->wait();
        delete worker;
        QTRY_VERIFY(ranOn != nullptr);
        QCOMPARE(ranOn, qApp->thread());
    }

    void runOnGuiQueuedCallDiesWithShutdown()
    {
        // a call queued from another thread must never run after ts3plugin_shutdown (the DLL is gone by then)
        bool ran = false;
        QThread* worker = QThread::create([&] { doa::runOnGui([&] { ran = true; }); });
        worker->start();
        worker->wait();
        delete worker;
        doa::Plugin::instance().shutdown();
        QTest::qWait(50);
        QVERIFY(!ran);
    }

    void runtimeParentLivesOnGuiThread()
    {
        doa::Plugin::instance().shutdown();  // no runtime parent now: the worker creates it
        QThread* worker = QThread::create([] { doa::runOnGui([] {}); });
        worker->start();
        worker->wait();
        delete worker;
        QCOMPARE(doa::runtimeParent()->thread(), qApp->thread());
    }

    void afterGuardsTheCall()
    {
        // an exception from a delayed call must not escape into Qt's event loop (that ends TeamSpeak)
        CountingModule owner("owner");
        bool after = false;
        doa::after(0, [] { throw std::runtime_error("late boom"); }, &owner);
        doa::after(5, [&] { after = true; });
        QTRY_VERIFY(after);
        QVERIFY(!owner.enabled());  // the owning module is disabled, like an exception in one of its events
        QVERIFY(owner.disabledReason().contains("late boom"));
        bool plain = false;
        doa::after(0, [] { throw std::runtime_error("no owner"); });
        doa::after(5, [&] { plain = true; });
        QTRY_VERIFY(plain);
    }

    void timersOfAModuleAreGuarded()
    {
        CountingModule owner("owner");
        QTimer timer(&owner);
        timer.setInterval(0);
        int runs = 0;
        doa::onTimeout(timer, &owner, [&] { ++runs; throw std::runtime_error("tick boom"); });
        timer.start();
        QTRY_VERIFY(!owner.enabled());
        QVERIFY(owner.disabledReason().contains("tick boom"));
        QTest::qWait(20);
        QCOMPARE(runs, 1);  // its timers stop with it
    }

    void afterDoesNothingForADisabledModule()
    {
        // a window or settings page may still schedule a call of a module that CrashGuard disabled meanwhile
        CountingModule owner("owner");
        int runs = 0;
        doa::after(0, [&] { ++runs; }, &owner);
        QTRY_COMPARE(runs, 1);
        owner.setDisabledByGuard("boom");
        doa::after(0, [&] { ++runs; }, &owner);
        QTest::qWait(30);
        QCOMPARE(runs, 1);
    }

    void exceptionsOfHubSlotsStayInside()
    {
        // an open window throws: through the signal and the export it would end TeamSpeak
        QObject window;
        int slots_ = 0;
        const auto boom = [&slots_] {
            ++slots_;
            throw std::runtime_error("slot boom");
        };
        using doa::Hub;
        Hub* hub = &Hub::instance();
        QObject::connect(hub, &Hub::clientMoved, &window, boom);
        QObject::connect(hub, &Hub::connectStatusChanged, &window, boom);
        QObject::connect(hub, &Hub::serverError, &window, boom);
        QObject::connect(hub, &Hub::eventLogged, &window, boom);
        QObject::connect(hub, &Hub::cancelRequested, &window, boom);
        doa::evlog::addListener();
        QStringList escaped;
        const auto run = [&](const char* what, const std::function<void()>& fn) {
            try {
                fn();
            } catch (...) {
                escaped << what;
            }
        };
        doa::Plugin& p = doa::Plugin::instance();
        run("move", [&] { p.onClientMove({doa::ClientMoveEvent::Subscription, 1, 2, 3, 4}); });
        run("status", [&] { p.onConnectStatus(1, STATUS_CONNECTING, 0); });
        run("error", [&] { p.onServerError({1, ERROR_ok, "ok", "", "", 0}); });
        run("log", [&] { doa::evlog::emitEvent(1, "Poke", "x", true); });
        run("command", [&] { QCOMPARE(p.processCommand(1, "cancel"), 0); });
        doa::evlog::removeListener();
        QCOMPARE(escaped, QStringList());
        QCOMPARE(slots_, 6);  // the connection status is an Event Log line too
    }

    void forgetTabDropsOnlyThatTabsRequests()
    {
        QHash<QString, QPair<uint64, QString>> table{{"rc1", {1, "a"}}, {"rc2", {2, "b"}}, {"rc3", {1, "c"}}};
        doa::forgetTab(table, 1);
        QCOMPARE(table.size(), 1);
        QVERIFY(table.contains("rc2"));
    }

    void commandsVersionPrintsVersion()
    {
        QStringList out;
        doa::Commands cmds([&](const QString& line) { out << line; });
        QVERIFY(cmds.handle(1, "version"));
        QCOMPARE(out.size(), 1);
        QVERIFY(out.first().contains(PLUGIN_VERSION));
    }

    void commandsUnknownShowsHelp()
    {
        QStringList out;
        doa::Commands cmds([&](const QString& line) { out << line; });
        QVERIFY(cmds.handle(1, "nonsense"));
        QVERIFY(out.join("\n").contains("/doa help"));
    }

    void commandsIgnoreCase()
    {
        // "/doa Version" worked, "/doa Theme Dark" did not: only the first word is a keyword, the rest is the module's
        QStringList got;
        doa::Commands cmds([](const QString&) {});
        cmds.setFallback([&](uint64, const QStringList& args) {
            got = args;
            return true;
        });
        QVERIFY(cmds.handle(1, "Theme Midnight Blue"));
        QCOMPARE(got, (QStringList{"theme", "Midnight", "Blue"}));
    }

    void commandsHelpListsModuleCommands()
    {
        QStringList out;
        doa::Commands cmds([&](const QString& line) { out << line; });
        QVERIFY(cmds.handle(1, "help"));
        for (const char* c : {"/doa help", "/doa version", "/doa cancel", "/doa diag", "/doa theme"})
            QVERIFY2(out.join("\n").contains(c), c);
    }

    void diagSaysSoWhenItCannotWrite()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("logs"));
        touch(dir.filePath("diag"));  // a file where the folder should be
        doa::Logger::init(dir.filePath("logs"));
        QStringList out;
        doa::Commands cmds([&](const QString& line) { out << line; });
        QVERIFY(cmds.handle(1, "diag"));
        doa::Logger::shutdown();
        QCOMPARE(out.size(), 1);
        QVERIFY2(out.first().startsWith("Could not write"), qPrintable(out.first()));
    }

    void commandsCancelCallsHandler()
    {
        int cancelled = 0;
        doa::Commands cmds([](const QString&) {});
        cmds.setCancelHandler([&] { ++cancelled; });
        QVERIFY(cmds.handle(1, "cancel"));
        QCOMPARE(cancelled, 1);
    }
};
DOA_TEST(CoreTests)

#include "test_core.moc"
