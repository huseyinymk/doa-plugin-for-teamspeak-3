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

#include "core/plugin.h"
#include "modules/tools/query_console.h"
#include "ui/query_console_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextDocument>
#include <QtTest>
#include <cmath>

using namespace doa;

namespace {
// The console against a small local server: everything it sends is kept.
struct Console {
    explicit Console(uint64 tab = 0)  // 0: not connected to a TeamSpeak server, nothing is filled in
    {
        server.listen(QHostAddress::LocalHost);
        QObject::connect(&server, &QTcpServer::newConnection, &server, [this] {
            client = server.nextPendingConnection();
            QObject::connect(client, &QTcpSocket::readyRead, client, [this] { received += client->readAll(); });
        });
        QueryConsoleWindow::open(tab);
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_query_console"))
                w = t;
        field("host")->setText("127.0.0.1");
        w->findChild<QSpinBox*>("queryPort")->setValue(server.serverPort());
        w->findChild<QSpinBox*>("serverPort")->setValue(9988);
        button = w->findChild<QPushButton*>("connect");
    }
    ~Console() { delete w; }
    QLineEdit* field(const char* name) { return w->findChild<QLineEdit*>(name); }
    void connectAsGuest()
    {
        button->click();
        QTRY_VERIFY(received.contains("use port=9988\n"));
        client->write("error id=0 msg=ok\n");
        QTRY_VERIFY(output().endsWith("ok"));
        received.clear();
    }
    // Logs in with the fields as they are; the server accepts.
    void logIn(const QString& login, const QString& password, bool remember)
    {
        field("login")->setText(login);
        field("password")->setText(password);
        w->findChild<QCheckBox*>("remember")->setChecked(remember);
        button->click();
        QTRY_VERIFY(received.contains("use port=9988\n"));
        client->write("error id=0 msg=ok\nerror id=0 msg=ok\n");
        QTRY_VERIFY(output().endsWith("ok\nok"));
        received.clear();
    }
    void logOut()
    {
        button->click();
        client->disconnectFromHost();
        QTRY_COMPARE(button->text(), QString("Connect"));
        w->findChild<QPlainTextEdit*>("output")->clear();
    }
    void type(const QString& command)
    {
        field("command")->setText(command);
        QTest::keyClick(field("command"), Qt::Key_Return);
    }
    QString output() { return w->findChild<QPlainTextEdit*>("output")->toPlainText(); }

    QTcpServer server;
    QTcpSocket* client = nullptr;
    QByteArray received;
    QWidget* w = nullptr;
    QPushButton* button = nullptr;
};

double luminance(const QColor& c)
{
    const auto part = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * part(c.redF()) + 0.7152 * part(c.greenF()) + 0.0722 * part(c.blueF());
}
double contrast(const QColor& a, const QColor& b)
{
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}
}  // namespace

class QueryConsoleTests : public QObject {
    Q_OBJECT
  private slots:
    void emptyPasswordStaysAGuest()
    {
        // the login name is always filled in (my nickname); without a password there is nothing to log in with
        Console c;
        c.field("login")->setText("Me");
        c.button->click();
        QTRY_VERIFY(c.received.contains("use port=9988\n"));
        QTest::qWait(50);
        QCOMPARE(c.received, QByteArray("use port=9988\n"));
        QVERIFY(c.output().contains("guest"));
        QCOMPARE(c.button->text(), QString("Disconnect"));
    }

    void loginIsSentWithAPassword()
    {
        Console c;
        c.field("login")->setText(" Me ");
        c.field("password")->setText("s3 cret");
        c.button->click();
        QTRY_COMPARE(c.received, QByteArray("login Me s3\\scret\nuse port=9988\n"));
        QVERIFY(!c.output().contains("s3"));
    }

