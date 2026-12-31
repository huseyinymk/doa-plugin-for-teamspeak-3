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
#include "modules/mass_actions/messaging.h"

#include "core/general_settings.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/plugin.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/i18n.h"
#include "logic/punish_logic.h"
#include "logic/text_split.h"
#include "modules/mass_actions/common.h"
#include "modules/tools/offline_message.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

namespace doa::mass {
namespace {

IServerApi& api() { return Plugin::instance().api(); }

// Private messages: one step per (target, part); optional closing of the chat tabs TeamSpeak opens.
void sendPrivateMessages(uint64 sch, const QString& title, const PickerResult& r)
{
    const QStringList parts = splitMessage(r.message, TS3_MAX_SIZE_TEXTMESSAGE);
    QList<ActionStep> steps;
    QStringList nicks;
    for (anyID id : r.targets) {
        const QString n = targetName(sch, r, id);
        nicks << n;
        for (int i = 0; i < parts.size(); ++i) {
            const QString label = parts.size() > 1 ? i18n("%1 (part %2/%3)").arg(n, QString::number(i + 1), QString::number(parts.size())) : n;
            const QString part = parts.at(i);
            const QString uid = r.uids.value(id);
            steps.append({label, [sch, id, part, uid](const QByteArray& rc) {
                              return stillSameClient(sch, id, uid) ? api().sendPrivate(sch, id, part, rc) : kStepSkipped;
                          }});
        }
    }
    // The chat widget of this server tab, taken now: closing later never touches the chat of a tab shown meanwhile.
    const QPointer<QTabWidget> chat = r.closeChatTabs ? chatTabsOf(sch) : QPointer<QTabWidget>();
    const int tabsBefore = chat ? chat->count() : 0;
    const bool closeTabs = r.closeChatTabs;
    runSteps(sch, title, steps, r.excluded, [sch, closeTabs, chat, tabsBefore, nicks](const ActionSummary&) {
        if (!closeTabs)
            return;
        after(1000, [sch, chat, tabsBefore, nicks] {
            guarded("close chat tabs", [&] {
                const int closed = chat ? closeNewChatTabs(chat, tabsBefore, nicks) : -1;
                if (closed < 0)
                    printToTab(sch, i18n("Could not close the chat tabs automatically (start the action from the server tab you are looking at)."));
                else
                    logInfo(QStringLiteral("mass"), QStringLiteral("Closed %1 chat tabs").arg(closed));
            });
        });
    });
}

PickerOptions pokeOptions(const QString& title, const QString& description)
{
    PickerOptions o;
    o.title = title;
    o.description = description;
    o.actionButtonText = i18n("Poke %1 Clients");
    o.messageField = true;
    o.messageMax = 100;
    return o;
}

PickerOptions messageOptions(const QString& title, const QString& description)
{
    PickerOptions o;
    o.title = title;
    o.description = description;
    o.actionButtonText = i18n("Message %1 Clients");
    o.messageField = true;
    o.multiline = true;
    o.messageRequired = true;
    o.closeChatTabsOption = true;
    return o;
}

// ---------------------------------------------------------------- Message All Channels
// Visits every channel (moving yourself), posts the message there and returns to your channel.
class ChannelMessenger : public QObject {
  public:
    // home: the channel to return to, and its password (asked before the start when it has one). I may have been moved
    // elsewhere while that was asked: the password belongs to this channel only.
    ChannelMessenger(uint64 sch, QStringList parts, uint64 home, QString homePassword)
        : QObject(runtimeParent()), sch_(sch), parts_(std::move(parts)), homePassword_(std::move(homePassword)), home_(home)
    {
        ServerState& st = Plugin::instance().state();
        me_ = st.me(sch);
        for (const ChannelInfo& c : st.channels(sch))
            if (c.id != home_)
                channels_.append(c);
        channels_.append(st.channel(sch, home_));  // home last: we end where we started
        const GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
        // two commands per channel (move, message): a minimum gap even without Flood Protection
        delayMs_ = qMax(kMinGapMs, g.floodProtection ? g.floodIntervalMs : 0);
        // every callback below runs under the Mass Actions module's CrashGuard (safely)
        connect(&Hub::instance(), &Hub::clientMoved, this, [this](const ClientMoveEvent& ev) {
            if (ev.sch == sch_ && ev.clientId == me_ && state_ == WaitMove && ev.newChannel == channels_.at(index_).id)
                safely("Message All Channels move", [&] { arrived(); });
        });
        connect(&Hub::instance(), &Hub::serverError, this, [this](const ServerErrorEvent& ev) {
            if (ev.sch != sch_ || ev.returnCode != rc_)
                return;
            safely("Message All Channels answer", [&] { answer(ev); });
        });
        connect(&Hub::instance(), &Hub::connectStatusChanged, this, [this](uint64 sch, int status) {
            if (sch == sch_ && status == STATUS_DISCONNECTED)
                safely("Message All Channels disconnect", [&] {
                    cancelled_ = true;
                    timer_.stop();
                    state_ = Idle;
                    finish();
                });
        });
        connect(&Hub::instance(), &Hub::cancelRequested, this, [this] {
            cancelled_ = true;
            printToTab(sch_, i18n("Cancelling Message All Channels…"));
        });
        g_running = this;
        timer_.setSingleShot(true);
        connect(&timer_, &QTimer::timeout, this, [this] {
            safely("Message All Channels timeout", [&] {
                if (state_ == WaitMove)
                    skip(i18n("no response from server"));
                else if (state_ == WaitSend)
                    sent(false, i18n("no response from server"));
            });
        });
    }

