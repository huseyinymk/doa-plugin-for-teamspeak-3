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
#include "driver.h"

#include <windows.h>

#include <QAbstractButton>
#include <QAbstractItemModel>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGroupBox>
#include <QItemSelectionModel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QThread>
#include <QTreeView>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <memory>

namespace tk {

TS3Functions g_ts3{};

namespace {
constexpr int kRoleType = 256, kRoleId = 257, kRoleName = 258;  // TeamSpeak TreeModel roles (3.6.2)
const QString kNowhere = QStringLiteral("none:");  // an address nothing is sent to: with the testkit DOA asks nothing on the internet
constexpr int kMaxBots = 3;  // only the "DOA Test Bot 1..3" identities exist; a 4th bot would use the default identity
constexpr unsigned kNoAnswer = 0xFFFFFFFFu;
constexpr int kServerAnswerMs = 10000;

QString stripAmp(QString s) { return s.remove(QLatin1Char('&')); }
// A menu item by the text it shows, or by its English text while DOA Plugin shows another language.
bool isItem(const QAction* a, const QString& text)
{
    return stripAmp(a->text()) == text || stripAmp(a->property("doa_english").toString()) == text;
}

// Command lines: words are separated by any number of spaces and tabs; free text at the end keeps its own.
bool isBlank(QChar c) { return c == QLatin1Char(' ') || c == QLatin1Char('\t'); }

QString skipWords(const QString& s, int n)  // s without its first n words and the blanks after them
{
    int i = 0;
    auto skip = [&](bool blank) {
        while (i < s.size() && isBlank(s.at(i)) == blank)
            ++i;
    };
    skip(true);
    for (; n > 0; --n) {
        skip(false);
        skip(true);
    }
    return s.mid(i);
}

QStringList words(QString s) { return s.replace(QLatin1Char('\t'), QLatin1Char(' ')).split(QLatin1Char(' '), Qt::SkipEmptyParts); }

// out.log is one line per entry: line breaks inside a message or payload are written as "\n"
QString oneLine(QString s)
{
    return s.replace(QStringLiteral("\r\n"), QStringLiteral("\\n")).replace(QLatin1Char('\n'), QStringLiteral("\\n")).replace(QLatin1Char('\r'), QStringLiteral("\\n"));
}

bool isLocalHost(const QString& host)
{
    return host == QLatin1String("127.0.0.1") || host == QLatin1String("localhost") || host == QLatin1String("[::1]") || host == QLatin1String("::1");
}

// The host of a tab's connection is this machine; known: TeamSpeak could tell the host.
bool connectedLocally(uint64 sch, bool* known = nullptr)
{
    char host[512] = {};
    char password[512] = {};
    unsigned short port = 0;
    const bool ok = g_ts3.getServerConnectInfo(sch, host, &port, password, sizeof host) == ERROR_ok && host[0];
    SecureZeroMemory(password, sizeof password);
    if (known)
        *known = ok;
    const QString h = QString::fromUtf8(host);
    return ok && (isLocalHost(h) || isLocalHost(h.section(QLatin1Char(':'), 0, 0)));
}

const char* rcp(const QByteArray& rc) { return rc.isEmpty() ? nullptr : rc.constData(); }

QMainWindow* mainWindow()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (auto* m = qobject_cast<QMainWindow*>(w))
            return m;
    return nullptr;
}

QString str(char* p)
{
    QString s = QString::fromUtf8(p ? p : "");
    if (p)
        g_ts3.freeMemory(p);
    return s;
}

QModelIndex findItem(QAbstractItemModel* m, const QModelIndex& parent, int type, const QString& name)
{
    for (int r = 0; r < m->rowCount(parent); ++r) {
        const QModelIndex i = m->index(r, 0, parent);
        if (m->data(i, kRoleType).toInt() == type && m->data(i, kRoleName).toString() == name)
            return i;
        const QModelIndex sub = findItem(m, i, type, name);
        if (sub.isValid())
            return sub;
    }
    return {};
}

QWidget* topLevelByName(const QString& name)
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == name && w->isVisible())
            return w;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == name)
            return w;
    return nullptr;
}

// The modal window that keeps a user from reaching this window (Qt's rule for blocked windows), or nullptr.
QWidget* blockingModal(const QWidget* widget)
{
    QWidget* const window = widget->window();
    auto isOrOpenedFrom = [](const QWidget* w, const QWidget* ancestor) {
        while (w && w != ancestor)
            w = w->parentWidget();
        return w != nullptr;
    };
    auto blocks = [&](const QWidget* modal) {
        if (modal->windowModality() == Qt::ApplicationModal)
            return true;
        for (const QWidget* w = window; w; w = w->parentWidget())  // window modal: everything in its parents' hierarchy
            if (isOrOpenedFrom(modal, w))
                return true;
        return false;
    };
    QWidget* const front = QApplication::activeModalWidget();
    if (front && isOrOpenedFrom(window, front))
        return nullptr;
    if (front && blocks(front))
        return front;
    QWidget* found = nullptr;
    for (QWidget* m : QApplication::topLevelWidgets()) {
        if (m == front || !m->isVisible() || !m->isModal())
            continue;
        if (isOrOpenedFrom(window, m))
            return nullptr;
        if (!found && blocks(m))
            found = m;
    }
    return found;
}

QString describe(const QWidget* window)
{
    return QStringLiteral("%1 '%2' (%3)").arg(QLatin1String(window->metaObject()->className()), window->objectName(), window->windowTitle());
}

// Why a user could not reach this window (empty: they could). Pressing a button there would also lock the testkit.
QString blocked(const QWidget* widget)
{
    const QWidget* const modal = blockingModal(widget);
    return modal ? QStringLiteral("%1 is behind the open modal window %2").arg(describe(widget->window()), describe(modal)) : QString();
}

// Why a user could not operate this widget (empty: they could): it must be shown, enabled and not behind a modal window.
QString unusable(const QWidget* c)
{
    if (!c->isVisible())
        return QStringLiteral("%1 '%2' is not visible (hidden page or closed window?)").arg(QLatin1String(c->metaObject()->className()), c->objectName());
    if (!c->isEnabled())
        return QStringLiteral("%1 '%2' is disabled").arg(QLatin1String(c->metaObject()->className()), c->objectName());
    return blocked(c);
}

QString unusable(const QAction* a, const QString& text)
{
    if (!a->isVisible())
        return QStringLiteral("menu item hidden: ") + text;
    if (!a->isEnabled())
        return QStringLiteral("menu item disabled: ") + text;
    return {};
}

// A tree row by its first column: the exact text, or else the only row that starts with it as a whole word
// ("Bot1 (away)" matches Bot1; Bot10 does not).
QTreeWidgetItem* findTreeRow(QTreeWidget* tw, const QString& want, QString* why)
{
    QTreeWidgetItem* exact = nullptr;
    QList<QTreeWidgetItem*> prefixed;
    for (QTreeWidgetItemIterator it(tw); *it; ++it) {
        const QString t = (*it)->text(0).trimmed();
        if (t == want) {
            if (!exact)
                exact = *it;
        } else if (t.startsWith(want) && !t.at(want.size()).isLetterOrNumber()) {
            prefixed << *it;
        }
    }
    if (exact)
        return exact;
    if (prefixed.size() == 1)
        return prefixed.first();
    *why = prefixed.isEmpty() ? QStringLiteral("item not found ") + want : QStringLiteral("%1 items start with %2").arg(prefixed.size()).arg(want);
    return nullptr;
}

// the first row with a cell equal to that text
QTreeWidgetItem* findTreeCell(QTreeWidget* tw, const QString& value)
{
    for (QTreeWidgetItemIterator it(tw); *it; ++it)
        for (int col = 0; col < tw->columnCount(); ++col)
            if ((*it)->text(col).trimmed() == value)
                return *it;
    return nullptr;
}

QListWidgetItem* findListRow(QListWidget* lw, const QString& text)
{
    for (int i = 0; i < lw->count(); ++i)
        if (lw->item(i)->text().trimmed() == text)
            return lw->item(i);
    return nullptr;
}

bool itemUsable(Qt::ItemFlags f) { return f.testFlag(Qt::ItemIsEnabled); }

// TeamSpeak's own Quit (Connections > Quit, Ctrl+Q), not inside the DOA Plugin menu
QAction* findQuitAction(const QList<QAction*>& acts)
{
    QAction* byText = nullptr;
    for (QAction* a : acts) {
        if (a->menu()) {
            if (stripAmp(a->text()) == QLatin1String("DOA Plugin"))
                continue;
            if (QAction* f = findQuitAction(a->menu()->actions()))
                return f;
        } else if (a->shortcut() == QKeySequence(static_cast<int>(Qt::CTRL) | static_cast<int>(Qt::Key_Q))) {
            return a;
        } else if (!byText && stripAmp(a->text()).trimmed() == QLatin1String("Quit")) {
            byText = a;
        }
    }
    return byText;
}
}  // namespace

Driver& Driver::instance()
{
    static Driver d;
    return d;
}

void Driver::start(const QString& dir)
{
    dir_ = dir;
    configDir_ = QFileInfo(dir).absolutePath();
    QDir().mkpath(dir_ + "/shots");
    QFile::remove(dir_ + "/out.log");
    stop();  // a second init without an unload must not connect everything twice (its answers go into the new log)
    runtime_ = new QObject;
    QFile cmd(dir_ + "/cmd.txt");
    if (!cmd.exists() && cmd.open(QIODevice::WriteOnly))
        cmd.close();  // created by TeamSpeak's own process, so that TeamSpeak is sure to see the file
    offset_ = cmd.size();  // ignore commands written before this start
    tokenPath_ = dir_ + "/token.txt";
    connect(&timer_, &QTimer::timeout, this, &Driver::poll);
    upTimeout_.setSingleShot(true);
    connect(&upTimeout_, &QTimer::timeout, this, [this] {
        failUp(QStringLiteral("timeout waiting for connections (%1/%2)").arg(established_.size()).arg(upWanted_ + 1));
    });
    timer_.start(250 / waitDivisor);
    qApp->installEventFilter(this);
    for (const char* p : {"doa_updates_url", "doa_links_url"})
        qApp->setProperty(p, kNowhere);
    forgetClosedTabs();
    if (!tabs_.isEmpty())
        publishForeignTabs();
    writeOut(QStringLiteral("READY pid=%1").arg(QCoreApplication::applicationPid()));
}

void Driver::stop()
{
    timer_.stop();
    upTimeout_.stop();
    QObject::disconnect(&timer_, nullptr, this, nullptr);
    QObject::disconnect(&upTimeout_, nullptr, this, nullptr);
    delete runtime_;  // pending timers go now, while this DLL is still loaded
    runtime_ = nullptr;
    // whatever was waiting for one of those timers is over: answer it, and leave nothing "already running"
    const QSet<QString> open = pending_;
    for (const QString& id : open)
        fail(id, QStringLiteral("the testkit was stopped before this command finished"));
    requests_.clear();
    pendingChannels_.clear();
    upId_.clear();
    upFailing_ = false;
    downId_.clear();
    downWaiting_.clear();
    menuId_.clear();
    quitting_ = false;
    if (qApp) {
        qApp->removeEventFilter(this);
        // the test seams must not outlive the testkit (a leftover idle override would put the user away)
        for (const char* p : {"doa_foreign_tabs", "doa_idle_override_secs", "doa_locked_override", "doa_updates_url", "doa_links_url"})
            qApp->setProperty(p, QVariant());
    }
}

void Driver::after(int ms, std::function<void()> fn)
{
    if (!runtime_)
        return;
    auto* t = new QTimer(runtime_);
    t->setSingleShot(true);
    connect(t, &QTimer::timeout, t, [this, t, fn = std::move(fn)] {
        if (settling_)
            return t->start(50);  // later
        const std::function<void()> run = fn;  // a copy: stop() may delete the timer (and this lambda) while run() is in a nested event loop
        Driver* const self = this;
        t->deleteLater();
        ++self->running_;
        run();
        --self->running_;
    });
    t->start(ms);
}

void Driver::settle()
{
    if (settling_ || quitting_)
        return;
    settling_ = true;
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    settling_ = false;
}