    void cancelWhileConnectingSendsNothing()
    {
        Console c;
        c.field("login")->setText("Me");
        c.field("password")->setText("secret");
        c.button->click();
        QCOMPARE(c.button->text(), QString("Cancel"));  // it does not look like "Connect" any more
        QVERIFY(!c.field("host")->isEnabled());
        c.button->click();
        QCOMPARE(c.button->text(), QString("Connect"));
        QTest::qWait(150);
        QCOMPARE(c.received, QByteArray());  // above all not the password
        QVERIFY(c.output().contains("Cancelled"));
        // and it can connect afterwards
        c.button->click();
        QTRY_VERIFY(c.received.startsWith("login Me secret\n"));
    }

    void forgottenLoginIsGone()
    {
        // "Remember this login" switched off: the stored password of that server goes, the others stay
        QTemporaryDir dir;
        Plugin::instance().openData(dir.path());
        QueryLogin login;
        login.login = "admin";
        login.password = "secret";
        QueryConsoleModule::saveLogin("S1=", login);
        QueryConsoleModule::saveLogin("S2=", login);
        QueryLogin out;
        QVERIFY(QueryConsoleModule::savedLogin("S1=", &out));
        QueryConsoleModule::forgetLogin("S1=");
        const bool first = QueryConsoleModule::savedLogin("S1=", &out), second = QueryConsoleModule::savedLogin("S2=", &out);
        Plugin::instance().closeData();
        QVERIFY(!first);
        QVERIFY(second);
    }

    void helpIsShownAsItIs()
    {
        Console c;
        c.connectAsGuest();
        c.type("help");
        QTRY_COMPARE(c.received, QByteArray("help\n"));
        c.client->write("Commands:\n\n   apikeyadd                   | create a apikey\nerror id=0 msg=ok\n");
        QTRY_VERIFY(c.output().endsWith("ok"));
        QVERIFY2(c.output().contains("Commands:\n\n   apikeyadd                   | create a apikey\n"), qPrintable(c.output()));
        // the next answer is an ordinary one again
        c.type("whoami");
        c.client->write("client_id=5 client_nickname=a\\s\\sb\nerror id=0 msg=ok\n");
        QTRY_VERIFY(c.output().contains("client_id: 5\n"));
        QVERIFY2(c.output().contains("client_nickname: a  b"), qPrintable(c.output()));  // both spaces: it is copied from here
    }

    void pastedLinesAreCommandsOfTheirOwn()
    {
        Console c;
        c.connectAsGuest();
        QApplication::clipboard()->setText("use port=9987\r\nlogin serveradmin s3cret\n");
        c.field("command")->paste();
        QTest::keyClick(c.field("command"), Qt::Key_Return);
        QTRY_COMPARE(c.received, QByteArray("use port=9987\nlogin serveradmin s3cret\n"));
        QVERIFY2(!c.output().contains("s3cret"), qPrintable(c.output()));
        QVERIFY(c.output().contains("> login serveradmin ********"));
        for (int i = 0; i < 3; ++i) {  // nor in the history
            QTest::keyClick(c.field("command"), Qt::Key_Up);
            QVERIFY(!c.field("command")->text().contains("s3cret"));
        }
        c.client->write("error id=0 msg=ok\nerror id=520 msg=invalid\\sloginname\n");  // one answer each
        QTRY_VERIFY(c.output().endsWith("error 520: invalid loginname"));
    }

    void outputIsReadableOnDarkAndLight_data()
    {
        QTest::addColumn<QString>("background");
        QTest::newRow("light") << "#FFFFFF";
        QTest::newRow("Dark") << "#2F3237";
        QTest::newRow("Black") << "#101113";
    }
    void outputIsReadableOnDarkAndLight()
    {
        QFETCH(QString, background);
        qApp->setStyleSheet("QPlainTextEdit { background-color: " + background + "; color: " + (background == "#FFFFFF" ? "#000000" : "#E0E0E0") + "; }");
        {
            Console c;
            c.connectAsGuest();
            c.type("clientlist");
            c.client->write("notifycliententerview ctid=1\nerror id=1538 msg=invalid\\sparameter\n");
            QTRY_VERIFY(c.output().contains("error 1538"));
            int colored = 0;
            for (QTextBlock b = c.w->findChild<QPlainTextEdit*>("output")->document()->begin(); b.isValid(); b = b.next())
                for (auto it = b.begin(); !it.atEnd(); ++it)
                    if (const QTextCharFormat f = it.fragment().charFormat(); f.foreground().style() != Qt::NoBrush) {
                        ++colored;
                        const double ratio = contrast(f.foreground().color(), QColor(background));
                        QVERIFY2(ratio >= 4.5, qPrintable(QString("%1: %2").arg(it.fragment().text()).arg(ratio)));
                    }
            QVERIFY(colored >= 5);
        }
        qApp->setStyleSheet(QString());
    }