    void start()
    {
        safely("Message All Channels", [&] { next(); });
    }

    uint64 sch() const { return sch_; }

  private:
    enum State { Idle, WaitMove, WaitSend };

    // Runs fn under CrashGuard; after an error (or once the module is disabled) the run stops without another command.
    void safely(const char* what, const std::function<void()>& fn)
    {
        if (finished_)
            return;
        if (guarded(what, fn))
            return;
        finished_ = true;
        state_ = Idle;
        timer_.stop();
        deleteLater();
    }

    void later(int ms, std::function<void()> fn)
    {
        after(ms, [this, fn = std::move(fn)] { safely("Message All Channels", fn); }, this);
    }

    void answer(const ServerErrorEvent& ev)
    {
        if (state_ == Idle)
            return;  // that step was already given up (timeout): a late answer starts nothing
        if (ev.error == ERROR_client_is_flooding && floodRetries_ < 5) {
            // the server's anti-flood: the same step again, later, and everything after it slower
            timer_.stop();
            ++floodRetries_;
            delayMs_ = qMin(qMax(delayMs_ * 2, 1000), 5000);
            const State retry = state_;
            state_ = Idle;
            later(delayMs_ * floodRetries_, [this, retry] { retry == WaitMove ? moveToCurrent() : sendPart(); });
            return;
        }
        if (state_ == WaitMove && ev.error != ERROR_ok)
            skip(ev.message);
        else if (state_ == WaitSend)
            sent(ev.error == ERROR_ok, ev.message);
    }

    void next()
    {
        ++index_;
        ServerState& st = Plugin::instance().state();
        if (!st.connected(sch_) || st.me(sch_) != me_)
            cancelled_ = true;  // reconnected meanwhile: my old client ID may be someone else's now
        if (cancelled_ || index_ >= channels_.size()) {
            finish();
            return;
        }
        floodRetries_ = 0;
        if (st.myChannel(sch_) == channels_.at(index_).id) {
            arrived();
            return;
        }
        moveToCurrent();
    }

    void moveToCurrent()
    {
        if (cancelled_) {
            finish();
            return;
        }
        state_ = WaitMove;
        rc_ = QString::fromUtf8(api().createReturnCode());
        timer_.start(4000);
        const uint64 target = channels_.at(index_).id;
        const unsigned e = api().move(sch_, me_, target, target == home_ ? homePassword_ : QString(), rc_.toUtf8());
        if (e != ERROR_ok)
            skip(errorText(e));
    }

    void arrived()
    {
        timer_.stop();
        partIndex_ = 0;
        sendPart();
    }

    void sendPart()
    {
        if (cancelled_) {
            finish();
            return;
        }
        state_ = WaitSend;
        rc_ = QString::fromUtf8(api().createReturnCode());
        timer_.start(4000);
        const unsigned e = api().sendChannel(sch_, channels_.at(index_).id, parts_.at(partIndex_), rc_.toUtf8());
        if (e != ERROR_ok)
            sent(false, errorText(e));
    }

    void sent(bool ok, const QString& error)
    {
        timer_.stop();
        if (!ok) {
            skip(error);
            return;
        }
        if (++partIndex_ < parts_.size()) {
            later(delayMs_, [this] { sendPart(); });
            return;
        }
        ++done_;
        state_ = Idle;
        later(delayMs_, [this] { next(); });
    }

    void skip(const QString& why)
    {
        timer_.stop();
        if (state_ == WaitMove && channels_.at(index_).id == home_)
            homeRefused_ = true;  // reported below; finish() does not try it again
        skipped_ << QStringLiteral("%1 (%2)").arg(channels_.at(index_).name, why);
        state_ = Idle;
        later(delayMs_, [this] { next(); });
    }