void Driver::runDeferred(const QString& id, std::function<void()> action, std::function<void()> result)
{
    auto answered = std::make_shared<bool>(false);
    after(0, [this, id, action, result, answered] {
        after(300, [this, id, answered] {
            if (!*answered) {
                *answered = true;
                ok(id, QStringLiteral("modal"));  // the action is still running: it opened a modal window
            }
        });
        action();
        if (*answered) {
            writeOut(QStringLiteral("DONE %1 (action returned)").arg(id));
            return;
        }
        *answered = true;
        result();
    });
}

QByteArray Driver::returnCode(const QString& id, const QString& okPayload, std::function<void(unsigned, const QString&)> done)
{
    if (pluginId_.isEmpty() || !g_ts3.createReturnCode)
        return {};
    char buf[128] = {};
    g_ts3.createReturnCode(pluginId_.toUtf8().constData(), buf, sizeof buf);
    const QByteArray rc(buf);
    if (rc.isEmpty())
        return {};
    const QString key = QString::fromLatin1(rc);
    requests_.insert(key, PendingRequest{id, okPayload, std::move(done)});
    after(kServerAnswerMs, [this, key] {
        if (!requests_.contains(key))
            return;
        const PendingRequest p = requests_.take(key);
        const QString why = QStringLiteral("no answer from the server in %1 s").arg(kServerAnswerMs / 1000);
        p.done ? p.done(kNoAnswer, why) : fail(p.id, why);
    });
    return rc;
}

void Driver::sent(const QString& id, const QByteArray& rc, unsigned sendError, const QString& okPayload)
{
    if (sendError != ERROR_ok) {
        if (!rc.isEmpty())
            requests_.remove(QString::fromLatin1(rc));
        fail(id, QStringLiteral("error %1").arg(sendError));
    } else if (rc.isEmpty()) {
        ok(id, okPayload);  // no return code: the request was sent, the server's answer is not known
    }
}

bool Driver::onServerError(uint64 sch, unsigned error, const QString& message, const QString& returnCode, const QString& extra)
{
    if (returnCode.isEmpty() || pluginId_.isEmpty() || !returnCode.contains(pluginId_)) {
        // Not an answer to the testkit. TeamSpeak shows it in that tab's chat only, so it is logged here for the test
        // tabs. A return code on a connected tab is another plugin's request: that plugin handles it.
        const bool connected = established_.contains(sch);
        if (error != ERROR_ok && isTestTab(sch) && (returnCode.isEmpty() || !connected)) {
            const QString more = extra.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(extra);
            event(QStringLiteral("SERVER_ERROR sch=%1 err=%2 msg=%3%4").arg(QString::number(sch), QString::number(error), message, more));
            if (!connected)
                connectError_.insert(sch, QStringLiteral("server error %1: %2%3").arg(QString::number(error), message, more));
        }
        return false;
    }
    if (requests_.contains(returnCode)) {
        const PendingRequest p = requests_.take(returnCode);
        if (p.done)
            p.done(error, message);
        else if (error == ERROR_ok)
            ok(p.id, p.okPayload);
        else
            fail(p.id, QStringLiteral("server error %1: %2").arg(error).arg(message));
    }
    return true;  // the testkit's request: TeamSpeak does not print it
}

void Driver::writeOut(const QString& line)
{
    // a lost line is a command without an answer: when another program has the log open for itself, try for a second
    QFile f(dir_ + "/out.log");
    bool open = f.open(QIODevice::Append | QIODevice::Text);
    for (int i = 0; i < 100 && !open && QDir(dir_).exists(); ++i) {
        QThread::msleep(10);
        open = f.open(QIODevice::Append | QIODevice::Text);
    }
    if (open) {
        QTextStream ts(&f);
        ts.setCodec("UTF-8");
        // with the date: e2e.ps1 compares time stamps as text, also across midnight
        ts << QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzz")) << ' ' << oneLine(line) << '\n';
    }
}

void Driver::ok(const QString& id, const QString& payload)
{
    if (pending_.remove(id))
        writeOut(QStringLiteral("OK %1 %2").arg(id, payload));
}
void Driver::fail(const QString& id, const QString& why)
{
    if (pending_.remove(id))
        writeOut(QStringLiteral("FAIL %1 %2").arg(id, why));
}
void Driver::event(const QString& line) { writeOut(QStringLiteral("EVENT ") + line); }

QString Driver::shotPath(const QString& name) const
{
    const QString file = QFileInfo(name.trimmed()).fileName();  // never a folder: "..\x" is "x"
    if (file.isEmpty() || file == QLatin1String(".") || file == QLatin1String(".."))
        return {};
    return dir_ + "/shots/" + file + ".png";
}

void Driver::poll()
{
    if (settling_)
        return;
    forgetClosedTabs();
    QFile f(dir_ + "/cmd.txt");
    if (!f.exists())
        return;
    if (f.size() < offset_)
        offset_ = 0;  // cmd.txt was truncated or recreated: read it from the start
    if (f.size() <= offset_ || !f.open(QIODevice::ReadOnly))
        return;
    f.seek(offset_);
    const QByteArray data = f.readAll();
    const int lastNl = data.lastIndexOf('\n');
    if (lastNl < 0)
        return;
    offset_ += lastNl + 1;
    for (const QByteArray& lineBytes : data.left(lastNl).split('\n')) {
        const QString line = QString::fromUtf8(lineBytes).trimmed();
        if (line.isEmpty())
            continue;
        const QStringList w = words(line);
        const QString id = w.first();
        pending_.insert(id);
        if (w.size() < 2) {
            fail(id, "empty command");
            continue;
        }
        writeOut(QStringLiteral("CMD %1 %2").arg(id, w.at(1)));  // e2e.ps1 "events": the events since this line
        if (quitting_)
            fail(id, "TeamSpeak is quitting");
        else
            run(id, skipWords(line, 1));
    }
}

