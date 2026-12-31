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

#include "fake_web.h"
#include "log_file.h"

#include "core/logger.h"
#include "core/plugin.h"
#include "logic/i18n.h"
#include "modules/settings/update_install.h"
#include "ui/update_window.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QtTest>

#include <windows.h>

using namespace doa;

namespace {
void write(const QString& path, const QByteArray& text)
{
    QFile f(path);
    QVERIFY2(f.open(QIODevice::WriteOnly), qPrintable(path));
    f.write(text);
}
QByteArray read(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(no file)");
}

// GitHub's file host
struct FakePackage : FakeWeb {
    explicit FakePackage(QByteArray body) : FakeWeb("doa_updates_url", QStringLiteral("/latest")), body(std::move(body)) {}
    QByteArray answer(const QByteArray& path) override
    {
        asked = path;
        return "HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    }
    QByteArray body, asked;
};

// A TeamSpeak folder (with a space and Turkish letters) with a plugin that is loaded, and an installer that does what a batch file says.
struct Fixture {
    explicit Fixture(const QByteArray& script)
    {
        const QString root = dir.filePath(QString::fromUtf8("Hüseyin Yamakoğlu"));
        QDir().mkpath(root);
        target = {root + "/package_inst.cmd", root + "/doa_plugin_win64.dll", root + "/data/update"};
        QVERIFY(QFile::copy("C:/Windows/System32/version.dll", target.plugin));
        before = read(target.plugin);
        loaded = LoadLibraryW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(target.plugin).utf16()));
        QVERIFY(loaded);
        QVERIFY(!QFile::remove(target.plugin));  // in use, like in TeamSpeak
        write(target.installer, "@echo off\r\ncd /d \"%~dp0\"\r\nif not \"%~1\"==\"-silent\" exit /b 7\r\n" + script);
    }
    ~Fixture() { unload(); }
    void unload()
    {
        if (loaded)
            FreeLibrary(loaded);
        loaded = nullptr;
    }
    ReleasePackage package(const QByteArray& body) const
    {
        return {"https://github.com/a/b/releases/download/v9.0.0/doa_plugin-9.0.0.ts3_plugin", body.size(), QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex()};
    }
    // what came out of it
    QString run(const ReleasePackage& p)
    {
        UpdateInstaller installer(target, nullptr);
        QString result = "(nothing)";
        installer.start("9.0.0", p, [&](const QString& error) { result = error; });
        (void)QTest::qWaitFor([&] { return result != "(nothing)"; }, 20000);
        return result;
    }

    QTemporaryDir dir;
    InstallTarget target;
    QByteArray before;
    HMODULE loaded = nullptr;
};
const QByteArray kInstalls = "copy /y \"%~2\" doa_plugin_win64.dll >nul\r\nexit /b %errorlevel%\r\n";
}  // namespace

class UpdateInstallTests : public QObject {
    Q_OBJECT
  private slots:
    void installsWhileThePluginIsLoaded()
    {
        Fixture f(kInstalls);
        FakePackage web("the new plugin");
        QCOMPARE(f.run(f.package(web.body)), QString());
        QCOMPARE(web.asked, QByteArray("/a/b/releases/download/v9.0.0/doa_plugin-9.0.0.ts3_plugin"));
        QCOMPARE(web.sent(), (QStringList{"GET /a/b/releases/download/v9.0.0/doa_plugin-9.0.0.ts3_plugin HTTP/1.1", "Accept-Encoding", "Accept-Language", "Connection", "Host", "User-Agent"}));
        QCOMPARE(read(f.target.plugin), web.body);
        QCOMPARE(installedVersion(), QString("9.0.0"));
        QVERIFY(!QDir(f.target.folder).exists());  // the package is not kept
        // the one that is loaded is cleared away with the next start
        removeOldPlugin(f.target);
        QVERIFY(QFile::exists(f.target.plugin + ".old"));
        f.unload();
        removeOldPlugin(f.target);
        QVERIFY(!QFile::exists(f.target.plugin + ".old"));
        QCOMPARE(read(f.target.plugin), web.body);
    }

    void aSecondVersionBeforeTheRestart()
    {
        Fixture f(kInstalls);
        FakePackage web("the new plugin");
        QCOMPARE(f.run(f.package(web.body)), QString());
        web.body = "an even newer one";
        QCOMPARE(f.run(f.package(web.body)), QString());
        QCOMPARE(read(f.target.plugin), web.body);
        // a third one that fails: the plugin that is loaded is back, and nobody is told that something is installed
        write(f.target.installer, "@echo off\r\nexit /b 1\r\n");
        web.body = "a third one";
        QVERIFY(!f.run(f.package(web.body)).isEmpty());
        QCOMPARE(read(f.target.plugin), f.before);
        QCOMPARE(installedVersion(), QString());
    }

    void aFileThatIsNotThePublishedOneIsNotInstalled()
    {
        Fixture f(kInstalls);
        const ReleasePackage published = f.package("the new plugin");
        for (const QByteArray& body : {QByteArray("the bad plugin"), QByteArray("short"), QByteArray(3 * 1024 * 1024, 'x')}) {
            FakePackage web(body);
            QVERIFY(!f.run(published).isEmpty());
            QCOMPARE(web.questions, 1);
        }
        QCOMPARE(read(f.target.plugin), f.before);
        QVERIFY(!QFile::exists(f.target.plugin + ".old"));
        QVERIFY(!QDir(f.target.folder).exists());
    }

