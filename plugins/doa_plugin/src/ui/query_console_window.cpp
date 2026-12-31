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
#include "ui/query_console_window.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/history/address.h"
#include "logic/history/history_store.h"
#include "logic/i18n.h"
#include "logic/query/query_text.h"
#include "modules/protection/context.h"
#include "modules/tools/connection_history.h"
#include "modules/tools/query_console.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTcpSocket>
#include <QTimer>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<QueryConsoleWindow> g_window;
constexpr int kHistoryMax = 100;
}  // namespace

void QueryConsoleWindow::open(uint64 sch)
{
    if (!g_window) {
        g_window = new QueryConsoleWindow(mainWindowWidget());
        g_window->prefill(sch);
    } else if (g_window->socket_->state() == QAbstractSocket::UnconnectedState && Plugin::instance().state().connected(sch) &&
               Plugin::instance().state().serverUid(sch) != g_window->serverUid_) {
        g_window->prefill(sch);  // opened from a tab of another server: that server (and never the old server's password)
    }
    showInFront(g_window);
}

QueryConsoleWindow::QueryConsoleWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_query_console"));
    setWindowTitle(i18n("DOA Plugin: Query Console"));
    setAttribute(Qt::WA_DeleteOnClose);

    const auto edit = [this](const char* name) {
        auto* e = new QLineEdit(this);
        e->setObjectName(QLatin1String(name));
        return e;
    };
    const auto spin = [this](const char* name, int value) {
        auto* s = new QSpinBox(this);
        s->setObjectName(QLatin1String(name));
        s->setRange(1, 65535);
        s->setValue(value);
        return s;
    };
    host_ = edit("host");
    queryPort_ = spin("queryPort", 10011);
    serverPort_ = spin("serverPort", 9987);
    login_ = edit("login");
    password_ = edit("password");
    password_->setEchoMode(QLineEdit::Password);
    remember_ = new QCheckBox(i18n("Remember this login (password protected for your Windows account)"), this);
    remember_->setObjectName(QStringLiteral("remember"));
    connect_ = new QPushButton(i18n("Connect"), this);
    connect_->setObjectName(QStringLiteral("connect"));

    output_ = new QPlainTextEdit(this);
    output_->setObjectName(QStringLiteral("output"));
    output_->setReadOnly(true);
    output_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    output_->setMaximumBlockCount(20000);
    command_ = edit("command");
    command_->setPlaceholderText(i18n("ServerQuery command, e.g. clientlist -uid   (Up/Down: history)"));
    command_->installEventFilter(this);
    send_ = new QPushButton(i18n("Send"), this);
    send_->setObjectName(QStringLiteral("send"));
    auto* warning = new QLabel(i18n("The ServerQuery connection is not encrypted; use it only on networks you trust."), this);
    warning->setWordWrap(true);

    auto* form = new QFormLayout;
    auto* addr = new QHBoxLayout;
    addr->addWidget(host_, 1);
    addr->addWidget(new QLabel(i18n("Query port:"), this));
    addr->addWidget(queryPort_);
    addr->addWidget(new QLabel(i18n("Server port:"), this));
    addr->addWidget(serverPort_);
    form->addRow(i18n("Server:"), addr);
    form->addRow(i18n("Login name:"), login_);
    form->addRow(i18n("Password:"), password_);
    auto* top = new QHBoxLayout;
    top->addWidget(remember_, 1);
    top->addWidget(connect_);
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(command_, 1);
    bottom->addWidget(send_);
    auto* l = new QVBoxLayout(this);
    l->addLayout(form);
    l->addLayout(top);
    l->addWidget(output_, 1);
    l->addLayout(bottom);
    l->addWidget(warning);

    socket_ = new QTcpSocket(this);
    keepAlive_ = new QTimer(this);
    keepAlive_->setInterval(240000);
    connect(keepAlive_, &QTimer::timeout, this, [this] { sendLine(QStringLiteral("whoami"), false, Answer::Silent); });
    connect(connect_, &QPushButton::clicked, this, &QueryConsoleWindow::toggleConnection);
    connect(send_, &QPushButton::clicked, this, &QueryConsoleWindow::sendCommand);
    connect(command_, &QLineEdit::returnPressed, this, &QueryConsoleWindow::sendCommand);
    connect(socket_, &QTcpSocket::readyRead, this, &QueryConsoleWindow::onData);
    connect(socket_, &QTcpSocket::connected, this, [this] {
        print(i18n("Connected to %1:%2").arg(host_->text(), QString::number(queryPort_->value())), Color::Ok);
        // The login name is always filled in (my nickname): without a password there is nothing to log in with, the
        // console stays a guest (log in later by typing "login …").
        const QString login = login_->text().trimmed();
        if (!login.isEmpty() && !password_->text().isEmpty()) {
            sendLine(QStringLiteral("login %1 %2").arg(queryEscape(login), queryEscape(password_->text())), false, Answer::Login);
            print(QStringLiteral("> login %1 ********").arg(login), Color::Hint);
        } else {
            print(i18n("Not logged in (no login name or no password): you are a guest. \"%1\" logs in.").arg(QStringLiteral("login <name> <password>")),
                  Color::Hint);
        }
        sendLine(QStringLiteral("use port=%1").arg(serverPort_->value()));
        keepAlive_->start();
        setLink(Link::On);
    });
    connect(socket_, &QTcpSocket::disconnected, this, [this] {
        print(i18n("Disconnected."), Color::Hint);
        keepAlive_->stop();
        setLink(Link::Off);
    });
    connect(socket_, &QTcpSocket::errorOccurred, this, [this] {
        print(i18n("Connection error: %1").arg(socket_->errorString()), Color::Error);
        setLink(socket_->state() == QAbstractSocket::ConnectedState ? Link::On : Link::Off);
    });
    setLink(Link::Off);
    sizeToScreen(this, 0.55, 0.6);
}