void Driver::run(const QString& id, const QString& raw)
{
    const QStringList args = words(raw);
    const QString cmd = args.first();
    const QString rest = skipWords(raw, 1);
    if (cmd == "up") cmdUp(id, args.value(1));
    else if (cmd == "down") cmdDown(id);
    else if (cmd == "quit") cmdQuit(id, args.value(1) == "force");
    else if (cmd == "state") cmdState(id);
    else if (cmd == "mkchannel") cmdMkChannel(id, args.mid(1));
    else if (cmd == "ctxmenu" || cmd == "menudump" || cmd == "ctxshot") {
        // ctxmenu channel|client <name> | <menu text>   (" | " separates the item name from the menu text; "TS:<text>" =
        // an item of TeamSpeak's own menu instead of DOA's)
        // ctxshot channel|client <name> | <file>         (screenshots of the DOA Plugin context submenu and, in <file>_menu, of the menu it is in)
        if (args.size() < 3 || (args.at(1) != "channel" && args.at(1) != "client"))
            return fail(id, QStringLiteral("usage: %1 channel|client <name>%2").arg(cmd, cmd == "menudump" ? QString() : QStringLiteral(" | <text>")));
        const QString kind = args.at(1);
        const QString tail = skipWords(rest, 1);
        const QString name = tail.section(" | ", 0, 0).trimmed();
        const QString text = tail.section(" | ", 1).trimmed();
        menuShot_ = cmd == "ctxshot";
        if (menuShot_ && shotPath(text).isEmpty())
            return fail(id, "usage: ctxshot channel|client <name> | <file name>");
        if (cmd == "ctxmenu" && text.isEmpty())
            return fail(id, "usage: ctxmenu channel|client <name> | <menu text>");
        cmdCtxMenu(id, kind, name, text, cmd == "menudump");
    } else if (cmd == "menushot") cmdMenuShot(id, args.value(1, "menu"), skipWords(rest, 1));
    else if (cmd == "clipboard") ok(id, QApplication::clipboard()->text());
    else if (cmd == "playwave") {
        // playwave <path>: TeamSpeak's playWaveFile (UTF-8 path) on the tester's tab; answers its error code
        if (rest.isEmpty() || !tester_)
            return fail(id, "usage: playwave <path> (tester connected)");
        const unsigned e = g_ts3.playWaveFile(tester_, QDir::toNativeSeparators(rest).toUtf8().constData());
        e == ERROR_ok ? ok(id, QStringLiteral("played")) : fail(id, QStringLiteral("error 0x%1").arg(e, 4, 16, QLatin1Char('0')));
    }
    else if (cmd == "doainfo") cmdDoaInfo(id, args.value(1), skipWords(rest, 1));
    else if (cmd == "connect") {
        // connect <address> [nickname] [foreign]: a new tab (default identity, nickname DOA-Extra) connects to that
        // address; "foreign": DOA treats it as someone else's connection (e.g. a ghost of my identity)
        const QString host = args.value(1).startsWith('[') ? args.value(1).section(']', 0, 0) + ']' : args.value(1).section(':', 0, 0);
        if (!isLocalHost(host))
            return fail(id, "connect: only the local test server (127.0.0.1 / localhost / [::1])");
        const QString nick = args.size() >= 3 && args.at(2) != "foreign" ? args.at(2) : QStringLiteral("DOA-Extra");
        unsigned e = ERROR_ok;
        const uint64 sch = connectTab("DOA Extra", args.value(1), nick, {}, kExtra, args.last() == "foreign", &e);
        sch ? ok(id, QString::number(sch)) : fail(id, QStringLiteral("guiConnect error %1").arg(e));
    } else if (cmd == "darkqss") {
        // dev only: a dark style sheet on top of TeamSpeak's (gone after a restart), to check DOA's colours
        qApp->setStyleSheet(qApp->styleSheet() +
                            "\nQWidget { background-color: #111; color: #e6e6e6; }"
                            "\nQMenu { background-color: #161616; color: #e6e6e6; } QMenu::item:selected { background-color: #3a3a46; }"
                            "\nQListWidget::item:selected { background-color: #3a3a46; color: #ffffff; }");
        ok(id);
    } else if (cmd == "disconnect") {
        const uint64 sch = args.value(1).toULongLong();
        if (!isTestTab(sch))
            return fail(id, "disconnect: not a testkit tab");
        const unsigned e = g_ts3.stopConnection(sch, "bye");
        e == ERROR_ok ? ok(id) : fail(id, QStringLiteral("error %1").arg(e));
    }
    else if (cmd == "topmenu") cmdTopMenu(id, rest);
    else if (cmd == "tsmenu") cmdTsMenu(id, rest);
    else if (cmd == "dialog") cmdDialog(id, rest);
    else if (cmd == "shot") cmdShot(id, args.value(1, "shot"));
    else if (cmd == "chat") cmdChat(id, rest);
    else if (cmd == "chattext") cmdChatText(id, args.value(1, "20").toInt());
    else if (cmd == "tab") cmdTab(id);
    else if (cmd == "treeselect") cmdTreeSelect(id, rest);
    else if (cmd == "copyfile") cmdFile(id, true, rest);
    else if (cmd == "delfile") cmdFile(id, false, rest);
    else if (cmd == "infotext") {
        // dev: the text of TeamSpeak's info panel
        QMainWindow* mw = mainWindow();
        QString text;
        if (mw)
            for (QTextEdit* t : mw->findChildren<QTextEdit*>(QStringLiteral("InfoFrame")))
                if (t->isVisible())
                    text = t->toPlainText();
        ok(id, text.left(3000).simplified());
    }
    else if (cmd == "qssinfo") {
        // dev: how TeamSpeak applies its style (stylesheet size/start, "styles" search paths, chat browsers)
        QStringList out;
        const QString qss = qApp->styleSheet();
        out << QStringLiteral("app qss %1 chars: %2").arg(qss.size()).arg(qss.left(160).simplified());
        out << QStringLiteral("styles paths: %1").arg(QDir::searchPaths(QStringLiteral("styles")).join(QStringLiteral(" ; ")));
        out << QStringLiteral("style: %1").arg(QLatin1String(qApp->style()->metaObject()->className()));
        int browsers = 0;
        QString docCss;
        for (QWidget* w : QApplication::allWidgets())
            if (auto* tb = qobject_cast<QTextEdit*>(w)) {
                ++browsers;
                if (docCss.isEmpty() && !tb->document()->defaultStyleSheet().isEmpty())
                    docCss = QStringLiteral("%1 '%2': %3 chars: %4")
                                 .arg(QLatin1String(tb->metaObject()->className()), tb->objectName())
                                 .arg(tb->document()->defaultStyleSheet().size())
                                 .arg(tb->document()->defaultStyleSheet().left(120).simplified());
            }
        out << QStringLiteral("text edits %1; first with a document style sheet: %2").arg(browsers).arg(docCss);
        ok(id, out.join(QStringLiteral(" | ")));
    }
    else if (cmd == "tabbars") {
        // dev: the tab bars and close buttons with the properties a style sheet can leave behind, as sorted "count x look"
        QMap<QString, int> looks;
        for (QWidget* w : QApplication::allWidgets()) {
            if (auto* bar = qobject_cast<QTabBar*>(w)) {
                const auto* tabs = qobject_cast<QTabWidget*>(bar->parentWidget());
                ++looks[QStringLiteral("%1 in %2: document %3 base %4").arg(QLatin1String(bar->metaObject()->className()),
                                                                           QLatin1String(bar->parentWidget() ? bar->parentWidget()->metaObject()->className() : "-"))
                            .arg(tabs && tabs->documentMode()).arg(bar->drawBase())];
            } else if (w->inherits("ImprovedTabBarCloseButton")) {
                const QSize s = qobject_cast<QAbstractButton*>(w) ? qobject_cast<QAbstractButton*>(w)->iconSize() : QSize();
                ++looks[QStringLiteral("close button: icon %1x%2").arg(s.width()).arg(s.height())];
            }
        }
        QStringList out;
        for (auto it = looks.cbegin(); it != looks.cend(); ++it)
            out << QStringLiteral("%1 x %2").arg(it.value()).arg(it.key());
        ok(id, out.join(QStringLiteral(" | ")));
    }
    else if (cmd == "idle") {
        // idle <seconds>|off: what DOA's Away module sees instead of the real keyboard/mouse idle time
        const QString v = args.value(1);
        bool num = false;
        const int secs = v.toInt(&num);
        if (v == "off")
            qApp->setProperty("doa_idle_override_secs", QVariant());
        else if (num && secs >= 0)
            qApp->setProperty("doa_idle_override_secs", QVariant(secs));
        else
            return fail(id, "usage: idle <seconds>|off");
        ok(id);
    }
    else if (cmd == "locked") {
        // locked on|off: "on" = DOA's Away module sees a locked workstation; "off" = the real lock state again
        const QString v = args.value(1);
        if (v == "on")
            qApp->setProperty("doa_locked_override", QVariant(true));
        else if (v == "off")
            qApp->setProperty("doa_locked_override", QVariant());
        else
            return fail(id, "usage: locked on|off");
        ok(id);
    }
    else if (cmd == "updates") {
        // updates <url>|off: where DOA asks for its newest version instead of GitHub (off: nowhere)
        if (args.size() != 2)
            return fail(id, "usage: updates <url>|off");
        qApp->setProperty("doa_updates_url", args.at(1) == "off" ? kNowhere : args.at(1));
        ok(id);
    }
    else if (cmd == "links") {
        // links <url>|off: where DOA asks for the project's links instead of https://yamakoglu.com/r/ (off: nowhere)
        if (args.size() != 2)
            return fail(id, "usage: links <url>|off");
        qApp->setProperty("doa_links_url", args.at(1) == "off" ? kNowhere : args.at(1));
        ok(id);
    }
    else if (cmd == "treeclick") {
        // treeclick client|channel|server <name> [ctrl]: a left click on that row (Ctrl held with "ctrl")
        if (args.size() < 3 || (args.at(1) != "channel" && args.at(1) != "client" && args.at(1) != "server"))
            return fail(id, "usage: treeclick client|channel|server <name> [ctrl]");
        const bool ctrl = args.size() >= 4 && args.last() == "ctrl";
        QString name = rest.mid(args.at(1).size()).trimmed();
        if (ctrl)
            name = name.left(name.size() - 4).trimmed();
        cmdTreeClick(id, args.at(1), name, ctrl);
    }
    else if (cmd == "treepos") {
        // treepos client|channel <name>: the screen position of that row (for mousedrag.ps1)
        if (args.size() < 3 || (args.at(1) != "channel" && args.at(1) != "client"))
            return fail(id, "usage: treepos client|channel <name>");
        cmdTreePos(id, args.at(1), rest.mid(args.at(1).size()).trimmed());
    }
    else if (cmd == "as") {
        // as <nick> join <channel…> | move <targetNick> <channel…> | poke <targetNick> <text…> | msg <targetNick> <text…>
        //   | chanmsg <text…> | nick <new nick…> | badges <value> | record on|off
        // Server requests are answered when the server answers (not when they are sent).
        if (args.size() < 3)
            return fail(id, "usage: as <nick> <join|move|poke|msg|chanmsg|nick|badges|record> …");
        uint64 sch = 0;
        QList<uint64> all = bots_.values();
        all << tester_;
        for (uint64 s : all)
            if (s && established_.contains(s) && nickOf(s) == args.at(1))
                sch = s;
        if (!sch)
            return fail(id, "no connection with nickname " + args.at(1));
        auto channelByName = [sch](const QString& name) -> uint64 {
            uint64* cids = nullptr;
            uint64 found = 0;
            if (g_ts3.getChannelList(sch, &cids) == ERROR_ok) {
                for (uint64* p = cids; *p; ++p) {
                    char* n = nullptr;
                    g_ts3.getChannelVariableAsString(sch, *p, CHANNEL_NAME, &n);
                    if (str(n) == name)
                        found = *p;
                }
                g_ts3.freeMemory(cids);
            }
            return found;
        };
        auto clientByNick = [sch](const QString& nick) -> anyID {
            anyID* ids = nullptr;
            anyID found = 0;
            if (g_ts3.getClientList(sch, &ids) == ERROR_ok) {
                for (anyID* p = ids; *p; ++p) {
                    char* n = nullptr;
                    g_ts3.getClientVariableAsString(sch, *p, CLIENT_NICKNAME, &n);
                    if (str(n) == nick)
                        found = *p;
                }
                g_ts3.freeMemory(ids);
            }
            return found;
        };
        anyID me = 0;
        g_ts3.getClientID(sch, &me);
        const QString sub = args.at(2);
        if (sub == "join" && args.size() >= 4) {
            const uint64 cid = channelByName(skipWords(rest, 2));
            if (!cid)
                return fail(id, "channel not found");
            const QByteArray rc = returnCode(id);
            sent(id, rc, g_ts3.requestClientMove(sch, me, cid, "", rcp(rc)));
        } else if (sub == "move" && args.size() >= 5) {
            const anyID target = clientByNick(args.at(3));
            const uint64 cid = channelByName(skipWords(rest, 3));
            if (!target || !cid)
                return fail(id, "target or channel not found");
            const QByteArray rc = returnCode(id);
            sent(id, rc, g_ts3.requestClientMove(sch, target, cid, "", rcp(rc)));
        } else if ((sub == "poke" || sub == "msg") && args.size() >= 4) {
            const anyID target = clientByNick(args.at(3));
            if (!target)
                return fail(id, "target not found");
            const QByteArray text = skipWords(rest, 3).toUtf8();
            const QByteArray rc = returnCode(id);
            sent(id, rc, sub == "poke" ? g_ts3.requestClientPoke(sch, target, text.constData(), rcp(rc))
                                       : g_ts3.requestSendPrivateTextMsg(sch, text.constData(), target, rcp(rc)));
        } else if (sub == "chanmsg" && args.size() >= 4) {
            uint64 cid = 0;
            g_ts3.getChannelOfClient(sch, me, &cid);
            const QByteArray rc = returnCode(id);
            sent(id, rc, g_ts3.requestSendChannelTextMsg(sch, skipWords(rest, 2).toUtf8().constData(), cid, rcp(rc)));
        } else if ((sub == "nick" || sub == "badges") && args.size() >= 4) {
            // as <bot> nick <new nickname>: the bot renames itself
            // as <bot> badges <value>: the bot sets its own CLIENT_BADGES ("overwolf=0:badges=<uuid>,...")
            const QByteArray value = (sub == "nick" ? skipWords(rest, 2) : args.at(3)).toUtf8();
            const unsigned e = g_ts3.setClientSelfVariableAsString(sch, sub == "nick" ? CLIENT_NICKNAME : CLIENT_BADGES, value.constData());
            if (e != ERROR_ok)
                return fail(id, QStringLiteral("error %1").arg(e));
            const QByteArray rc = returnCode(id);
            sent(id, rc, g_ts3.flushClientSelfUpdates(sch, rcp(rc)));
        } else if (sub == "record" && args.size() >= 4 && (args.at(3) == "on" || args.at(3) == "off")) {
            // as <bot> record on|off: the bot starts/stops recording (others see "is recording")
            const unsigned e = args.at(3) == "on" ? g_ts3.startVoiceRecording(sch) : g_ts3.stopVoiceRecording(sch);
            e == ERROR_ok ? ok(id) : fail(id, QStringLiteral("error %1").arg(e));
        } else {
            fail(id, "unknown or incomplete as-command: " + args.mid(2).join(' '));
        }
    } else if (cmd == "windows") {
        QStringList out;
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->isVisible() && !qobject_cast<QMenu*>(w))
                out << QStringLiteral("%1 '%2' title='%3'").arg(w->metaObject()->className(), w->objectName(), w->windowTitle());
        ok(id, out.join(" | "));
    } else if (cmd == "widgets") {
        // widgets <window class or objectName>: lists child widgets (class:objectName:text)
        QWidget* w = nullptr;
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->isVisible() && (t->objectName() == args.value(1) || QString(t->metaObject()->className()) == args.value(1)))
                w = t;
        if (!w)
            return fail(id, "window not found");
        QStringList out;
        for (QWidget* c : w->findChildren<QWidget*>()) {
            if (!c->isVisible())
                continue;
            QString text = c->property("text").toString();
            if (auto* le = qobject_cast<QLineEdit*>(c)) text = le->text();
            out << QStringLiteral("%1:%2:%3").arg(c->metaObject()->className(), c->objectName(), text.left(30));
        }
        ok(id, out.join(" ; "));
    } else if (cmd == "menubar") {
        QStringList out;
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* m = qobject_cast<QMainWindow*>(w)) {
                QStringList acts;
                for (QAction* a : m->menuBar()->actions())
                    acts << stripAmp(a->text()) + (a->menu() ? QStringLiteral("(%1)").arg(a->menu()->actions().size()) : QString());
                out << QStringLiteral("%1 visible=%2: %3").arg(m->metaObject()->className()).arg(m->isVisible()).arg(acts.join(','));
            }
        ok(id, out.join(" | "));
    }
    else fail(id, "unknown command " + cmd);
}

// ---------------------------------------------------------------- files
void Driver::cmdFile(const QString& id, bool copy, const QString& rest)
{
    // dev: copyfile <src> | <dst>, delfile <path>: done by TeamSpeak's own process, so that TeamSpeak is sure to see
    // the files. Writes and deletes only inside the testkit folder, DOA's data folder and TeamSpeak's "styles" folder:
    // never TeamSpeak's settings, identities or other plugins.
    QString moved;  // DOA's data folder of this session (TeamSpeak started with --doa-data=<folder>)
    for (const QString& a : QCoreApplication::arguments())
        if (a.startsWith(QLatin1String("--doa-data=")))
            moved = QDir::fromNativeSeparators(a.section(QLatin1Char('='), 1));
    const QStringList roots = {dir_, moved.isEmpty() ? configDir_ + "/doa-plugin" : moved, configDir_ + "/styles"};
    auto allowed = [&roots](const QString& path) {
        if (!QDir::isAbsolutePath(path))
            return false;
        const QString abs = QDir::cleanPath(QDir::fromNativeSeparators(path));
        return std::any_of(roots.begin(), roots.end(), [&abs](const QString& r) {
            return abs.startsWith(QDir::cleanPath(QDir::fromNativeSeparators(r)) + '/', Qt::CaseInsensitive);
        });
    };
    const QString where = QStringLiteral(" (allowed: %1)").arg(roots.join(QStringLiteral(", ")));
    if (!copy) {
        const QString path = rest.trimmed();
        if (!allowed(path))
            return fail(id, "delfile: not an allowed path" + where);
        if (!QFileInfo(path).isFile())
            return fail(id, "delfile: no such file");
        QFile::remove(path) ? ok(id, QStringLiteral("removed")) : fail(id, "delfile: not removed");
        return;
    }
    const QStringList parts = rest.split(QStringLiteral(" | "));
    if (parts.size() != 2)
        return fail(id, "usage: copyfile <src> | <dst>");
    const QString src = parts.at(0).trimmed();
    const QString dst = parts.at(1).trimmed();
    if (!allowed(dst))
        return fail(id, "copyfile: destination not allowed" + where);
    if (!QFileInfo(src).isFile())
        return fail(id, "copyfile: no such source file");
    auto clean = [](const QString& p) { return QDir::cleanPath(QFileInfo(QDir::fromNativeSeparators(p)).absoluteFilePath()); };
    const QString real = QFileInfo(dst).canonicalFilePath();  // empty while dst does not exist
    if (clean(src).compare(clean(dst), Qt::CaseInsensitive) == 0 || (!real.isEmpty() && real.compare(QFileInfo(src).canonicalFilePath(), Qt::CaseInsensitive) == 0))
        return fail(id, "copyfile: source and destination are the same file");
    QDir().mkpath(QFileInfo(dst).absolutePath());
    const QString fresh = dst + QStringLiteral(".testkit-new");  // a failed copy leaves the old file alone
    QFile::remove(fresh);
    if (!QFile::copy(src, fresh)) {
        QFile::remove(fresh);
        return fail(id, "copyfile: copy failed");
    }
    if ((QFile::exists(dst) && !QFile::remove(dst)) || !QFile::rename(fresh, dst)) {
        QFile::remove(fresh);
        return fail(id, "copyfile: copy failed (the destination cannot be replaced)");
    }
    ok(id, QStringLiteral("copied"));
}