    void aLoginIsRememberedOnlyWhenAsked()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        const auto remember = [&] {
            QueryConsoleWindow::open(tab);
            QWidget* w = FakeServer::window("doa_query_console");
            const bool on = w->findChild<QCheckBox*>("remember")->isChecked();
            delete w;
            return on;
        };
        QVERIFY(!remember());
        QueryLogin login;
        login.login = "admin";
        login.password = "secret";
        QueryConsoleModule::saveLogin("S1", login);
        QVERIFY(remember());
    }

    void aLoginMadeInTeamSpeakKeepsTheServersPort()
    {
        FakeServer s;
        s.port = 9988;  // the second virtual server of that machine
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        QueryConsoleModule m;
        m.onQueryLoginPassword(tab, "secret");
        QueryConsoleWindow::open(tab);
        QWidget* w = FakeServer::window("doa_query_console");
        QCOMPARE(w->findChild<QLineEdit*>("password")->text(), QString("secret"));
        QCOMPARE(w->findChild<QSpinBox*>("serverPort")->value(), 9988);
        QCOMPARE(w->findChild<QSpinBox*>("queryPort")->value(), 10011);
        delete w;
    }

    void anOpenConsoleTakesALoginMadeInTeamSpeak()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        QueryConsoleWindow::open(tab);
        QWidget* w = FakeServer::window("doa_query_console");
        QVERIFY(!w->findChild<QCheckBox*>("remember")->isChecked());
        QueryConsoleModule m;
        m.onQueryLoginPassword(tab, "secret");
        QCOMPARE(w->findChild<QLineEdit*>("password")->text(), QString("secret"));
        QVERIFY(w->findChild<QCheckBox*>("remember")->isChecked());  // else the next login would delete what was just saved
        delete w;
    }

    void aConnectedConsoleKeepsTheLoginItUses()
    {
        // TeamSpeak makes a login while the console is logged in with another one: the fields show the one in use, and the
        // password just saved stays saved
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        Console c(tab);
        c.logIn("other", "pw", false);
        QueryConsoleModule m;
        m.onQueryLoginPassword(tab, "secret");
        QCOMPARE(c.field("login")->text(), QString("other"));
        QCOMPARE(c.field("password")->text(), QString("pw"));
        QVERIFY(!c.w->findChild<QCheckBox*>("remember")->isChecked());
        c.logOut();
        c.logIn("other", "pw", false);
        QueryLogin saved;
        QVERIFY(QueryConsoleModule::savedLogin("S1", &saved));
        QCOMPARE(saved.password, QString("secret"));
    }

    void rememberOffForgetsOnlyThisLogin()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        QueryLogin admin;
        admin.login = "admin";
        admin.password = "secret";
        QueryConsoleModule::saveLogin("S1", admin);
        Console c(tab);
        c.logIn("other", "pw", false);
        QueryLogin saved;
        QVERIFY(QueryConsoleModule::savedLogin("S1", &saved));
        QCOMPARE(saved.password, QString("secret"));
        c.logOut();
        c.logIn("admin", "secret", false);
        QVERIFY(!QueryConsoleModule::savedLogin("S1", &saved));
    }

    void refusedConnectionCanBeTriedAgain()
    {
        Console c;
        c.server.close();
        c.button->click();
        QTRY_VERIFY(c.output().contains("Connection error"));
        QCOMPARE(c.button->text(), QString("Connect"));
        QVERIFY(c.field("host")->isEnabled());
    }
};
DOA_TEST(QueryConsoleTests)
#include "test_query_console.moc"