QueryConsoleWindow::~QueryConsoleWindow()
{
    // The socket is a child destroyed after the widgets; destroying a connected socket emits disconnected()
    // synchronously, which would reach this half-destroyed window (crash when closed while connected).
    keepAlive_->stop();
    socket_->disconnect(this);
    socket_->abort();
}

void QueryConsoleWindow::prefill(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch))
        return;
    serverUid_ = st.serverUid(sch);
    char host[512] = {};
    char pw[512] = {};
    unsigned short port = 0;
    if (ts3().getServerConnectInfo && ts3().getServerConnectInfo(sch, host, &port, pw, sizeof host) == ERROR_ok) {
        const ServerAddress typed = parseAddress(QString::fromUtf8(host));
        host_->setText(typed.host);
        if (port)
            serverPort_->setValue(port);
        // a name resolved through an SRV record or TSDNS: the query port is on the machine it points to
        if (!typed.isIp) {
            const QString key = historyKey(serverUid_, typed.host, port ? port : typed.port);
            for (const HistoryEntry& e : ConnectionHistoryModule::store().entries())
                if (e.key == key && !e.resolvedIp.isEmpty()) {
                    host_->setText(e.resolvedIp);
                    if (e.resolvedPort)
                        serverPort_->setValue(e.resolvedPort);
                }
        }
    }
    login_->setText(prot::myNick(sch));
    remember_->setChecked(false);  // a password is stored only when asked for
    password_->clear();  // a password typed or saved for another server never goes to this one
    takeSavedLogin();
}

void QueryConsoleWindow::loginSaved(const QString& serverUid)
{
    // (one that is connected keeps showing the login it uses)
    if (g_window && g_window->serverUid_ == serverUid && g_window->socket_->state() == QAbstractSocket::UnconnectedState)
        g_window->takeSavedLogin();
}

void QueryConsoleWindow::takeSavedLogin()
{
    QueryLogin saved;
    if (QueryConsoleModule::savedLogin(serverUid_, &saved)) {
        if (!saved.host.isEmpty())
            host_->setText(saved.host);
        if (saved.queryPort)
            queryPort_->setValue(saved.queryPort);
        if (saved.serverPort)
            serverPort_->setValue(saved.serverPort);
        if (!saved.login.isEmpty())
            login_->setText(saved.login);
        password_->setText(saved.password);
        remember_->setChecked(true);
    }
}

void QueryConsoleWindow::setLink(Link link)
{
    const bool on = link == Link::On;
    connect_->setText(on ? i18n("Disconnect") : link == Link::Connecting ? i18n("Cancel") : i18n("Connect"));
    for (QWidget* w : std::initializer_list<QWidget*>{host_, queryPort_, serverPort_, login_, password_})
        w->setEnabled(link == Link::Off);
    command_->setEnabled(on);
    send_->setEnabled(on);
    if (on)
        command_->setFocus();
}

void QueryConsoleWindow::toggleConnection()
{
    switch (socket_->state()) {
    case QAbstractSocket::UnconnectedState:
        break;
    case QAbstractSocket::ConnectedState:
        sendLine(QStringLiteral("quit"));
        socket_->disconnectFromHost();
        return;
    case QAbstractSocket::ClosingState:
        socket_->abort();  // "disconnected" does the rest
        return;
    default:
        // still connecting: given up at once (disconnectFromHost would first connect, and send the login)
        socket_->abort();
        print(i18n("Cancelled."), Color::Hint);
        setLink(Link::Off);
        return;
    }
    buffer_.clear();
    pending_.clear();
    print(i18n("Connecting to %1:%2 …").arg(host_->text().trimmed(), QString::number(queryPort_->value())), Color::Hint);
    setLink(Link::Connecting);
    socket_->connectToHost(host_->text().trimmed(), static_cast<quint16>(queryPort_->value()));
}

void QueryConsoleWindow::sendLine(const QString& line, bool echo, Answer kind)
{
    if (socket_->state() != QAbstractSocket::ConnectedState)
        return;
    if (echo)
        print(QStringLiteral("> ") + line, Color::Command);
    pending_.append(kind);
    socket_->write(line.toUtf8() + "\n");
}