    void finish()
    {
        if (finished_)
            return;
        finished_ = true;
        state_ = Idle;
        timer_.stop();
        ServerState& st = Plugin::instance().state();
        if (!homeRefused_ && st.connected(sch_) && st.me(sch_) == me_ && st.myChannel(sch_) != home_)
            api().move(sch_, me_, home_, homePassword_, QByteArray());  // no DOA return code: TeamSpeak shows a failure itself
        QString text = withCount(i18n("Message All Channels: sent to %1 channels"), done_);
        if (!skipped_.isEmpty())
            text = i18n("%1, skipped %2:\n  %3").arg(text, QString::number(skipped_.size()), skipped_.join(QStringLiteral("\n  ")));
        if (cancelled_)
            text = i18n("%1 (cancelled)").arg(text);
        printToTab(sch_, text + QLatin1Char('.'));
        logInfo(QStringLiteral("mass"), QStringLiteral("Message All Channels: sent to %1, skipped %2%3")
                                            .arg(QString::number(done_), QString::number(skipped_.size()), cancelled_ ? QStringLiteral(" (cancelled)") : QString()));
        deleteLater();
    }

  public:
    static constexpr int kMinGapMs = 200;
    static inline QPointer<ChannelMessenger> g_running;  // one run at a time

  private:

    uint64 sch_;
    QStringList parts_;
    QString homePassword_;
    uint64 home_ = 0;
    anyID me_ = 0;
    QList<ChannelInfo> channels_;
    int index_ = -1, partIndex_ = 0, done_ = 0, delayMs_ = 0, floodRetries_ = 0;
    State state_ = Idle;
    QString rc_;
    QStringList skipped_;
    bool cancelled_ = false, finished_ = false, homeRefused_ = false;
    QTimer timer_;
};

void messageAllChannels(uint64 sch)
{
    if (!Plugin::instance().state().connected(sch)) {
        printToTab(i18n("Not connected to a server."));
        return;
    }
    if (refuseWhileBusy(sch))
        return;
    const QString serverUid = Plugin::instance().state().serverUid(sch);  // the window is for this server only
    const int count = static_cast<int>(Plugin::instance().state().channels(sch).size());
    auto* w = new QWidget(mainWindowWidget(), Qt::Window);
    w->setObjectName(QStringLiteral("doa_channels_message"));
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->setWindowTitle(i18n("DOA Plugin - Message All Channels"));
    auto* label = new QLabel(i18n("You will be moved through every channel (%1) and the message is posted in each one; "
                                  "then you return to your channel. Channels you cannot enter are skipped.")
                                 .arg(count),
                             w);
    label->setWordWrap(true);
    auto* edit = new QPlainTextEdit(w);
    edit->setObjectName(QStringLiteral("message"));
    auto* run = new QPushButton(withCount(i18n("Send to %1 Channels"), count), w);
    run->setObjectName(QStringLiteral("run"));
    run->setEnabled(false);
    auto* cancel = new QPushButton(i18n("Cancel"), w);
    cancel->setObjectName(QStringLiteral("cancel"));
    QObject::connect(edit, &QPlainTextEdit::textChanged, run, [edit, run] { run->setEnabled(!edit->toPlainText().trimmed().isEmpty()); });
    QObject::connect(cancel, &QPushButton::clicked, w, &QWidget::close);
    QObject::connect(run, &QPushButton::clicked, w, [w, edit, sch, serverUid] {
        guarded("Message All Channels", [&] {
            if (refuseWhileBusy(sch))  // something started while this window was open: the text stays
                return;
            ServerState& st = Plugin::instance().state();
            if (!st.connected(sch)) {
                printToTab(i18n("Not connected to a server."));
                return;
            }
            if (!onServer(sch, serverUid)) {
                printToTab(sch, i18n("This tab is connected to another server now: nothing was sent. Open Message All Channels again for this one."));
                return;
            }
            const ChannelInfo home = st.channel(sch, st.myChannel(sch));
            const QPointer<QWidget> window(w);
            const auto inHome = [&st, sch, &home] {
                const QList<ClientInfo> clients = st.clients(sch);
                return std::count_if(clients.cbegin(), clients.cend(), [&](const ClientInfo& c) { return c.channel == home.id; });
            };
            if (const ChannelSnapshot kind = st.snapshot(sch, home.id); !kind.permanent && !kind.semiPermanent && inHome() <= 1) {
                const bool send = askYesNo(w, i18n("Your channel \"%1\" is temporary and nobody else is in it: the server may delete it when you leave it.\n\n"
                                                   "Send the message to all channels anyway?")
                                                  .arg(home.name));
                if (!window || !send || refuseWhileBusy(sch) || !onServer(sch, serverUid))
                    return;
            }
            // The way back into my own channel needs its password (unless my permissions skip it): ask now, not at the end.
            QString homePassword;
            if (home.password) {
                const auto pw = askPassword(w, home.name,
                                            i18n("Your channel \"%1\" has a password. Enter it so you can return there at the end\n"
                                                 "(leave empty if your permissions let you skip it):"));
                if (!window || !pw)
                    return;
                if (refuseWhileBusy(sch) || !onServer(sch, serverUid))
                    return;  // changed while the password dialog was open
                homePassword = *pw;
            }
            const QStringList parts = splitMessage(edit->toPlainText(), TS3_MAX_SIZE_TEXTMESSAGE);
            (new ChannelMessenger(sch, parts, home.id, homePassword))->start();
            w->close();
        });
    });
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(run);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(w);
    l->addWidget(label);
    l->addWidget(edit, 1);
    l->addLayout(buttons);
    w->resize(480, 260);
    w->show();
}

}  // namespace

bool massActionBusy() { return Plugin::instance().queue().running() || ChannelMessenger::g_running || Reservation::active(); }

bool visitingChannels(uint64 sch) { return ChannelMessenger::g_running && ChannelMessenger::g_running->sch() == sch; }

void pokeAll(uint64 sch)
{
    PickerOptions o = pokeOptions(i18n("Poke All Clients"), i18n("Send a poke to every selected client on the server."));
    o.everyone = true;
    pick(sch, o, [sch](const PickerResult& r) {
        const QString msg = r.message;
        runForTargets(sch, i18n("Poke All Clients"), r, [sch, msg](anyID id, const QByteArray& rc) { return api().poke(sch, id, msg, rc); });
    });
}

void messageAll(uint64 sch)
{
    PickerOptions o = messageOptions(i18n("Message All Clients"), i18n("Send a private message to every selected client on the server."));
    o.everyone = true;
    pick(sch, o, [sch](const PickerResult& r) { sendPrivateMessages(sch, i18n("Message All Clients"), r); });
}

QList<MenuItemSpec> messagingTopItems()
{
    const QString sub = I18N_NOOP("Mass Actions");
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Poke All Clients…"), sub, false, [](uint64 sch, uint64) { pokeAll(sch); }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Message All Clients…"), sub, false, [](uint64 sch, uint64) { messageAll(sch); }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Offline Message All Clients…"), sub, false, [](uint64 sch, uint64) {
                      PickerOptions o = messageOptions(i18n("Offline Message All Clients"),
                                                       i18n("Store an offline message (TeamSpeak inbox) for every selected client."));
                      o.everyone = true;
                      o.subjectMax = kOfflineSubjectMax;
                      o.messageMax = kOfflineMessageMax;
                      o.closeChatTabsOption = false;
                      o.actionButtonText = i18n("Send to %1 Clients");
                      pick(sch, o, [sch](const PickerResult& r) {
                          const QString subject = r.subject.isEmpty() ? QStringLiteral("Message") : r.subject;
                          const QString msg = r.message;
                          QList<ActionStep> steps;  // by unique ID: it reaches those who leave before their turn too
                          for (anyID id : r.targets)
                              steps.append({targetName(sch, r, id), [sch, uid = r.uids.value(id), subject, msg](const QByteArray& rc) {
                                                return api().offlineMessage(sch, uid, subject, msg, rc);
                                            }});
                          runSteps(sch, i18n("Offline Message All Clients"), std::move(steps), r.excluded);
                      });
                  }});
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Message All Channels…"), sub, false, [](uint64 sch, uint64) { messageAllChannels(sch); }});
    return items;
}