    void aFailedInstallationKeepsThePlugin()
    {
        FakePackage web("the new plugin");
        for (const QByteArray& script : {QByteArray("exit /b 1\r\n"), QByteArray("del doa_plugin_win64.dll\r\nexit /b 1\r\n"), QByteArray("echo half>doa_plugin_win64.dll\r\nexit /b 1\r\n"),
                                         QByteArray("exit /b 0\r\n")}) {  // (it says yes and did nothing)
            Fixture f(script);
            QVERIFY(!f.run(f.package(web.body)).isEmpty());
            QCOMPARE(read(f.target.plugin), f.before);
            write(f.target.installer, "@echo off\r\ncd /d \"%~dp0\"\r\n" + kInstalls);  // the next try works
            QCOMPARE(f.run(f.package(web.body)), QString());
            QCOMPARE(read(f.target.plugin), web.body);
        }
        Fixture f("");
        QVERIFY(QFile::remove(f.target.installer));
        QVERIFY(!f.run(f.package(web.body)).isEmpty());
        QCOMPARE(read(f.target.plugin), f.before);
    }

    void noAnswerInstallsNothing()
    {
        Fixture f(kInstalls);
        QVERIFY(!f.run(f.package("the new plugin")).isEmpty());  // (without a FakeWeb nothing is asked)
        QCOMPARE(read(f.target.plugin), f.before);
    }

    void deletingItCancelsTheDownloadButNotTheInstallation()
    {
        Fixture f("echo.>begun\r\nping -n 2 127.0.0.1 >nul\r\n" + kInstalls);
        FakePackage web("the new plugin");
        bool called = false;
        web.silent = true;
        auto* installer = new UpdateInstaller(f.target, nullptr);
        installer->start("9.0.0", f.package(web.body), [&](const QString&) { called = true; });
        QTRY_VERIFY(!web.question.isEmpty());
        delete installer;
        QCOMPARE(read(f.target.plugin), f.before);
        web.silent = false;
        installer = new UpdateInstaller(f.target, nullptr);
        installer->start("9.0.0", f.package(web.body), [&](const QString&) { called = true; });
        QTRY_VERIFY(QFile::exists(QFileInfo(f.target.plugin).path() + "/begun"));
        delete installer;
        QCOMPARE(read(f.target.plugin), web.body);
        QVERIFY(!called);
    }

    void theTargetIsTheRunningProgram()
    {
        const InstallTarget t = installTarget();
        QCOMPARE(t.installer, QCoreApplication::applicationDirPath() + "/package_inst.exe");
        QCOMPARE(QFileInfo(t.plugin), QFileInfo(QCoreApplication::applicationFilePath()));  // (the tests are no DLL)
    }

    void aRestartKeepsTheOptions()
    {
        QCOMPARE(optionsForRestart({"ts3client_win64.exe"}), QString());
        QCOMPARE(optionsForRestart({"ts3client_win64.exe", "-nosingleinstance", "ts3server://example.org?port=9987", "--doa-data=C:\\a b\\"}),
                 QString("-nosingleinstance \"--doa-data=C:\\a b\\\\\""));
    }
};
DOA_TEST(UpdateInstallTests)

// The window that offers it.
struct UpdatePages : QObject {
    Q_OBJECT
  public:
    UpdatePages() { QDesktopServices::setUrlHandler("https", this, "open"); }
    ~UpdatePages() override { QDesktopServices::unsetUrlHandler("https"); }
    QStringList opened;
  public slots:
    void open(const QUrl& url) { opened << url.toString(); }
};