// ---------------------------------------------------------------- connections
QString Driver::nickOf(uint64 sch) const
{
    char* n = nullptr;
    if (g_ts3.getClientSelfVariableAsString(sch, CLIENT_NICKNAME, &n) == ERROR_ok)
        return str(n);
    return {};
}

void Driver::failUp(const QString& why)
{
    upTimeout_.stop();
    upFailing_ = false;
    if (!upId_.isEmpty()) {
        const QString id = upId_;
        upId_.clear();
        fail(id, why);
    }
}

uint64 Driver::connectTab(const char* label, const QString& address, const QString& nick, const QString& identity, int role, bool foreign, unsigned* error)
{
    uint64 sch = 0;
    *error = g_ts3.guiConnect(PLUGIN_CONNECT_TAB_NEW, label, address.toUtf8().constData(), "", nick.toUtf8().constData(), "", "", "", "", "", "", identity.toUtf8().constData(), "", "", &sch);
    if (*error != ERROR_ok || !sch)
        return 0;
    Tab t;
    t.role = role;
    t.foreign = foreign;
    tabs_.insert(sch, t);
    if (foreign)
        publishForeignTabs();
    return sch;
}

void Driver::forgetTab(uint64 sch)
{
    const bool foreign = tabs_.take(sch).foreign;
    bots_.remove(sch);
    established_.remove(sch);
    connectError_.remove(sch);
    if (tester_ == sch)
        tester_ = 0;
    if (foreign)
        publishForeignTabs();
}

bool Driver::mayClose(uint64 sch) const
{
    int st = STATUS_DISCONNECTED;
    return tabs_.value(sch, Tab{kExtra, false}).live || g_ts3.getConnectionStatus(sch, &st) != ERROR_ok || st == STATUS_DISCONNECTED;
}

// A tab that is gone from TeamSpeak's list was closed: its number must not stand for a tab the user opens later.
void Driver::forgetClosedTabs()
{
    uint64* list = nullptr;
    if (tabs_.isEmpty() || g_ts3.getServerConnectionHandlerList(&list) != ERROR_ok || !list)
        return;
    QSet<uint64> open;
    for (const uint64* p = list; *p; ++p)
        open.insert(*p);
    g_ts3.freeMemory(list);
    const QList<uint64> mine = tabs_.keys();
    for (uint64 sch : mine) {
        if (open.contains(sch))
            tabs_[sch].listed = true;
        else if (tabs_.value(sch).listed)  // otherwise it was opened just now
            forgetTab(sch);
    }
}

void Driver::closeTabs(const QSet<uint64>& which)
{
    QMainWindow* mw = mainWindow();
    if (!mw || which.isEmpty() || quitting_)
        return;
    for (QTabWidget* tw : mw->findChildren<QTabWidget*>()) {
        if (QString(tw->metaObject()->className()) != "ServerViewManager")
            continue;
        const QPointer<QWidget> shown = tw->currentWidget();
        int left = tw->count();
        for (int i = tw->count() - 1; i >= 0 && left > 1; --i) {  // never TeamSpeak's last tab
            if (i >= tw->count())
                continue;
            tw->setCurrentIndex(i);
            settle();
            if (tw->currentIndex() != i || !which.contains(g_ts3.getCurrentServerConnectionHandlerID()))
                continue;
            emit tw->tabCloseRequested(i);
            --left;
        }
        if (shown && tw->indexOf(shown) >= 0)
            tw->setCurrentWidget(shown);
    }
}

void Driver::cmdUp(const QString& id, const QString& count)
{
    bool num = true;
    const int bots = count.isEmpty() ? 3 : count.toInt(&num);
    if (!num || bots < 0 || bots > kMaxBots)
        return fail(id, QStringLiteral("usage: up [0..%1] (only the DOA Test Bot 1..%1 identities exist)").arg(kMaxBots));
    if (!upId_.isEmpty())
        return fail(id, "up already running");
    if (!downId_.isEmpty())
        return fail(id, "down still running");
    upId_ = id;
    upFailing_ = false;
    upWanted_ = bots;
    upTimeout_.start(30000);
    after(0, [this, id] {
        if (upId_ != id)
            return;
        // the tabs of a tester or bot whose connection is gone are closed first (a "connect" tab stays until "down")
        QSet<uint64> dead;
        for (auto it = tabs_.cbegin(); it != tabs_.cend(); ++it)
            if (it->role != kExtra && it.key() != tester_ && !bots_.contains(it.key()) && mayClose(it.key()))
                dead.insert(it.key());
        closeTabs(dead);
        forgetClosedTabs();
        if (tester_ != 0)
            return finishUpIfReady();  // connected or still connecting (a second tester tab would be one too many)
        unsigned e = ERROR_ok;
        tester_ = connectTab("DOA Test", "127.0.0.1:9987", "DOA-Tester", {}, kTester, false, &e);
        if (!tester_)
            failUp(QStringLiteral("guiConnect error %1 (tester)").arg(e));
    });
}

void Driver::onConnectStatus(uint64 sch, int status, unsigned err)
{
    if (status == STATUS_DISCONNECTED) {
        const bool known = established_.remove(sch);
        if (known)
            event(QStringLiteral("DISCONNECTED sch=%1 err=%2").arg(sch).arg(err));
        if (!upId_.isEmpty() && !upFailing_ && (sch == tester_ || bots_.contains(sch))) {
            upFailing_ = true;
            const QString who = sch == tester_ ? QStringLiteral("the tester") : QStringLiteral("Bot%1").arg(tabs_.value(sch).role);
            after(500 / waitDivisor, [this, id = upId_, sch, who, err] {  // the server's reason is an event of its own
                if (upId_ != id)
                    return;
                const QString reason = connectError_.value(sch);
                failUp(QStringLiteral("%1 disconnected (error %2)%3").arg(who, QString::number(err), reason.isEmpty() ? QString() : QStringLiteral(": ") + reason));
            });
        }
        // the tab stays in tabs_: it is still open
        if (tabs_.contains(sch))
            tabs_[sch].live = false;
        bots_.remove(sch);
        if (sch == tester_)
            tester_ = 0;
        // "down": close the tabs once every testkit connection is gone (not inside TeamSpeak's own callback)
        if (!downId_.isEmpty() && downWaiting_.remove(sch) && downWaiting_.isEmpty())
            after(500 / waitDivisor, [this, id = downId_] {
                if (downId_ == id)
                    finishDown();
            });
        return;
    }
    if (!tabs_.contains(sch))
        return;
    if (!tabs_.value(sch).live) {
        // a leftover tab connects again: TeamSpeak by itself, or the user took it for a real server
        bool known = false;
        const bool local = connectedLocally(sch, &known);
        if (!local && (known || status == STATUS_CONNECTION_ESTABLISHED))
            return forgetTab(sch);
        if (!local)
            return;  // TeamSpeak does not tell the host yet
        Tab& t = tabs_[sch];
        t.live = true;
        connectError_.remove(sch);
        if (t.role == kTester && !tester_)
            tester_ = sch;
        else if (t.role > kTester && std::none_of(bots_.cbegin(), bots_.cend(), [&](uint64 b) { return tabs_.value(b).role == t.role; }))
            bots_.insert(sch);
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || (sch != tester_ && !bots_.contains(sch)))
        return;
    established_.insert(sch);
    if (sch == tester_) {
        QFile tok(tokenPath_);
        if (tok.open(QIODevice::ReadOnly)) {
            const QByteArray t = tok.readAll().trimmed();
            if (!t.isEmpty())
                g_ts3.privilegeKeyUse(sch, t.constData(), nullptr);
            tok.close();
            tok.remove();  // a privilege key works once
        }
    } else {
        g_ts3.setClientSelfVariableAsInt(sch, CLIENT_INPUT_MUTED, 1);
        g_ts3.setClientSelfVariableAsInt(sch, CLIENT_OUTPUT_MUTED, 1);
        g_ts3.flushClientSelfUpdates(sch, nullptr);
    }
    finishUpIfReady();
}

// DOA Plugin treats these tabs as strangers (test seam): bots are other people, not my own tabs.
void Driver::publishForeignTabs()
{
    QVariantList tabs;
    for (auto it = tabs_.cbegin(); it != tabs_.cend(); ++it)
        if (it->foreign)
            tabs << QVariant::fromValue<qulonglong>(it.key());
    qApp->setProperty("doa_foreign_tabs", tabs);
}

void Driver::finishUpIfReady()
{
    if (upId_.isEmpty() || upFailing_ || tester_ == 0 || !established_.contains(tester_))
        return;
    QSet<int> used;
    int have = 0;
    for (uint64 b : std::as_const(bots_)) {
        used.insert(tabs_.value(b).role);
        if (established_.contains(b))
            ++have;
    }
    int pending = static_cast<int>(bots_.size()) - have;
    while (have + pending < upWanted_) {
        int n = 1;  // smallest bot number not in use (a kicked bot comes back with its own identity)
        while (used.contains(n))
            ++n;
        if (n > kMaxBots)
            return failUp(QStringLiteral("no free test identity for another bot (Bot1..Bot%1 in use)").arg(kMaxBots));
        const QString nick = QStringLiteral("Bot%1").arg(n);
        unsigned e = ERROR_ok;
        const uint64 sch = connectTab("DOA Test", "127.0.0.1:9987", nick, QStringLiteral("DOA Test Bot %1").arg(n), n, true, &e);
        if (!sch)
            return failUp(QStringLiteral("guiConnect error %1 (%2)").arg(e).arg(nick));
        bots_.insert(sch);
        used.insert(n);
        ++pending;
    }
    if (have >= upWanted_) {
        const QString id = upId_;
        upId_.clear();
        upTimeout_.stop();
        after(1500 / waitDivisor, [this, id] {
            activateTesterTab();
            ok(id, QStringLiteral("tester=%1 bots=%2").arg(tester_).arg(bots_.size()));
        });
    }
}

void Driver::cmdDown(const QString& id)
{
    if (!downId_.isEmpty())
        return fail(id, "down already running");
    failUp(QStringLiteral("cancelled by down"));
    downWaiting_.clear();
    const QList<uint64> mine = tabs_.keys();
    for (uint64 sch : mine) {
        int st = STATUS_DISCONNECTED;
        if (tabs_.value(sch).live && g_ts3.getConnectionStatus(sch, &st) == ERROR_ok && st != STATUS_DISCONNECTED && g_ts3.stopConnection(sch, "bye") == ERROR_ok)
            downWaiting_.insert(sch);
    }
    downId_ = id;
    // at once when nothing is connected; otherwise the last disconnect finishes it, at the latest after 10 s
    after(downWaiting_.isEmpty() ? 0 : 10000, [this, id] {
        if (downId_ == id)
            finishDown();
    });
}

