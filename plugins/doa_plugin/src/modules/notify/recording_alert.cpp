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
#include "modules/notify/recording_alert.h"

#include "core/hub.h"
#include "core/mic_control.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "logic/notify/recording_logic.h"
#include "modules/protection/context.h"
#include "ui/recording_alert_page.h"
#include "ui/settings_window.h"
#include "ui/tray_notify.h"

namespace doa {

namespace {
const QString& sectionKey()
{
    static const QString k = QString::fromLatin1("recordingAlert");
    return k;
}
const QString& micOwner()
{
    static const QString k = QString::fromLatin1("recording");
    return k;
}
bool isRecording(uint64 sch, anyID client)
{
    int v = 0;
    return ts3().getClientVariableAsInt && ts3().getClientVariableAsInt(sch, client, CLIENT_IS_RECORDING, &v) == ERROR_ok && v != 0;
}
bool micMuted(uint64 sch)
{
    int v = 0;
    return ts3().getClientSelfVariableAsInt && ts3().getClientSelfVariableAsInt(sch, CLIENT_INPUT_MUTED, &v) == ERROR_ok && v != 0;
}
}  // namespace

RecordingConfig RecordingConfig::load()
{
    const QJsonObject o = prot::globalSection(sectionKey());
    RecordingConfig c;
    c.enabled = o.value(QStringLiteral("enabled")).toBool(true);
    c.wholeServer = o.value(QStringLiteral("wholeServer")).toBool(false);
    if (o.contains(QStringLiteral("scope")))
        c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    c.chatLine = o.value(QStringLiteral("chatLine")).toBool(true);
    c.sound = o.value(QStringLiteral("sound")).toBool(false);  // TeamSpeak plays its own recording sound
    c.tray = o.value(QStringLiteral("tray")).toBool(false);
    NotifyAction def;
    def.kind = NotifyAction::Message;
    def.text = QStringLiteral("Please do not record me, {nickname}.");
    c.notifyRecorder = NotifyAction::fromJson(o.value(QStringLiteral("notifyRecorder")).toObject(), def);
    c.muteMic = o.value(QStringLiteral("muteMic")).toBool(false);
    c.notifyStop = o.value(QStringLiteral("notifyStop")).toBool(true);
    c.exemptTrusted = o.value(QStringLiteral("exemptTrusted")).toBool(false);
    return c;
}

void RecordingConfig::save() const
{
    prot::saveGlobalSection(sectionKey(), {{QStringLiteral("enabled"), enabled},
                                           {QStringLiteral("wholeServer"), wholeServer},
                                           {QStringLiteral("scope"), scope.toJson()},
                                           {QStringLiteral("chatLine"), chatLine},
                                           {QStringLiteral("sound"), sound},
                                           {QStringLiteral("tray"), tray},
                                           {QStringLiteral("notifyRecorder"), notifyRecorder.toJson()},
                                           {QStringLiteral("muteMic"), muteMic},
                                           {QStringLiteral("notifyStop"), notifyStop},
                                           {QStringLiteral("exemptTrusted"), exemptTrusted}});
    emit Hub::instance().protectionSettingsChanged();
}

void RecordingAlertModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("recording"), I18N_NOOP("Recording Alert"), [] { return new RecordingAlertPage; }});
    if (!Plugin::instance().ready())
        return;
    config_ = RecordingConfig::load();
    const auto recheck = [this] {
        config_ = RecordingConfig::load();
        for (uint64 sch : lastCount_.keys())
            updateMic(sch);  // the option may have been switched off (or on while someone records)
    };
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, recheck);
    connect(&Hub::instance(), &Hub::trustedClientChanged, this, recheck);
    // Enabled or reloaded while connected (Addons > Plugins): who records in the open tabs is no news. Remembered at
    // once (an update of theirs may come right after); the microphone rule follows once TeamSpeak loaded the plugin.
    uint64* handlers = nullptr;
    if (ts3().getServerConnectionHandlerList && ts3().getServerConnectionHandlerList(&handlers) == ERROR_ok) {
        for (uint64* p = handlers; *p; ++p)
            if (Plugin::instance().state().connected(*p) && !prot::isForeignTab(*p)) {
                rememberRecorders(*p);
                after(0, [this, sch = *p] { updateMic(sch); }, this);
            }
        ts3().freeMemory(handlers);
    }
}