class UpdateWindowTests : public QObject {
    Q_OBJECT
    QPointer<QWidget> window_;
    // GitHub's answer about the release, shown
    void show(const InstallTarget& target, const QByteArray& answer, bool asked = true)
    {
        const QString asks = updatesLink().own;
        showUpdateWindow({newestVersion(answer), pageOf(asks), QString(), releaseNotes(answer), releasePackage(asks, answer)}, asked, target);
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName() == "doa_update" && w->isVisible())
                window_ = w;
    }
    QPushButton* button(const char* name) const { return window_->findChild<QPushButton*>(name); }
    QString text() const { return window_->findChild<QLabel*>("text")->text(); }

  private slots:
    void cleanup() { closeDoaWindows(); }

    void nothingHappensWithoutAClick()
    {
        Fixture f(kInstalls);
        FakeRelease web("99.1.0");
        show(f.target, web.release, false);
        QVERIFY(window_ && window_->testAttribute(Qt::WA_ShowWithoutActivating));
        const QPointer<QWidget> first = window_;
        show(f.target, web.release);  // one window at a time
        QCOMPARE(window_, first);
        QCOMPARE(button("install")->text(), QString("Download and Install"));
        QVERIFY(text().contains("restart"));
        button("later")->click();
        QTRY_VERIFY(!window_);
        QCOMPARE(web.questions, 0);
        QCOMPARE(read(f.target.plugin), f.before);
    }

    void installsAndAsksBeforeTheRestart()
    {
        Fixture f(kInstalls);
        FakeRelease web("99.2.0");
        show(f.target, web.release);
        button("install")->click();
        QVERIFY(!button("install")->isEnabled());
        QVERIFY(!button("skip")->isVisible());
        QTRY_COMPARE(button("install")->text(), QString("Restart TeamSpeak"));
        QVERIFY2(text().contains("99.2.0 is installed"), qPrintable(text()));
        QVERIFY(button("later")->isDefault());  // Enter never disconnects
        QCOMPARE(read(f.target.plugin), web.package);
        button("install")->click();  // (there is no TeamSpeak here that could be restarted)
        QVERIFY2(text().contains("could not be restarted"), qPrintable(text()));
        button("later")->click();
        QTRY_VERIFY(!window_);
        show(f.target, web.release);  // not installed a second time
        QCOMPARE(button("install")->text(), QString("Restart TeamSpeak"));
        QVERIFY(!button("skip")->isVisible());
    }

    void aLongTextHasItsOwnPlace()
    {
        Fixture f(kInstalls);
        show(f.target, releaseAnswer("99.6.0", "the new plugin", "### Added\n\n- Something"));
        auto* text = window_->findChild<QLabel*>("text");
        text->setText(QString("a word ").repeated(60));  // (another language, a long error)
        QTest::qWait(50);
        const QRect notes = window_->findChild<QTextBrowser*>("notes")->geometry(), said = text->geometry();
        QVERIFY2(notes.bottom() < said.top() && said.bottom() < button("install")->y() && said.height() >= text->heightForWidth(said.width()),
                 qPrintable(QStringLiteral("notes to %1, text from %2 to %3, buttons from %4").arg(notes.bottom()).arg(said.top()).arg(said.bottom()).arg(button("install")->y())));
    }

    void whatCannotBeInstalledIsLeftToTheUser()
    {
        UpdatePages browser;
        const QString page = "https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest";
        Fixture f("exit /b 1\r\n");
        FakeRelease web("99.3.0");
        show(f.target, web.release);
        button("install")->click();
        QTRY_COMPARE(button("install")->text(), QString("Open Download Page"));
        QVERIFY2(text().contains("99.3.0 could not be installed"), qPrintable(text()));
        QCOMPARE(browser.opened, QStringList());
        button("install")->click();
        QCOMPARE(browser.opened, QStringList(page));
        QTRY_VERIFY(!window_);
        // a release without a checksum: the page at once
        const int questions = web.questions;
        show(f.target, releaseAnswer("99.3.0", web.package, QString(), {{"digest", ""}}));
        QCOMPARE(button("install")->text(), QString("Open Download Page"));
        QCOMPARE(window_->findChild<QTextBrowser*>("notes")->toPlainText(), page);  // (it says nothing about itself)
        button("install")->click();
        QCOMPARE(browser.opened, QStringList({page, page}));
        QCOMPARE(web.questions, questions);
    }

    void theReasonIsInTheChosenLanguage()
    {
        QTemporaryDir logs;
        const auto end = qScopeGuard([] {
            setLanguage("en");
            Logger::shutdown();
        });
        Logger::init(logs.path(), 14);
        setLanguage("tr");
        Fixture f("exit /b 1\r\n");
        FakeRelease web("99.7.0");
        show(f.target, web.release);
        button("install")->click();
        QTRY_VERIFY(text().contains("99.7.0 kurulamad"));
        QVERIFY2(!text().contains("did not install it"), qPrintable(text()));
        QVERIFY2(readLogs(logs.path()).contains("version 99.7.0 was not installed: TeamSpeak's installer did not install it"), "the log is in English");
    }

    void theNotesOpenOnlyWebPages()
    {
        UpdatePages browser;
        Fixture f(kInstalls);
        show(f.target, releaseAnswer("99.4.0", "x", "[a](https://example.org/a) [b](file:///C:/Windows/notepad.exe) <b>bold</b>"));
        auto* notes = window_->findChild<QTextBrowser*>("notes");
        QVERIFY2(notes->toPlainText().contains("<b>bold</b>"), qPrintable(notes->toPlainText()));  // no HTML
        emit notes->anchorClicked(QUrl("file:///C:/Windows/notepad.exe"));
        emit notes->anchorClicked(QUrl("https://example.org/a"));
        QCOMPARE(browser.opened, QStringList("https://example.org/a"));
        QVERIFY(window_);
    }

    void closingItCancelsTheDownload()
    {
        Fixture f(kInstalls);
        FakeRelease web("99.5.0");
        web.silent = true;
        show(f.target, web.release);
        button("install")->click();
        QTRY_VERIFY(!web.question.isEmpty());
        QCOMPARE(button("later")->text(), QString("Cancel"));
        button("later")->click();
        QTRY_VERIFY(!window_);
        QCOMPARE(read(f.target.plugin), f.before);
    }
};
DOA_TEST(UpdateWindowTests)

#include "test_update_install.moc"