void Driver::finishDown()
{
    const QString id = downId_;
    const int left = static_cast<int>(downWaiting_.size());
    downId_.clear();
    downWaiting_.clear();
    bots_.clear();
    established_.clear();
    tester_ = 0;
    QSet<uint64> mine;  // only the testkit's own tabs (never a real server tab of the user)
    for (auto it = tabs_.cbegin(); it != tabs_.cend(); ++it)
        if (mayClose(it.key()))
            mine.insert(it.key());
    closeTabs(mine);
    forgetClosedTabs();
    left == 0 ? ok(id) : fail(id, QStringLiteral("%1 connection(s) did not report a disconnect in 10 s; their tabs were closed anyway").arg(left));
}

void Driver::cmdQuit(const QString& id, bool force)
{
    // quit [force]: TeamSpeak quits as a user quits it (Ctrl+Q): plugins shut down, settings are saved. Refused while a
    // tab the testkit did not open is connected to a server on another machine, or a modal window is open that neither
    // DOA nor the testkit opened, unless "force".
    int real = 0;
    uint64* list = nullptr;
    if (g_ts3.getServerConnectionHandlerList(&list) == ERROR_ok && list) {
        for (uint64* p = list; *p; ++p)
            real += isRealServer(*p);
        g_ts3.freeMemory(list);
    }
    if (real && !force)
        return fail(id, QStringLiteral("%1 real server connection(s) open; \"quit force\" quits anyway").arg(real));
    quitWhenClear(id, force, 25, 0);
}

// TeamSpeak unloads this DLL while it quits: an action of the testkit that is still on the stack (it opened a modal
// window) would return into nothing. So the open windows are cancelled first, the topmost one at a time, and Quit is
// queued once everything has returned. ownFrames: after() callbacks on the stack that belong to this function.
void Driver::quitWhenClear(const QString& id, bool force, int tries, int ownFrames)
{
    QWidget* const modal = QApplication::activeModalWidget();
    QWidget* const popup = QApplication::activePopupWidget();
    const bool busy = running_ > ownFrames;
    if (modal && !busy && !force && !modal->objectName().startsWith(QLatin1String("doa_")))
        return fail(id, QStringLiteral("the modal window %1 is open: close it first (\"quit force\" closes it)").arg(describe(modal)));
    if ((modal || popup || busy) && tries > 0) {
        after(200, [this, id, force, tries] { quitWhenClear(id, force, tries - 1, 1); });  // first: close() may ask something in a modal window
        if (popup)
            popup->close();
        else if (modal)
            modal->close();
        return;
    }
    if ((modal || busy) && !force)
        return fail(id, modal ? QStringLiteral("the modal window %1 does not close; \"quit force\" quits anyway").arg(describe(modal))
                              : QStringLiteral("an action of the testkit is still running; \"quit force\" quits anyway"));
    QMainWindow* mw = mainWindow();
    QAction* quit = mw ? findQuitAction(mw->menuBar()->actions()) : nullptr;
    ok(id, quit ? QStringLiteral("quitting (TeamSpeak's Quit)") : QStringLiteral("quitting (QApplication::quit)"));
    quitting_ = true;  // nothing that could run the queued Quit inside one of the testkit's own calls
    after(10000, [this] { quitting_ = false; });  // TeamSpeak did not quit (someone answered "No")
    // Queued by name: no code of the testkit may be on the stack when it runs.
    if (quit)
        QMetaObject::invokeMethod(quit, "trigger", Qt::QueuedConnection);
    else
        QMetaObject::invokeMethod(qApp, "quit", Qt::QueuedConnection);
}

bool Driver::activateTesterTab()
{
    QMainWindow* mw = mainWindow();
    if (!mw || !tester_)
        return false;
    for (QTabWidget* tw : mw->findChildren<QTabWidget*>()) {
        if (QString(tw->metaObject()->className()) != "ServerViewManager")
            continue;
        for (int i = 0; i < tw->count(); ++i) {
            tw->setCurrentIndex(i);
            settle();
            if (g_ts3.getCurrentServerConnectionHandlerID() == tester_)
                return true;
        }
    }
    return false;
}

void Driver::cmdTab(const QString& id) { activateTesterTab() ? ok(id) : fail(id, "tester tab not found"); }

void Driver::cmdTreeSelect(const QString& id, const QString& names)
{
    QTreeView* tv = testerTree();
    if (!tv || !tv->selectionModel())
        return fail(id, "tester tree not found");
    if (const QString why = blocked(tv); !why.isEmpty())
        return fail(id, why);
    tv->expandAll();
    // Clicks, as a user selects: TeamSpeak's TreeViewSelectionModel ignores programmatic select() calls.
    bool firstClick = true;
    for (const QString& n : names.split(',', Qt::SkipEmptyParts)) {
        const QModelIndex idx = findItem(tv->model(), {}, 2, n.trimmed());
        if (!idx.isValid())
            return fail(id, "client not found: " + n.trimmed());
        tv->scrollTo(idx);
        const QPoint p = tv->visualRect(idx).center();
        if (tv->visualRect(idx).isEmpty())
            return fail(id, "client not shown in the tree: " + n.trimmed());
        const Qt::KeyboardModifiers mods = firstClick ? Qt::NoModifier : Qt::ControlModifier;
        firstClick = false;
        QMouseEvent press(QEvent::MouseButtonPress, p, tv->viewport()->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, mods);
        QApplication::sendEvent(tv->viewport(), &press);
        QMouseEvent release(QEvent::MouseButtonRelease, p, tv->viewport()->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, mods);
        QApplication::sendEvent(tv->viewport(), &release);
    }
    QStringList sel;
    for (const QModelIndex& i : tv->selectionModel()->selectedIndexes())
        sel << i.data(kRoleName).toString();
    ok(id, QStringLiteral("selected: %1").arg(sel.join(',')));
}

void Driver::cmdTreeClick(const QString& id, const QString& kind, const QString& name, bool ctrl)
{
    QTreeView* tv = testerTree();
    if (!tv || !tv->selectionModel())
        return fail(id, "tester tree not found");
    if (const QString why = blocked(tv); !why.isEmpty())
        return fail(id, why);
    tv->expandAll();  // a collapsed row has no position: the click would land at (0,0)
    const QModelIndex idx = findItem(tv->model(), {}, kind == "server" ? 0 : kind == "channel" ? 1 : 2, name);
    if (!idx.isValid())
        return fail(id, "item not found: " + name);
    tv->scrollTo(idx);
    if (tv->visualRect(idx).isEmpty())
        return fail(id, "item not shown in the tree: " + name);
    const QPoint p = tv->visualRect(idx).center();
    const Qt::KeyboardModifiers mods = ctrl ? Qt::ControlModifier : Qt::NoModifier;
    QMouseEvent press(QEvent::MouseButtonPress, p, tv->viewport()->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, mods);
    QApplication::sendEvent(tv->viewport(), &press);
    QMouseEvent release(QEvent::MouseButtonRelease, p, tv->viewport()->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, mods);
    QApplication::sendEvent(tv->viewport(), &release);
    QStringList sel;
    for (const QModelIndex& i : tv->selectionModel()->selectedIndexes())
        sel << i.data(kRoleName).toString();
    ok(id, QStringLiteral("selected: %1").arg(sel.join(',')));
}

void Driver::cmdTreePos(const QString& id, const QString& kind, const QString& name)
{
    QTreeView* tv = testerTree();
    if (!tv)
        return fail(id, "tester tree not found");
    tv->expandAll();
    const QModelIndex idx = findItem(tv->model(), {}, kind == "channel" ? 1 : 2, name);
    if (!idx.isValid())
        return fail(id, "item not found: " + name);
    tv->scrollTo(idx);
    if (tv->visualRect(idx).isEmpty())
        return fail(id, "item not shown in the tree: " + name);
    const QPoint g = tv->viewport()->mapToGlobal(tv->visualRect(idx).center());
    ok(id, QStringLiteral("%1 %2").arg(g.x()).arg(g.y()));
}

QTreeView* Driver::testerTree()
{
    if (!activateTesterTab())
        return nullptr;
    QMainWindow* mw = mainWindow();
    for (QTreeView* t : mw->findChildren<QTreeView*>("ServerTreeView"))
        if (t->isVisible())
            return t;
    return nullptr;
}

// ---------------------------------------------------------------- state
void Driver::cmdState(const QString& id)
{
    const uint64 sch = tester_;
    if (!sch || !established_.contains(sch))
        return fail(id, "not up (the tester is not connected)");
    QJsonObject root;
    anyID me = 0;
    g_ts3.getClientID(sch, &me);
    root["tester"] = static_cast<double>(sch);
    root["me"] = me;
    QJsonArray channels;
    uint64* cids = nullptr;
    if (g_ts3.getChannelList(sch, &cids) == ERROR_ok) {
        for (uint64* p = cids; *p; ++p) {
            char* name = nullptr;
            g_ts3.getChannelVariableAsString(sch, *p, CHANNEL_NAME, &name);
            uint64 parent = 0;
            g_ts3.getParentChannelOfChannel(sch, *p, &parent);
            int pw = 0, def = 0;
            g_ts3.getChannelVariableAsInt(sch, *p, CHANNEL_FLAG_PASSWORD, &pw);
            g_ts3.getChannelVariableAsInt(sch, *p, CHANNEL_FLAG_DEFAULT, &def);
            channels.append(QJsonObject{{"id", static_cast<double>(*p)}, {"name", str(name)}, {"parent", static_cast<double>(parent)}, {"password", pw}, {"default", def}});
        }
        g_ts3.freeMemory(cids);
    }
    root["channels"] = channels;
    QJsonArray clients;
    anyID* ids = nullptr;
    if (g_ts3.getClientList(sch, &ids) == ERROR_ok) {
        for (anyID* p = ids; *p; ++p) {
            char *nick = nullptr, *uid = nullptr, *sg = nullptr;
            g_ts3.getClientVariableAsString(sch, *p, CLIENT_NICKNAME, &nick);
            g_ts3.getClientVariableAsString(sch, *p, CLIENT_UNIQUE_IDENTIFIER, &uid);
            g_ts3.getClientVariableAsString(sch, *p, CLIENT_SERVERGROUPS, &sg);
            uint64 cid = 0, cg = 0;
            g_ts3.getChannelOfClient(sch, *p, &cid);
            g_ts3.getClientVariableAsUInt64(sch, *p, CLIENT_CHANNEL_GROUP_ID, &cg);
            auto number = [sch, p](size_t variable) {
                int v = 0;
                g_ts3.getClientVariableAsInt(sch, *p, variable, &v);
                return v;
            };
            char* awayMessage = nullptr;
            g_ts3.getClientVariableAsString(sch, *p, CLIENT_AWAY_MESSAGE, &awayMessage);
            // "muted": muted by me (locally); "micMuted"/"speakersMuted": what that client did to itself
            clients.append(QJsonObject{{"id", *p}, {"nick", str(nick)}, {"uid", str(uid)}, {"channel", static_cast<double>(cid)},
                                       {"serverGroups", str(sg)}, {"channelGroup", static_cast<double>(cg)}, {"talker", number(CLIENT_IS_TALKER)}, {"muted", number(CLIENT_IS_MUTED)},
                                       {"micMuted", number(CLIENT_INPUT_MUTED)}, {"speakersMuted", number(CLIENT_OUTPUT_MUTED) || number(CLIENT_OUTPUTONLY_MUTED) ? 1 : 0},
                                       {"away", number(CLIENT_AWAY)}, {"awayMessage", str(awayMessage)}, {"recording", number(CLIENT_IS_RECORDING)}});
        }
        g_ts3.freeMemory(ids);
    }
    root["clients"] = clients;
    // chat tabs of the visible chat widget
    QJsonArray tabs;
    if (QMainWindow* mw = mainWindow())
        for (QTabWidget* tw : mw->findChildren<QTabWidget*>("ChatTabWidget"))
            if (tw->isVisible())
                for (int i = 0; i < tw->count(); ++i)
                    tabs.append(tw->tabText(i));
    root["chatTabs"] = tabs;
    QJsonArray tops;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->isVisible() && !w->objectName().isEmpty())
            tops.append(w->objectName());
    root["windows"] = tops;
    ok(id, QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact)));
}