void QueryConsoleWindow::sendCommand()
{
    const QString typed = command_->text();
    command_->clear();
    // Pasted text keeps its line breaks. Each line is a command: a login among them is hidden like one typed alone.
    static const QRegularExpression lineBreak(QStringLiteral("[\\r\\n\\x{2028}\\x{2029}]"));
    for (const QString& line : typed.split(lineBreak))
        if (const QString cmd = line.trimmed(); !cmd.isEmpty())
            sendOne(cmd);
}

void QueryConsoleWindow::sendOne(const QString& cmd)
{
    const QString kept = historyEntry(cmd);  // a typed login's password is neither shown nor kept
    history_.removeAll(kept);
    history_.append(kept);
    while (history_.size() > kHistoryMax)
        history_.removeFirst();
    historyPos_ = static_cast<int>(history_.size());
    if (socket_->state() == QAbstractSocket::ConnectedState)
        print(QStringLiteral("> ") + maskSecrets(cmd), Color::Command);
    const bool help = cmd.section(QLatin1Char(' '), 0, 0).compare(QLatin1String("help"), Qt::CaseInsensitive) == 0;
    sendLine(cmd, false, help ? Answer::Help : Answer::Normal);
}

void QueryConsoleWindow::onData()
{
    buffer_ += socket_->readAll();
    int end;
    while ((end = buffer_.indexOf('\n')) >= 0) {
        QString line = QString::fromUtf8(buffer_.left(end)).remove(QLatin1Char('\r'));
        buffer_.remove(0, end + 1);
        const bool help = !pending_.isEmpty() && pending_.first() == Answer::Help;
        if (line.isEmpty() && !help)
            continue;
        if (line == QLatin1String("TS3") || line.startsWith(QLatin1String("Welcome to the TeamSpeak")))
            continue;  // greeting
        if (const auto err = parseErrorLine(line)) {
            const Answer kind = pending_.isEmpty() ? Answer::Normal : pending_.takeFirst();
            if (kind == Answer::Login && err->id == 0) {
                // saved only now: a mistyped password must not replace the saved one
                if (!serverUid_.isEmpty() && remember_->isChecked())
                    QueryConsoleModule::saveLogin(serverUid_, {host_->text().trimmed(), login_->text().trimmed(), password_->text(), queryPort_->value(),
                                                               serverPort_->value()});
                else if (QueryLogin saved; !serverUid_.isEmpty() && QueryConsoleModule::savedLogin(serverUid_, &saved) &&
                                           saved.login == login_->text().trimmed())
                    QueryConsoleModule::forgetLogin(serverUid_);  // "Remember" off: no stored password of this login stays behind
            }
            if (kind == Answer::Silent && err->id == 0)
                continue;
            if (err->id == 0)
                print(i18nc("a ServerQuery command succeeded", "ok"), Color::Ok);
            else
                print((kind == Answer::Login ? i18n("login failed: error %1: %2") : i18n("error %1: %2")).arg(QString::number(err->id), err->msg),
                      Color::Error);
            continue;
        }
        if (line.startsWith(QLatin1String("notify"))) {
            print(queryUnescape(line), Color::Notify);
            continue;
        }
        if (help) {
            print(line);
            continue;
        }
        if (!pending_.isEmpty() && pending_.first() == Answer::Silent)
            continue;  // the keep-alive's own answer
        QStringList shown;
        for (const auto& item : parseItems(line)) {
            QStringList pairs;
            for (auto it = item.begin(); it != item.end(); ++it)
                pairs << (it.value().isEmpty() ? it.key() : QStringLiteral("%1: %2").arg(it.key(), it.value()));
            pairs.sort();
            shown << pairs.join(QLatin1Char('\n'));
        }
        print(shown.join(QStringLiteral("\n\n")));
    }
}

void QueryConsoleWindow::print(const QString& text, Color color)
{
    QString html = text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"));
    if (color != Color::Text) {
        // each on a light and on a dark field (the theme's)
        static const char* const kLight[] = {"", "#555555", "#1565c0", "#2e7d32", "#c62828", "#6a1b9a"};
        static const char* const kDark[] = {"", "#bdbdbd", "#90caf9", "#81c784", "#ff9e9e", "#d7a6e6"};
        const bool dark = output_->palette().color(QPalette::Base).lightness() < 128;
        html = QStringLiteral("<span style=\"color:%1\">%2</span>").arg(QLatin1String((dark ? kDark : kLight)[static_cast<int>(color)]), html);
    }
    output_->appendHtml(QStringLiteral("<span style=\"white-space:pre-wrap\">%1</span>").arg(html));  // names keep their double spaces
}

bool QueryConsoleWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == command_ && ev->type() == QEvent::KeyPress && !history_.isEmpty()) {
        const int key = static_cast<QKeyEvent*>(ev)->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down) {
            historyPos_ = std::clamp(historyPos_ + (key == Qt::Key_Up ? -1 : 1), 0, static_cast<int>(history_.size()));
            command_->setText(historyPos_ < history_.size() ? history_.at(historyPos_) : QString());
            return true;
        }
    }
    return QWidget::eventFilter(obj, ev);
}

}  // namespace doa