bool RecordingAlertModule::announces(uint64 sch) const
{
    return config_.enabled && config_.scope.appliesTo(Plugin::instance().state().serverUid(sch));
}

void RecordingAlertModule::rememberRecorders(uint64 sch)
{
    const MyConnections mine = prot::myConnections();
    anyID* ids = nullptr;
    if (ts3().getClientList && ts3().getClientList(sch, &ids) == ERROR_ok && ids) {
        for (anyID* p = ids; *p; ++p)
            if (!mine.isMyClient(sch, *p) && isRecording(sch, *p))
                recording_.insert({sch, *p});
        ts3().freeMemory(ids);
    }
}

void RecordingAlertModule::scan(uint64 sch)
{
    if (!Plugin::instance().state().connected(sch) || prot::isForeignTab(sch))
        return;
    awaitingScan_.remove(sch);
    anyID* ids = nullptr;
    if (ts3().getClientList && ts3().getClientList(sch, &ids) == ERROR_ok && ids) {
        for (anyID* p = ids; *p; ++p)
            check(sch, *p, false);
        ts3().freeMemory(ids);
    }
    updateMic(sch);  // also with nobody recording: the tab is known from now on
}

QList<MenuItemSpec> RecordingAlertModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Recording Alert…"), I18N_NOOP("Protection"), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("recording")); }}};
}

void RecordingAlertModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        for (auto it = recording_.begin(); it != recording_.end();)
            it = it->first == sch ? recording_.erase(it) : std::next(it);
        lastCount_.remove(sch);
        // DOA keeps holding the microphone: without a connection it cannot be given back, and TeamSpeak may keep the
        // tab muted. The scan after the reconnect decides.
        if (micArbiter(sch).held())
            awaitingScan_.insert(sch);
        return;
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch))
        return;
    after(3000, [this, sch, n = ++connection_[sch]] {
        if (connection_.value(sch) == n)
            scan(sch);  // someone may already be recording
    }, this);
}

void RecordingAlertModule::onClientUpdated(uint64 sch, anyID client)
{
    if (prot::isForeignTab(sch))
        return;
    if (client != Plugin::instance().state().me(sch)) {
        check(sch, client, false);
        if (config_.muteMic && recording_.contains({sch, client}))
            updateMic(sch);  // a group of theirs may be trusted now, or not any more
    } else if (!awaitingScan_.contains(sch)) {
        micArbiter(sch).sync();  // a manual unmute is seen at once, also for Away's hold (one look for both owners)
    }
}

void RecordingAlertModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    const QPair<uint64, anyID> key{ev.sch, ev.clientId};
    if (ev.newChannel == 0) {
        recording_.remove(key);
        updateMic(ev.sch);
        return;
    }
    ServerState& st = Plugin::instance().state();
    if (ev.clientId == st.me(ev.sch)) {
        // I changed channel: the recorders around me are others now
        if (!config_.wholeServer && announces(ev.sch))
            for (const auto& r : QSet<QPair<uint64, anyID>>(recording_))
                if (r.first == ev.sch && st.channelOf(ev.sch, r.second) == ev.newChannel)
                    alert(ev.sch, r.second, true);
        lastCount_.remove(ev.sch);
        updateMic(ev.sch);
        return;
    }
    // a recorder came into my channel (with the "my channel" scope that is when it starts to concern me)
    if (recording_.contains(key) && !config_.wholeServer && ev.newChannel == st.myChannel(ev.sch) && announces(ev.sch) && isRecording(ev.sch, ev.clientId))
        alert(ev.sch, ev.clientId, true);
    check(ev.sch, ev.clientId, true);
    updateMic(ev.sch);
}