// ---------------------------------------------------------------- channels
void Driver::cmdMkChannel(const QString& id, const QStringList& args)
{
    // mkchannel <name…> [pw=<password>] [parent=<name…>] [tp=<needed talk power>]: names may contain spaces
    const uint64 sch = tester_;
    const QString usage = QStringLiteral("usage: mkchannel <name> [pw=x] [parent=<name>] [tp=<n>]");
    if (!sch || !established_.contains(sch))
        return fail(id, "not up (the tester is not connected)");
    QString name, pw, parentName, tpText;
    QString* field = &name;
    for (const QString& a : args) {
        if (a.startsWith("pw=")) {
            field = &pw;
            pw = a.mid(3);
        } else if (a.startsWith("parent=")) {
            field = &parentName;
            parentName = a.mid(7);
        } else if (a.startsWith("tp=")) {
            field = &tpText;
            tpText = a.mid(3);
        } else {
            *field = field->isEmpty() ? a : *field + ' ' + a;
        }
    }
    bool tpOk = true;
    const int neededTp = tpText.isEmpty() ? 0 : tpText.toInt(&tpOk);
    if (name.isEmpty() || !tpOk || neededTp < 0)
        return fail(id, usage);
    // the parent first: a missing parent is an error (not a channel at the top level)
    QHash<uint64, QString> names;
    uint64* cids = nullptr;
    if (g_ts3.getChannelList(sch, &cids) == ERROR_ok) {
        for (uint64* p = cids; *p; ++p) {
            char* n = nullptr;
            g_ts3.getChannelVariableAsString(sch, *p, CHANNEL_NAME, &n);
            names.insert(*p, str(n));
        }
        g_ts3.freeMemory(cids);
    }
    uint64 parent = 0;
    if (!parentName.isEmpty()) {
        for (auto it = names.cbegin(); it != names.cend(); ++it)
            if (it.value() == parentName)
                parent = it.key();
        if (!parent)
            return fail(id, "parent channel not found: " + parentName);
    }
    // the same name under the same parent: fine only with the same settings (the password itself is not readable)
    for (auto it = names.cbegin(); it != names.cend(); ++it) {
        uint64 itsParent = 0;
        if (it.value() != name || g_ts3.getParentChannelOfChannel(sch, it.key(), &itsParent) != ERROR_ok || itsParent != parent)
            continue;
        int hasPw = 0, tp = 0;
        g_ts3.getChannelVariableAsInt(sch, it.key(), CHANNEL_FLAG_PASSWORD, &hasPw);
        g_ts3.getChannelVariableAsInt(sch, it.key(), CHANNEL_NEEDED_TALK_POWER, &tp);
        QStringList diff;
        if ((hasPw != 0) != !pw.isEmpty())
            diff << (hasPw ? QStringLiteral("has a password") : QStringLiteral("has no password"));
        if (!tpText.isEmpty() && tp != neededTp)
            diff << QStringLiteral("needed talk power %1").arg(tp);
        if (!diff.isEmpty())
            return fail(id, QStringLiteral("channel %1 exists with other settings: %2").arg(name, diff.join(QStringLiteral(", "))));
        return ok(id, QStringLiteral("exists %1").arg(it.key()));
    }
    if (pendingChannels_.contains(name))
        return fail(id, "mkchannel " + name + " already running");
    g_ts3.setChannelVariableAsString(sch, 0, CHANNEL_NAME, name.toUtf8().constData());
    g_ts3.setChannelVariableAsInt(sch, 0, CHANNEL_FLAG_PERMANENT, 1);
    if (!pw.isEmpty())
        g_ts3.setChannelVariableAsString(sch, 0, CHANNEL_PASSWORD, pw.toUtf8().constData());
    if (neededTp > 0)
        g_ts3.setChannelVariableAsInt(sch, 0, CHANNEL_NEEDED_TALK_POWER, neededTp);
    pendingChannels_.insert(name, id);
    // answered by the "channel created" event; a server error answers at once
    const QByteArray rc = returnCode(id, {}, [this, name, id](unsigned err, const QString& msg) {
        if (err == ERROR_ok || pendingChannels_.value(name) != id)
            return;
        pendingChannels_.remove(name);
        fail(id, err == kNoAnswer ? msg : QStringLiteral("server error %1: %2").arg(err).arg(msg));
    });
    const unsigned e = g_ts3.flushChannelCreation(sch, parent, rcp(rc));
    if (e != ERROR_ok) {
        pendingChannels_.remove(name);
        if (!rc.isEmpty())
            requests_.remove(QString::fromLatin1(rc));
        return fail(id, QStringLiteral("flushChannelCreation error %1").arg(e));
    }
    after(kServerAnswerMs, [this, name, id] {
        if (pendingChannels_.value(name) == id) {
            pendingChannels_.remove(name);
            fail(id, "no channel-created event in 10 s");
        }
    });
}

void Driver::onNewChannelCreated(uint64 sch, uint64 cid, const QString& name)
{
    if (sch != tester_)
        return;
    const QString id = pendingChannels_.take(name);
    if (!id.isEmpty())
        ok(id, QString::number(cid));
}

// ---------------------------------------------------------------- menus
void Driver::cmdCtxMenu(const QString& id, const QString& kind, const QString& name, const QString& menuText, bool dumpOnly)
{
    QTreeView* tv = testerTree();
    if (!tv)
        return fail(id, "tester tree not found");
    if (const QString why = blocked(tv); !why.isEmpty())
        return fail(id, why);
    if (!menuId_.isEmpty())
        return fail(id, "another context menu command is running");
    tv->expandAll();
    const QModelIndex idx = findItem(tv->model(), {}, kind == "channel" ? 1 : 2, name);
    if (!idx.isValid())
        return fail(id, "item not found: " + name);
    tv->scrollTo(idx);
    if (tv->visualRect(idx).isEmpty())
        return fail(id, "item not shown in the tree: " + name);
    const QPoint p = tv->visualRect(idx).center();
    {
        // a real right click (press + release), as a user does: the view updates its selection itself
        QMouseEvent press(QEvent::MouseButtonPress, p, tv->viewport()->mapToGlobal(p), Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QApplication::sendEvent(tv->viewport(), &press);
        QMouseEvent release(QEvent::MouseButtonRelease, p, tv->viewport()->mapToGlobal(p), Qt::RightButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(tv->viewport(), &release);
    }
    if (tv->currentIndex() != idx)
        tv->setCurrentIndex(idx);
    menuId_ = id;
    menuText_ = menuText;
    menuDump_ = dumpOnly;
    QPointer<QTreeView> ptv = tv;
    // Open the menu from a fresh event-loop turn: TeamSpeak runs QMenu::exec() and the triggered action may
    // open a modal dialog; doing that inside poll() would block the command timer (no further commands).
    after(0, [this, ptv, p, id] {
        if (!ptv) {
            menuId_.clear();
            return fail(id, "tree gone");
        }
        QContextMenuEvent ev(QContextMenuEvent::Mouse, p, ptv->viewport()->mapToGlobal(p));
        QApplication::sendEvent(ptv->viewport(), &ev);  // our event filter handles the menu
        if (menuId_ == id) {
            fail(menuId_, "no context menu appeared");
            menuId_.clear();
        }
    });
}

bool Driver::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() != QEvent::Show || menuId_.isEmpty())
        return false;
    auto* menu = qobject_cast<QMenu*>(obj);
    if (!menu || !menu->title().isEmpty() || !qobject_cast<QTreeView*>(menu->parent()))
        return false;  // only the tree's context menu (untitled, parent TreeView)
    const QString id = menuId_;
    menuId_.clear();
    QPointer<QMenu> pm = menu;
    auto closeMenu = [this, pm] {
        after(0, [pm] {
            if (pm)
                pm->close();
        });
    };
    QMenu* doa = nullptr;
    for (QAction* a : menu->actions())
        if (a->menu() && stripAmp(a->text()).startsWith("DOA Plugin"))  // the full name until DOA Plugin has seen this event, too
            doa = a->menu();
    if (!doa) {
        fail(id, "DOA Plugin submenu missing");
        closeMenu();
        return false;
    }
    if (menuShot_) {
        // show the DOA submenu next to the context menu, grab it, close everything
        const QString path = shotPath(menuText_);
        QPointer<QMenu> pd = doa;
        after(0, [this, pm, pd, path, id] {
            if (!pd)
                return fail(id, "DOA Plugin submenu gone");
            pd->popup(pm ? pm->geometry().topRight() : QPoint(100, 100));
            after(500, [this, pm, pd, path, id] {
                if (pm)
                    pm->grab().save(QString(path).replace(QLatin1String(".png"), QLatin1String("_menu.png")));
                const bool saved = pd && pd->grab().save(path);
                if (pd)
                    pd->close();
                if (pm)
                    pm->close();
                saved ? ok(id, path) : fail(id, "could not write " + path);
            });
        });
        return false;
    }
    if (menuDump_) {
        // open the DOA submenu first: its texts get DOA Plugin's language when it is shown
        QPointer<QMenu> pd = doa;
        after(0, [this, pm, pd, id] {
            if (!pd)
                return fail(id, "DOA Plugin submenu gone");
            pd->popup(pm ? pm->geometry().topRight() : QPoint(100, 100));
            QStringList items;
            for (QAction* a : pd->actions())
                items << (a->isSeparator() ? QStringLiteral("---") : stripAmp(a->text()) + (a->isEnabled() ? QString() : QStringLiteral(" (disabled)")));
            pd->close();
            if (pm)
                pm->close();
            ok(id, items.join(" ; "));
        });
        return false;
    }
    QAction* target = nullptr;
    const bool own = menuText_.startsWith("TS:");  // TeamSpeak's, not DOA's
    for (QAction* a : (own ? menu : doa)->actions())
        if (!a->isSeparator() && isItem(a, own ? menuText_.mid(3) : menuText_))
            target = a;
    if (!target) {
        fail(id, "menu item not found: " + menuText_);
        closeMenu();
        return false;
    }
    if (const QString why = unusable(target, menuText_); !why.isEmpty()) {
        fail(id, why);  // a user cannot click it (QAction::trigger() would still run it)
        closeMenu();
        return false;
    }
    QPointer<QAction> pt = target;
    auto fired = std::make_shared<bool>(false);
    runDeferred(
        id,
        [pm, pt, fired] {
            // as a real click: the menu is gone before its action runs (an open popup would hold the mouse under a
            // modal window that the action opens)
            if (pm)
                pm->hide();
            if (pt) {
                *fired = true;
                pt->trigger();
            }
            if (pm)
                pm->close();
        },
        [this, id, fired] { *fired ? ok(id, QStringLiteral("triggered")) : fail(id, "menu item gone"); });
    return false;
}

// A tab the testkit did not open that is connected (or connecting) to another machine.
bool Driver::isRealServer(uint64 sch) const
{
    int st = STATUS_DISCONNECTED;
    if (!sch || tabs_.value(sch, Tab{kExtra, false}).live || g_ts3.getConnectionStatus(sch, &st) != ERROR_ok || st == STATUS_DISCONNECTED)
        return false;
    return !connectedLocally(sch);
}

void Driver::cmdTopMenu(const QString& id, const QString& path)
{
    QMainWindow* mw = mainWindow();
    if (!mw)
        return fail(id, "no main window");
    QMenu* menu = nullptr;
    for (QAction* a : mw->menuBar()->actions())
        if (a->menu() && stripAmp(a->text()) == "DOA Plugin")
            menu = a->menu();
    if (!menu)
        return fail(id, "DOA Plugin top menu missing");
    if (const QString why = blocked(mw); !why.isEmpty())
        return fail(id, why);
    if (isRealServer(g_ts3.getCurrentServerConnectionHandlerID()))  // DOA's menu acts on the shown tab
        return fail(id, "the shown tab is connected to a real server");
    const QStringList parts = path.split(" > ");
    for (int i = 0; i < parts.size(); ++i) {
        QAction* found = nullptr;
        for (QAction* a : menu->actions())
            if (!a->isSeparator() && isItem(a, parts.at(i)))
                found = a;
        if (!found)
            return fail(id, "top menu item not found: " + parts.at(i));
        if (const QString why = unusable(found, parts.at(i)); !why.isEmpty())
            return fail(id, why);
        if (i + 1 < parts.size()) {
            if (!found->menu())
                return fail(id, parts.at(i) + " is not a submenu");
            menu = found->menu();
        } else {
            QPointer<QAction> pf = found;
            runDeferred(
                id, [pf] { if (pf) pf->trigger(); }, [this, id, pf] { pf ? ok(id, QStringLiteral("triggered")) : fail(id, "menu item gone"); });
        }
    }
}