QList<MenuItemSpec> messagingChannelItems()
{
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Message All Clients in Channel…"), QString(), false, [](uint64 sch, uint64 cid) {
                      PickerOptions o = messageOptions(i18n("Message All Clients in Channel"),
                                                       i18n("Send a private message to every selected client in \"%1\".")
                                                           .arg(Plugin::instance().state().channel(sch, cid).name));
                      o.filter = [cid](const ClientInfo& c) { return c.channel == cid; };
                      pick(sch, o, [sch](const PickerResult& r) { sendPrivateMessages(sch, i18n("Message All Clients in Channel"), r); });
                  }});
    items.append({PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Poke All Clients in Channel…"), QString(), false, [](uint64 sch, uint64 cid) {
                      PickerOptions o = pokeOptions(i18n("Poke All Clients in Channel"),
                                                    i18n("Send a poke to every selected client in \"%1\".").arg(Plugin::instance().state().channel(sch, cid).name));
                      o.filter = [cid](const ClientInfo& c) { return c.channel == cid; };
                      pick(sch, o, [sch](const PickerResult& r) {
                          const QString msg = r.message;
                          runForTargets(sch, i18n("Poke All Clients in Channel"), r, [sch, msg](anyID id, const QByteArray& rc) { return api().poke(sch, id, msg, rc); });
                      });
                  }});
    return items;
}

}  // namespace doa::mass