void RecordingAlertModule::check(uint64 sch, anyID client, bool fromMove)
{
    ServerState& st = Plugin::instance().state();
    if (client == st.me(sch))
        return;
    const QPair<uint64, anyID> key{sch, client};
    const bool was = recording_.contains(key);
    const bool now = isRecording(sch, client);
    const RecChange change = recordingChange(was, now);
    if (change == RecChange::None || prot::myConnections().isMyClient(sch, client))  // (my other tabs are no strangers)
        return;
    if (now)
        recording_.insert(key);
    else
        recording_.remove(key);
    if (!fromMove || change == RecChange::Started)
        if (announces(sch) && inScope(st.channelOf(sch, client), st.myChannel(sch), config_.wholeServer))
            if (change == RecChange::Started || config_.notifyStop)
                alert(sch, client, change == RecChange::Started);
    updateMic(sch);
}

bool RecordingAlertModule::alertsFirst(uint64 sch, anyID client) const
{
    ServerState& st = Plugin::instance().state();
    for (uint64 tab : prot::myConnections().sameServer(sch)) {
        if (tab == sch)
            break;
        const uint64 where = st.channelOf(tab, client);  // 0: that tab does not see them
        if (where && inScope(where, st.myChannel(tab), config_.wholeServer))
            return false;
    }
    return true;
}

void RecordingAlertModule::alert(uint64 sch, anyID client, bool started)
{
    ServerState& st = Plugin::instance().state();
    const ClientInfo c = st.client(sch, client);
    if (config_.exemptTrusted && prot::isTrusted(sch, client, c.uid))
        return;
    const QString where = st.channel(sch, c.channel).name;
    const QString text = started ? i18n("%1 is recording (channel %2).").arg(c.nickname, where)
                                 : i18n("%1 stopped recording.").arg(c.nickname);
    if (config_.chatLine)
        printToTab(sch, text);
    if (!alertsFirst(sch, client))
        return;  // one sound, one notification
    if (config_.sound)
        playTeamSpeakSound(sch, started ? QStringLiteral("neutral_recording_started_currentchannel.wav")
                                        : QStringLiteral("neutral_recording_stopped_currentchannel.wav"));
    if (config_.tray)
        showTrayMessage(QStringLiteral("DOA Plugin"), text);
    if (started && config_.notifyRecorder.enabled) {
        const qint64 now = monoMs();
        if (now - lastPoke_.value(c.uid, 0) >= 60000) {
            lastPoke_.insert(c.uid, now);
            prot::sendNotify(this, I18N_NOOP("Recording Alert"), sch, client, config_.notifyRecorder, {{QStringLiteral("nickname"), c.nickname}});
        }
    }
}

void RecordingAlertModule::updateMic(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch) || awaitingScan_.contains(sch))
        return;
    const bool option = config_.muteMic && config_.scope.appliesTo(st.serverUid(sch));
    int inMyChannel = 0;
    bool trustedOnes = false;  // somebody trusted records in my channel
    if (option) {
        uint64 mine = 0;
        ts3().getChannelOfClient(sch, st.me(sch), &mine);
        for (const auto& key : std::as_const(recording_)) {
            uint64 theirs = 0;  // one cheap call instead of the whole client record
            if (key.first != sch || ts3().getChannelOfClient(sch, key.second, &theirs) != ERROR_ok || theirs != mine || mine == 0)
                continue;
            if (config_.exemptTrusted && prot::isTrusted(sch, key.second))
                trustedOnes = true;
            else
                ++inMyChannel;
        }
    }
    MicArbiter& mic = micArbiter(sch);  // shared with Away: DOA's mute ends only when neither needs it
    mic.sync();                          // unmuted by hand meanwhile: the user decides
    const QString& owner = micOwner();
    const RecMicStep step = recordingMicStep(option, inMyChannel, lastCount_.value(sch, 0), mic.holds(owner));
    lastCount_.insert(sch, step.seen);
    if (step.release) {
        const bool wasMuted = micMuted(sch);
        mic.release(owner);
        if (wasMuted && !micMuted(sch))
            printToTab(sch, option && !trustedOnes ? i18n("Your microphone is on again (nobody in your channel records any more).")
                                                   : i18n("Your microphone is on again."));
    }
    if (step.acquire) {
        const bool wasMuted = micMuted(sch);
        mic.acquire(owner);
        if (!wasMuted && micMuted(sch))
            printToTab(sch, i18n("Your microphone was muted while someone in your channel records."));
    }
}

}  // namespace doa