void Driver::cmdTsMenu(const QString& id, const QString& path)
{
    // tsmenu Tools > Identities   (TeamSpeak's own menu bar)
    QMainWindow* mw = mainWindow();
    if (const QString why = mw ? blocked(mw) : QString(); !why.isEmpty())
        return fail(id, why);
    const QStringList parts = path.split(" > ");
    QList<QAction*> acts = mw ? mw->menuBar()->actions() : QList<QAction*>{};
    for (int i = 0; i < parts.size(); ++i) {
        QAction* found = nullptr;
        for (QAction* a : acts)
            if (stripAmp(a->text()).startsWith(parts.at(i)))
                found = a;
        if (!found) {
            QStringList names;
            for (QAction* a : acts)
                names << stripAmp(a->text());
            return fail(id, "not found: " + parts.at(i) + " in [" + names.join(", ") + "]");
        }
        if (i + 1 < parts.size()) {
            if (!found->menu())
                return fail(id, parts.at(i) + " has no submenu");
            emit found->menu()->aboutToShow();  // lazily populated menus (and their enabled states)
            acts = found->menu()->actions();
            continue;
        }
        if (const QString why = unusable(found, parts.at(i)); !why.isEmpty())
            return fail(id, why);
        QPointer<QAction> pf = found;
        runDeferred(
            id, [pf] { if (pf) pf->trigger(); }, [this, id, pf] { pf ? ok(id, QStringLiteral("triggered")) : fail(id, "menu item gone"); });
    }
}

// ---------------------------------------------------------------- dialogs
static QListWidget* listIn(QWidget* c)
{
    if (auto* lw = qobject_cast<QListWidget*>(c))
        return lw;
    return c->findChild<QListWidget*>();
}

void Driver::cmdDialog(const QString& id, const QString& rest)
{
    const QStringList args = words(rest);
    // dialog <objectName> set <child> <value...> | click <child> | check <child> 0|1 | close | exists | dump | …
    // Whatever changes something runs as a user could do it (the child shown and enabled) and on a fresh event-loop
    // turn; the answer comes when it returned ("OK <id> modal" if it opened a modal window).
    if (args.size() < 2)
        return fail(id, "usage: dialog <window> <op> …");
    QWidget* w = topLevelByName(args.at(0));
    const QString op = args.at(1);
    if (op == "exists") {
        (w && w->isVisible()) ? ok(id) : fail(id, "not visible");
        return;
    }
    if (!w)
        return fail(id, "window not found: " + args.at(0));
    QPointer<QWidget> pw = w;
    if (op == "close" || op == "accept") {
        auto* d = qobject_cast<QDialog*>(w);
        if (op == "accept" && !d)
            return fail(id, "not a dialog");
        const bool accept = op == "accept";
        if (!w->isVisible())
            return accept ? fail(id, "window not visible") : ok(id, QStringLiteral("not open"));
        if (const QString why = blocked(w); !why.isEmpty())
            return fail(id, why);  // closing it would also delete the window that is open on top of it
        runDeferred(
            id,
            [pw, accept] {
                if (!pw)
                    return;
                if (accept)
                    static_cast<QDialog*>(pw.data())->accept();
                else
                    pw->close();
            },
            [this, id, pw] { (!pw || !pw->isVisible()) ? ok(id, QStringLiteral("closed")) : fail(id, "window still open"); });
        return;
    }
    if (op == "defaultbutton") {
        for (QPushButton* b : w->findChildren<QPushButton*>())
            if (b->isDefault())
                return ok(id, b->objectName().isEmpty() ? b->text() : b->objectName());
        return fail(id, "no default button");
    }
    if (op == "shot") {
        const QString path = shotPath(args.value(2));
        if (path.isEmpty())
            return fail(id, "usage: dialog <window> shot <file name>");
        return w->grab().save(path) ? ok(id, path) : fail(id, "could not write " + path);
    }
    if (op == "dump") {
        QStringList names;
        for (QWidget* c : w->findChildren<QWidget*>())
            if (!c->objectName().isEmpty() && !c->objectName().startsWith("qt_"))
                names << QStringLiteral("%1:%2%3%4").arg(c->objectName(), c->metaObject()->className(), c->isEnabled() ? "" : "(disabled)",
                                                         c->isVisible() ? "" : "(hidden)");
        return ok(id, names.join(" "));
    }
    if (op == "clickby") {
        // dev: dialog <window> clickby <label text> | <button text> — the button with that text in the smallest
        // container that also shows that label (unnamed buttons, e.g. TeamSpeak's Addons > Plugins frames)
        const QStringList parts = skipWords(rest, 2).split(QStringLiteral(" | "));
        if (parts.size() != 2)
            return fail(id, "usage: clickby <label text> | <button text>");
        QAbstractButton* best = nullptr;
        int bestHops = 1 << 30;
        for (QAbstractButton* b : w->findChildren<QAbstractButton*>()) {
            if (b->text().remove(QLatin1Char('&')).trimmed() != parts.at(1))
                continue;
            int hops = 0;
            for (QWidget* p = b->parentWidget(); p && p != w->parentWidget(); p = p->parentWidget(), ++hops) {
                const auto labels = p->findChildren<QLabel*>();
                if (std::any_of(labels.begin(), labels.end(), [&](QLabel* l) { return l->text() == parts.at(0); })) {
                    if (hops < bestHops) {
                        bestHops = hops;
                        best = b;
                    }
                    break;
                }
            }
        }
        if (!best)
            return fail(id, "no such button");
        if (const QString why = unusable(best); !why.isEmpty())
            return fail(id, why);
        QPointer<QAbstractButton> pb = best;
        runDeferred(
            id, [pb] { if (pb) pb->click(); },
            [this, id, bestHops] { ok(id, QStringLiteral("clicked (%1 levels up)").arg(bestHops)); });
        return;
    }
    if (args.size() < 3)
        return fail(id, "missing child");
    // child may be a path such as "page_antimove/enabled" to tell apart equal object names
    QWidget* c = w;
    for (const QString& part : args.at(2).split('/'))
        c = c ? c->findChild<QWidget*>(part) : nullptr;
    if (!c)
        return fail(id, "child not found: " + args.at(2));
    QPointer<QWidget> pc = c;
    const QString value = skipWords(rest, 3);
    auto done = [this, id](const QString& what) { return [this, id, what] { ok(id, what); }; };

    // ---- read-only ops: also on hidden or disabled widgets
    if (op == "get") {
        QString v;
        if (auto* e = qobject_cast<QLineEdit*>(c)) v = e->text();
        else if (auto* pt = qobject_cast<QPlainTextEdit*>(c)) v = pt->toPlainText().replace('\n', " | ");
        else if (auto* te = qobject_cast<QTextEdit*>(c)) v = te->toPlainText().replace('\n', " | ");
        else if (auto* cb = qobject_cast<QComboBox*>(c)) v = cb->currentText();
        else if (auto* sb = qobject_cast<QSpinBox*>(c)) v = QString::number(sb->value());
        else if (auto* asb = qobject_cast<QAbstractSpinBox*>(c)) v = asb->text();
        else if (auto* b = qobject_cast<QAbstractButton*>(c)) v = b->isCheckable() ? (b->isChecked() ? "1" : "0") : b->text();
        else if (auto* g = qobject_cast<QGroupBox*>(c)) v = g->isCheckable() ? (g->isChecked() ? "1" : "0") : g->title();
        else if (auto* l = qobject_cast<QLabel*>(c)) v = l->text();
        else if (auto* lw = qobject_cast<QListWidget*>(c)) v = lw->currentItem() ? lw->currentItem()->text() : QString();
        else if (auto* tw = qobject_cast<QTreeWidget*>(c)) v = tw->currentItem() ? tw->currentItem()->text(0) : QString();
        else {
            const QVariant p = c->property("text");
            if (!p.isValid())
                return fail(id, QStringLiteral("cannot read %1").arg(c->metaObject()->className()));
            v = p.toString();
        }
        return ok(id, v);
    }
    if (op == "tree") {
        // lists items of a QTreeWidget (or a QListWidget inside the child): text[checked]
        auto* tw = qobject_cast<QTreeWidget*>(c);
        if (QListWidget* lw = tw ? nullptr : listIn(c)) {
            QStringList items;
            for (int i = 0; i < lw->count(); ++i)
                items << QStringLiteral("%1[%2]").arg(lw->item(i)->text().trimmed(), QLatin1String(lw->item(i)->checkState() == Qt::Checked ? "1" : "0"));
            return ok(id, items.join(" ; "));
        }
        if (!tw)
            return fail(id, "not a QTreeWidget");
        QStringList items;
        std::function<void(QTreeWidgetItem*, int)> walk = [&](QTreeWidgetItem* it, int depth) {
            items << QStringLiteral("%1%2[%3]").arg(QString(depth, '>'), it->text(0), QLatin1String(it->checkState(0) == Qt::Checked ? "1" : "0"));
            for (int i = 0; i < it->childCount(); ++i)
                walk(it->child(i), depth + 1);
        };
        for (int i = 0; i < tw->topLevelItemCount(); ++i)
            walk(tw->topLevelItem(i), 0);
        return ok(id, items.join(" ; "));
    }

    if (op == "copytext") {
        // dialog <window> copytext <child>: selects the whole text of an edit field and copies it, as Ctrl+A Ctrl+C do
        if (const QString why = unusable(c); !why.isEmpty())
            return fail(id, why);
        auto* e = qobject_cast<QLineEdit*>(c);
        if (!e)
            return fail(id, "not a QLineEdit");
        e->selectAll();
        e->copy();
        return ok(id, e->selectedText());
    }
    if (op == "ctxtexts") {
        // dialog <window> ctxtexts <child>: opens the child's context menu as the keyboard Menu key does, answers with
        // the texts of its items (as set: "&" before the underlined letter, shortcuts after a tab) and closes it again.
        // A menu that was already open (TeamSpeak's, another widget's) is not the child's.
        if (const QString why = unusable(c); !why.isEmpty())
            return fail(id, why);
        const QPointer<QWidget> before = QApplication::activePopupWidget();
        after(500, [this, id, before] {
            auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (!menu || menu == before)
                return fail(id, "no context menu opened");
            QStringList texts;
            for (QAction* a : menu->actions())
                if (!a->isSeparator() && a->isVisible())
                    texts << a->text();
            menu->close();
            ok(id, texts.join(" ; "));
        });
        const QPoint at(5, 5);
        QCoreApplication::postEvent(c, new QContextMenuEvent(QContextMenuEvent::Keyboard, at, c->mapToGlobal(at)));
        return;
    }

    // ---- ops that change something: only what a user could do
    if (op != "set" && op != "check" && op != "click" && op != "dblclick" && op != "treecheck")
        return fail(id, "unknown dialog op " + op);
    if (const QString why = unusable(c); !why.isEmpty())
        return fail(id, why);

    if (op == "set") {
        if (auto* e = qobject_cast<QLineEdit*>(c)) {
            if (e->isReadOnly())
                return fail(id, "line edit is read-only");
            runDeferred(id, [pc, value] {
                if (auto* e = qobject_cast<QLineEdit*>(pc.data())) {
                    e->setText(value);
                    emit e->textEdited(value);
                    emit e->editingFinished();
                }
            }, done(QString()));
        } else if (auto* p = qobject_cast<QPlainTextEdit*>(c)) {
            if (p->isReadOnly())
                return fail(id, "text edit is read-only");
            runDeferred(id, [pc, value] { if (auto* p = qobject_cast<QPlainTextEdit*>(pc.data())) p->setPlainText(value); }, done(QString()));
        } else if (auto* t = qobject_cast<QTextEdit*>(c)) {
            if (t->isReadOnly())
                return fail(id, "text edit is read-only");
            runDeferred(id, [pc, value] { if (auto* t = qobject_cast<QTextEdit*>(pc.data())) t->setPlainText(value); }, done(QString()));
        } else if (auto* s = qobject_cast<QSpinBox*>(c)) {
            bool num = false;
            const int v = value.toInt(&num);
            if (!num || v < s->minimum() || v > s->maximum())
                return fail(id, QStringLiteral("spin box takes %1..%2").arg(s->minimum()).arg(s->maximum()));
            runDeferred(id, [pc, v] { if (auto* s = qobject_cast<QSpinBox*>(pc.data())) s->setValue(v); }, done(QString()));
        } else if (auto* cb = qobject_cast<QComboBox*>(c)) {
            const int i = cb->findText(value);
            if (i < 0)
                return fail(id, "combo has no item " + value);
            runDeferred(id, [pc, i] {
                if (auto* cb = qobject_cast<QComboBox*>(pc.data())) {
                    cb->setCurrentIndex(i);
                    emit cb->activated(i);  // as a user's choice
                    emit cb->textActivated(cb->itemText(i));
                }
            }, done(QString()));
        } else if (auto* tw = qobject_cast<QTreeWidget*>(c)) {
            // selects the first row with a cell equal to that text
            QTreeWidgetItem* hit = findTreeCell(tw, value);
            if (!hit)
                return fail(id, "tree has no row " + value);
            if (!itemUsable(hit->flags()))
                return fail(id, "tree row disabled: " + value);
            runDeferred(id, [pc, value] {
                auto* tw = qobject_cast<QTreeWidget*>(pc.data());
                if (QTreeWidgetItem* hit = tw ? findTreeCell(tw, value) : nullptr) {
                    tw->setCurrentItem(hit);
                    hit->setSelected(true);
                }
            }, done(QString()));
        } else if (auto* lw = qobject_cast<QListWidget*>(c)) {
            // selects the row with that text (e.g. a settings page)
            QListWidgetItem* item = findListRow(lw, value);
            if (!item)
                return fail(id, "list has no item " + value);
            if (!itemUsable(item->flags()))
                return fail(id, "list item disabled: " + value);
            runDeferred(id, [pc, value] {
                auto* lw = qobject_cast<QListWidget*>(pc.data());
                if (QListWidgetItem* item = lw ? findListRow(lw, value) : nullptr)
                    lw->setCurrentItem(item);
            }, done(QString()));
        } else {
            return fail(id, QStringLiteral("cannot set %1").arg(c->metaObject()->className()));
        }
    } else if (op == "check") {
        if (value != "0" && value != "1")
            return fail(id, "usage: check <child> 0|1");
        const bool want = value == "1";
        if (auto* g = qobject_cast<QGroupBox*>(c); g && g->isCheckable()) {
            runDeferred(id, [pc, want] {
                auto* g = qobject_cast<QGroupBox*>(pc.data());
                if (g && g->isChecked() != want) {
                    g->setChecked(want);
                    emit g->clicked(want);  // as a click on its title
                }
            }, [this, id, pc, want] {
                auto* g = qobject_cast<QGroupBox*>(pc.data());
                g && g->isChecked() == want ? ok(id) : fail(id, "check state did not change");
            });
            return;
        }
        auto* b = qobject_cast<QAbstractButton*>(c);
        if (!b || !b->isCheckable())
            return fail(id, "not a checkable button");
        // a click, as a user does (clicked and toggled are emitted; a checked radio button stays checked)
        runDeferred(id, [pc, want] {
            auto* b = qobject_cast<QAbstractButton*>(pc.data());
            if (b && b->isChecked() != want)
                b->click();
        }, [this, id, pc, want] {
            auto* b = qobject_cast<QAbstractButton*>(pc.data());
            b && b->isChecked() == want ? ok(id) : fail(id, "check state did not change");
        });
    } else if (op == "dblclick") {
        // dialog <obj> dblclick <tree> <row text>: double click on the first row with a cell equal to that text
        auto* tw = qobject_cast<QTreeWidget*>(c);
        if (!tw)
            return fail(id, "not a tree");
        QTreeWidgetItem* hit = findTreeCell(tw, value);
        if (!hit)
            return fail(id, "tree has no row " + value);
        if (!itemUsable(hit->flags()))
            return fail(id, "tree row disabled: " + value);
        runDeferred(id, [pc, value] {
            auto* tw = qobject_cast<QTreeWidget*>(pc.data());
            if (QTreeWidgetItem* hit = tw ? findTreeCell(tw, value) : nullptr) {
                tw->setCurrentItem(hit);  // a real double click selects the row first
                emit tw->itemDoubleClicked(hit, 0);
                if (pc)
                    emit tw->itemActivated(hit, 0);  // as Qt does
            }
        }, done(QStringLiteral("double-clicked")));
    } else if (op == "click") {
        auto* b = qobject_cast<QAbstractButton*>(c);
        if (!b)
            return fail(id, "not a button");
        runDeferred(id, [pc] { if (auto* b = qobject_cast<QAbstractButton*>(pc.data())) b->click(); }, done(QStringLiteral("clicked")));
    } else if (op == "treecheck") {
        // treecheck <child> <item text…> 0|1
        if (args.size() < 5 || (args.last() != "0" && args.last() != "1"))
            return fail(id, "usage: treecheck <child> <item text> 0|1");
        const QString text = value.left(value.size() - 1).trimmed();
        const Qt::CheckState state = args.last() == "1" ? Qt::Checked : Qt::Unchecked;
        auto* tw = qobject_cast<QTreeWidget*>(c);
        if (QListWidget* lw = tw ? nullptr : listIn(c)) {
            QListWidgetItem* item = findListRow(lw, text);
            if (!item)
                return fail(id, "item not found " + text);
            if (!itemUsable(item->flags()) || !item->flags().testFlag(Qt::ItemIsUserCheckable))
                return fail(id, "item cannot be checked by a user: " + text);
            QPointer<QListWidget> plw = lw;
            runDeferred(id, [plw, text, state] {
                if (QListWidgetItem* item = plw ? findListRow(plw, text) : nullptr)
                    item->setCheckState(state);
            }, done(QString()));
            return;
        }
        if (!tw)
            return fail(id, "not a QTreeWidget");
        QString why;
        QTreeWidgetItem* item = findTreeRow(tw, text, &why);
        if (!item)
            return fail(id, why);
        if (!itemUsable(item->flags()) || !item->flags().testFlag(Qt::ItemIsUserCheckable))
            return fail(id, "item cannot be checked by a user: " + text);
        runDeferred(id, [pc, text, state] {
            QString ignored;
            auto* tw = qobject_cast<QTreeWidget*>(pc.data());
            if (QTreeWidgetItem* item = tw ? findTreeRow(tw, text, &ignored) : nullptr)
                item->setCheckState(0, state);
        }, done(QString()));
    }
}

void Driver::cmdDoaInfo(const QString& id, const QString& kind, const QString& name)
{
    // doainfo channel|client|server <name>: calls DOA Plugin's ts3plugin_infoData like TeamSpeak's info panel does
    HMODULE doa = GetModuleHandleW(L"doa_plugin_win64.dll");
    using InfoFn = void (*)(uint64, uint64, PluginItemType, char**);
    using FreeFn = void (*)(void*);
    auto info = doa ? reinterpret_cast<InfoFn>(GetProcAddress(doa, "ts3plugin_infoData")) : nullptr;
    auto freeMem = doa ? reinterpret_cast<FreeFn>(GetProcAddress(doa, "ts3plugin_freeMemory")) : nullptr;
    if (!info || !freeMem)
        return fail(id, "doa_plugin not loaded");
    if (kind != "server" && kind != "channel" && kind != "client")
        return fail(id, "usage: doainfo channel|client|server <name>");
    if (!tester_ || !established_.contains(tester_))
        return fail(id, "not up (the tester is not connected)");
    uint64 itemId = 0;
    PluginItemType type = PLUGIN_SERVER;
    if (kind != "server") {
        QTreeView* tv = testerTree();
        const QModelIndex idx = tv ? findItem(tv->model(), {}, kind == "channel" ? 1 : 2, name) : QModelIndex();
        if (!idx.isValid())
            return fail(id, "item not found: " + name);
        itemId = idx.data(kRoleId).toULongLong();
        type = kind == "channel" ? PLUGIN_CHANNEL : PLUGIN_CLIENT;
    }
    char* data = nullptr;
    info(tester_, itemId, type, &data);
    const QString text = data ? QString::fromUtf8(data) : QString();
    if (data)
        freeMem(data);
    ok(id, QString(text).replace('\n', " | "));
}

void Driver::cmdMenuShot(const QString& id, const QString& name, const QString& submenu)
{
    // menushot <file> [Submenu]: opens the DOA Plugin top menu (or one of its submenus), grabs it, closes it
    const QString path = shotPath(name);
    if (path.isEmpty())
        return fail(id, "usage: menushot <file name> [submenu]");
    QMainWindow* mw = mainWindow();
    QMenu* menu = nullptr;
    if (mw)
        for (QAction* a : mw->menuBar()->actions())
            if (a->menu() && stripAmp(a->text()) == "DOA Plugin")
                menu = a->menu();
    if (menu && !submenu.isEmpty()) {
        QMenu* sub = nullptr;
        for (QAction* a : menu->actions())
            if (a->menu() && isItem(a, submenu))
                sub = a->menu();
        menu = sub;
    }
    if (!menu)
        return fail(id, "menu not found");
    QPointer<QMenu> pm = menu;
    menu->popup(mw->mapToGlobal(QPoint(200, 40)));
    after(500, [this, pm, path, id] {
        const bool saved = pm && pm->grab().save(path);
        if (pm)
            pm->close();
        saved ? ok(id, path) : fail(id, "could not write " + path);
    });
}

void Driver::cmdShot(const QString& id, const QString& name)
{
    const QString path = shotPath(name);
    if (path.isEmpty())
        return fail(id, "usage: shot <file name>");
    QWidget* w = QApplication::activeModalWidget();
    if (!w) w = QApplication::activeWindow();
    if (!w) w = mainWindow();
    if (!w)
        return fail(id, "nothing to grab");
    w->grab().save(path) ? ok(id, path) : fail(id, "could not write " + path);
}

// chattext [lines]: the last lines of the tester's server chat tab (what DOA prints there), joined by " | "
void Driver::cmdChatText(const QString& id, int lines)
{
    if (!activateTesterTab())
        return fail(id, "tester tab not found");
    QMainWindow* mw = mainWindow();
    for (QTabWidget* tw : mw ? mw->findChildren<QTabWidget*>("ChatTabWidget") : QList<QTabWidget*>()) {
        if (!tw->isVisible() || tw->count() == 0)
            continue;
        QWidget* page = tw->widget(0);  // the server's own tab comes first
        QList<QTextEdit*> texts = page->findChildren<QTextEdit*>();
        if (auto* self = qobject_cast<QTextEdit*>(page))
            texts.prepend(self);
        for (QTextEdit* t : texts) {
            if (!t->isReadOnly())
                continue;
            QStringList all = t->toPlainText().split('\n', Qt::SkipEmptyParts);
            return ok(id, QStringList(all.mid(qMax(0, all.size() - qMax(1, lines)))).join(QStringLiteral(" | ")));
        }
    }
    fail(id, "chat text not found");
}

void Driver::cmdChat(const QString& id, const QString& text)
{
    // typed into the tester's tab only (never into a real server's chat)
    if (!activateTesterTab())
        return fail(id, "tester tab not found");
    QMainWindow* mw = mainWindow();
    QWidget* edit = nullptr;
    if (mw)
        for (QWidget* w : mw->findChildren<QWidget*>("ChatLineEdit"))
            if (w->isVisible())
                edit = w;
    if (!edit)
        return fail(id, "ChatLineEdit not found");
    if (!qobject_cast<QLineEdit*>(edit) && !qobject_cast<QTextEdit*>(edit) && !qobject_cast<QPlainTextEdit*>(edit))
        return fail(id, QStringLiteral("unsupported chat widget %1").arg(edit->metaObject()->className()));
    if (const QString why = blocked(edit); !why.isEmpty())
        return fail(id, why);
    QPointer<QWidget> pe = edit;
    runDeferred(
        id,  // a command such as "/doa …" may open a modal window
        [pe, text] {
            if (auto* e = qobject_cast<QLineEdit*>(pe.data())) e->setText(text);
            else if (auto* t = qobject_cast<QTextEdit*>(pe.data())) t->setPlainText(text);
            else if (auto* p = qobject_cast<QPlainTextEdit*>(pe.data())) p->setPlainText(text);
            for (const QEvent::Type type : {QEvent::KeyPress, QEvent::KeyRelease}) {
                if (!pe)
                    return;
                if (type == QEvent::KeyPress)
                    pe->setFocus();
                QKeyEvent key(type, Qt::Key_Return, Qt::NoModifier, "\r");
                QApplication::sendEvent(pe.data(), &key);
            }
        },
        [this, id] { ok(id); });
}

}  // namespace tk
