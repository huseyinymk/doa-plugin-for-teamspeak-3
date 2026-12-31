// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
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
#include "core/plugin.h"

#include "core/action_queue.h"
#include "core/general_settings.h"
#include "core/commands.h"
#include "core/event_bus.h"
#include "core/event_log.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/menu_manager.h"
#include "core/mic_control.h"
#include "core/module.h"
#include "core/modules.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/bbcode.h"
#include "logic/i18n.h"
#include "core/sqlite_db.h"
#include "core/trusted_list.h"
#include "plugin_info.h"
#include "ui/dialogs.h"

#include <QApplication>
#include <QClipboard>
#include <QCommonStyle>
#include <QDir>
#include <QMimeData>
#include <QMutex>
#include <QPointer>
#include <QThread>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QWidget>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace doa {
namespace {
TS3Functions g_funcs{};
}

const TS3Functions& ts3() { return g_funcs; }

namespace {
QObject* g_runtime = nullptr;
QMutex g_runtimeMutex;  // runOnGui may post from another thread while the GUI thread deletes the runtime parent
}

QTimer* after(int ms, std::function<void()> fn, QObject* owner)
{
    auto* t = new QTimer(owner ? owner : runtimeParent());
    t->setSingleShot(true);
    // an exception must not escape into Qt's event loop (that would end TeamSpeak): CrashGuard catches it and
    // disables the owner when it is a module, as for an exception in one of its events
    QPointer<Module> module = qobject_cast<Module*>(owner);
    QObject::connect(t, &QTimer::timeout, t, [t, module, fn = std::move(fn)] {
        t->deleteLater();
        if (module && !module->enabled())
            return;  // scheduled after CrashGuard disabled it (its timers of that moment were stopped)
        CrashGuard::run(module.data(), "delayed call", fn);
    });
    t->start(ms);
    return t;
}

void onTimeout(QTimer& timer, Module* module, std::function<void()> fn)
{
    QObject::connect(&timer, &QTimer::timeout, module, [module, fn = std::move(fn)] { CrashGuard::run(module, "timer", fn); });
}

void releaseStyleCache()
{
    // Qt's common style keeps a copy of the last item-view entry it laid out (its text included) until the
    // application exits. If that was one of our lists, the text can point at a string literal inside this DLL,
    // which TeamSpeak's exit then reads after the DLL is gone (crash in ~QCommonStylePrivate). Lay out a
    // throw-away entry with heap text so the cache holds nothing of ours.
    // Every style object has a cache of its own. TeamSpeak uses a style sheet: QApplication::style() is a
    // QStyleSheetStyle whose base style (the Windows Vista style, its child object) lays out the entries, except where
    // the sheet has "::item" rules (DOA's Dark theme): then the QStyleSheetStyle does it, in its own cache. Its virtual
    // function without a widget only reaches the base style, so QCommonStyle's function is called on each object itself.
    // A widget with a style sheet of its own has its own style object too.
    if (!qApp)
        return;
    QList<QStyle*> styles;
    const auto add = [&styles](QStyle* s) {
        if (s && !styles.contains(s))
            styles.append(s);
    };
    add(qApp->style());
    if (qApp->style())
        for (QStyle* s : qApp->style()->findChildren<QStyle*>())
            add(s);
    for (QStyle* s : qApp->findChildren<QStyle*>())
        add(s);
    for (QWidget* w : QApplication::allWidgets())
        add(w->style());
    int released = 0;
    for (QStyle* s : std::as_const(styles)) {
        auto* common = qobject_cast<QCommonStyle*>(s);
        if (!common)
            continue;  // no item-view cache
        QStyleOptionViewItem opt;
        opt.text = QString::fromLatin1("x").repeated(2);  // heap data owned by Qt
        opt.features = QStyleOptionViewItem::HasDisplay;
        opt.rect = QRect(0, 0, 17, 13);
        common->QCommonStyle::subElementRect(QStyle::SE_ItemViewItemText, &opt, nullptr);
        ++released;
    }
    logInfo(QStringLiteral("core"), QStringLiteral("Released the item-view cache of %1 style object(s)").arg(released));
}

namespace {
// `p` lies in this DLL: a string literal, whose memory goes with it.
bool inThisModule(const void* p)
{
    constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
    HMODULE ours = nullptr, its = nullptr;
    return GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(&g_funcs), &ours) && GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(p), &its) && its == ours;
}
}  // namespace

void releaseSharedTexts()
{
    // Two Qt objects outlive our windows and share their texts (QString copies share the data, a literal's is in this DLL).
    // Both were seen to crash an application that unloads the DLL and goes on.
    if (!qApp)
        return;
    // Ctrl+C in one of our edit fields or lists: Qt puts the widget's own text on the clipboard and reads it when
    // somebody pastes, at the latest when TeamSpeak exits. (Only data this application put there has the class
    // QMimeData; anything else would be fetched from another program.)
    // The text is replaced inside that object by the same text on the heap. Putting new data on the clipboard instead
    // lost it in 6 of 13 exits (the reason is not known); this way 12 of 12 exits kept it.
    const QMimeData* copied = QGuiApplication::clipboard()->mimeData();
    if (copied && qstrcmp(copied->metaObject()->className(), "QMimeData") == 0)
        if (const QString text = copied->text(); inThisModule(text.constData()))
            const_cast<QMimeData*>(copied)->setText(QString(text.constData(), text.size()));
    // The tool tip window has no parent; after its widget closed it waits for a deferred delete.
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->inherits("QTipLabel"))
            delete w;
}

QObject* runtimeParent()
{
    QMutexLocker lock(&g_runtimeMutex);
    if (!g_runtime) {
        g_runtime = new QObject;
        // created on another thread (runOnGui from a worker): queued calls must run on the GUI thread
        if (qApp && QThread::currentThread() != qApp->thread())
            g_runtime->moveToThread(qApp->thread());
    }
    return g_runtime;
}

void postToRuntime(std::function<void()> fn)
{
    QObject* target = runtimeParent();
    QMutexLocker lock(&g_runtimeMutex);
    if (target == g_runtime)  // not deleted meanwhile by shutdown
        QMetaObject::invokeMethod(target, std::move(fn), Qt::QueuedConnection);
}

namespace {
QString g_chatTextColor;  // "#rrggbb" while a DOA theme is on (TeamSpeak prints plugin lines in dark blue)

QByteArray pluginLine(const QString& text, const QString& url = QString())
{
    QString line = QStringLiteral("[b][DOA Plugin][/b] ") + withoutTags(text);  // names of others may hold BBCode
    if (!url.isEmpty())
        line += QStringLiteral(" [url]%1[/url]").arg(url);
    return (g_chatTextColor.isEmpty() ? line : QStringLiteral("[color=%1]%2[/color]").arg(g_chatTextColor, line)).toUtf8();
}
}  // namespace

void setChatTextColor(const QString& color) { g_chatTextColor = color; }

void printToTab(const QString& text)
{
    if (!g_funcs.printMessageToCurrentTab)
        return;
    g_funcs.printMessageToCurrentTab(pluginLine(text).constData());
}

void printLinkToTab(const QString& text, const QString& url)
{
    if (g_funcs.printMessageToCurrentTab)
        g_funcs.printMessageToCurrentTab(pluginLine(text, url).constData());
}

void printToTab(uint64 sch, const QString& text)
{
    if (!g_funcs.printMessage) {
        printToTab(text);
        return;
    }
    g_funcs.printMessage(sch, pluginLine(text).constData(), PLUGIN_MESSAGE_TARGET_SERVER);
}

void closeDoaWindows()
{
    // Synchronous delete: after ts3plugin_shutdown TeamSpeak unloads the DLL, so a deferred delete would
    // later run destructor code that is gone. QPointer guards against windows deleted by a sibling's close.
    QList<QPointer<QWidget>> windows;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName().startsWith(QLatin1String("doa_")))
            windows.append(w);
    for (const QPointer<QWidget>& w : windows) {
        if (!w)
            continue;
        w->setAttribute(Qt::WA_DeleteOnClose, false);
        w->close();
        delete w.data();
    }
}

Plugin& Plugin::instance()
{
    static Plugin p;
    return p;
}

Plugin::Plugin()
    : bus_(std::make_unique<EventBus>()),
      commands_(std::make_unique<Commands>([](const QString& s) { printToTab(s); })),
      menus_(std::make_unique<MenuManager>()),
      state_(std::make_unique<ServerState>()),
      api_(std::make_unique<Ts3ServerApi>()),
      queue_(std::make_unique<ActionQueue>([this] { return api_->createReturnCode(); }))
{
    QObject::connect(queue_.get(), &ActionQueue::finished, [](const ActionSummary& s) { s.sch ? printToTab(s.sch, s.format()) : printToTab(s.format()); });
    commands_->setCancelHandler([] { emit Hub::instance().cancelRequested(); });
    QObject::connect(&Hub::instance(), &Hub::cancelRequested, [this] {
        if (queue_->running()) {
            const uint64 sch = queue_->sch();
            queue_->cancel();
            sch ? printToTab(sch, i18n("Cancelling the running action…")) : printToTab(i18n("Cancelling the running action…"));
        }
    });
}

Plugin::~Plugin() = default;

void Plugin::setFunctions(const TS3Functions& funcs) { g_funcs = funcs; }

void Plugin::setPluginId(const char* id) { pluginId_ = QString::fromUtf8(id ? id : ""); }

void Plugin::addModule(std::unique_ptr<Module> module)
{
    bus_->add(module.get());
    modules_.push_back(std::move(module));
}

QString dataDirFor(const QString& configPath, const QStringList& arguments)
{
    const QString option = QStringLiteral("--doa-data=");
    for (const QString& a : arguments)
        if (const QString dir = QDir::fromNativeSeparators(a.mid(option.size())); a.startsWith(option) && QDir::isAbsolutePath(dir))
            return QDir::cleanPath(dir);
    return QDir::cleanPath(QDir(configPath).filePath(QStringLiteral("doa-plugin")));
}

void Plugin::openData(const QString& dataDir)
{
    closeData();
    settings_ = std::make_unique<SettingsStore>(dataDir);
    trusted_ = std::make_unique<TrustedList>(*settings_);
}

void Plugin::closeData()
{
    trusted_.reset();  // refers to the settings
    settings_.reset();
}

int Plugin::init()
{
    char configPath[1024] = {};
    if (g_funcs.getConfigPath)
        g_funcs.getConfigPath(configPath, sizeof configPath);
    const QString dataDir = dataDirFor(QString::fromUtf8(configPath), QCoreApplication::arguments());
    Logger::init(QDir(dataDir).filePath(QStringLiteral("logs")));
    logInfo(QStringLiteral("core"), QStringLiteral("init, data dir %1").arg(QDir::toNativeSeparators(dataDir)));
    char* libVersion = nullptr;
    if (g_funcs.getClientLibVersion && g_funcs.getClientLibVersion(&libVersion) == ERROR_ok && libVersion) {
        logInfo(QStringLiteral("core"), QStringLiteral("TeamSpeak client library %1, Qt %2").arg(QString::fromUtf8(libVersion), QString::fromLatin1(qVersion())));
        g_funcs.freeMemory(libVersion);
    }

    openData(dataDir);
    setLanguage(GeneralSettings::load(*settings_).language);
    logInfo(QStringLiteral("core"), QStringLiteral("language %1").arg(currentLanguage()));

    commands_->setFallback([this](uint64 sch, const QStringList& args) {
        bool handled = false;
        bus_->each("onCommand", [&](Module* m) { handled = handled || m->onCommand(sch, args); });
        return handled;
    });

    if (modules_.empty())
        registerDefaultModules();
    bus_->each("init", [](Module* m) { m->init(); });

    QList<MenuItemSpec> specs;
    QList<HotkeySpec> hotkeys;
    bus_->each("menuItems", [&](Module* m) {
        for (MenuItemSpec s : m->menuItems()) {
            s.owner = m;
            specs.append(s);
        }
        for (HotkeySpec h : m->hotkeys()) {
            if (!h.keyword.startsWith(QLatin1String("doa_")))
                h.keyword.prepend(QStringLiteral("doa_"));
            h.owner = m;
            hotkeys.append(h);
        }
    });
    menus_->setSpecs(specs);
    menus_->setHotkeys(hotkeys);
    menus_->installTopMenu();

    // Already-open connections (plugin enabled while connected)
    uint64* handlers = nullptr;
    if (g_funcs.getServerConnectionHandlerList && g_funcs.getServerConnectionHandlerList(&handlers) == ERROR_ok) {
        for (uint64* p = handlers; *p; ++p)
            if (state_->connected(*p)) {
                state_->serverName(*p);  // kept, as after every connect
                state_->refreshGroups(*p);
            }
        g_funcs.freeMemory(handlers);
    }

    if (g_funcs.logMessage)
        g_funcs.logMessage(PLUGIN_NAME " v" PLUGIN_VERSION " loaded", LogLevel_INFO, PLUGIN_NAME, 0);
    return 0;
}

void Plugin::shutdown()
{
    // No new requests/timers may start during shutdown: drop summary/undo listeners, then stop silently.
    QObject::disconnect(queue_.get(), &ActionQueue::finished, nullptr, nullptr);
    queue_->abort();
    const auto& mods = bus_->modules();
    // every module, also one CrashGuard disabled: its resources (database connection, local mutes) must go
    for (auto it = mods.rbegin(); it != mods.rend(); ++it)
        CrashGuard::run(*it, "shutdown", [m = *it] { m->shutdown(); });
    SqliteDb::closeAll();  // a database whose module's shutdown failed: never left to a static destructor at unload
    releaseAllMicArbiters();  // a microphone DOA muted (Away, Recording Alert) is never left muted
    state_->shutdown();
    // Delays owned by a module (doa::after(…, module)) must not fire any more: modules live until the DLL unloads.
    for (Module* m : mods)
        for (QTimer* t : m->findChildren<QTimer*>())
            t->stop();
    menus_->uninstall();
    closeDoaWindows();
    releaseStyleCache();
    releaseSharedTexts();
    // helper objects, their timers and every call still queued to it. Not under the mutex: a helper's destructor may
    // ask for the runtime parent (it gets the one being deleted, whose remaining children and queued calls go with it).
    QObject* runtime = nullptr;
    {
        QMutexLocker lock(&g_runtimeMutex);
        runtime = g_runtime;
    }
    delete runtime;
    {
        QMutexLocker lock(&g_runtimeMutex);
        g_runtime = nullptr;
    }
    if (settings_)
        settings_->save();
    logInfo(QStringLiteral("core"), QStringLiteral("shutdown"));
    Logger::shutdown();
}

int Plugin::processCommand(uint64 sch, const char* command)
{
    bool handled = true;  // "/doa" is ours, also when it fails
    CrashGuard::run(nullptr, "command", [&] { handled = commands_->handle(sch, QString::fromUtf8(command ? command : "")); });
    return handled ? 0 : 1;
}

void Plugin::initMenus(PluginMenuItem*** menuItems, char** menuIcon) { menus_->fillSdkMenus(menuItems, menuIcon); }

void Plugin::initHotkeys(PluginHotkey*** hotkeys) { menus_->fillHotkeys(hotkeys); }

void Plugin::onMenuItem(uint64 sch, PluginMenuType type, int menuItemId, uint64 selectedItemId)
{
    menus_->onSdkMenuItem(sch, type, menuItemId, selectedItemId);
}

void Plugin::onHotkey(const char* keyword)
{
    // like a menu click: never inside TeamSpeak's callback (a handler may open a modal dialog)
    const QString k = QString::fromUtf8(keyword ? keyword : "");
    postToRuntime([this, k] {
        if (!menus_->hotkeyUnavailable(k))
            bus_->each("onHotkey", [&](Module* m) { m->onHotkey(k); });
    });
}

void Plugin::onConnectStatus(uint64 sch, int status, unsigned error)
{
    const auto log = [&] {
        if (!evlog::active())
            return;
        static const QString names[] = {I18N_NOOP("disconnected"), I18N_NOOP("connecting"), I18N_NOOP("connected"), I18N_NOOP("establishing connection"),
                                        I18N_NOOP("connection established")};
        const QString what = status >= 0 && status < 5 ? i18n(names[status]) : QString::number(status);
        evlog::emitEvent(sch, QStringLiteral("Connection"), i18n("My connection: %1%2").arg(what, error ? i18n(" (error %1)").arg(error) : QString()), true);
    };
    if (status == STATUS_DISCONNECTED)
        log();  // the server's name is forgotten next
    state_->onConnectStatus(sch, status);
    if (status == STATUS_DISCONNECTED)
        queue_->onDisconnected(sch);  // a mass action on this tab ends now
    bus_->each("onConnectStatusChange", [&](Module* m) { m->onConnectStatusChange(sch, status, error); });
    // the Hub's listeners are windows and modules: an exception must not leave through TeamSpeak's callback
    CrashGuard::run(nullptr, "connection status listener", [&] { emit Hub::instance().connectStatusChanged(sch, status); });
    if (status != STATUS_DISCONNECTED)
        log();
}

void Plugin::onClientMove(const ClientMoveEvent& ev)
{
    evlog::logMove(ev);  // before modules react, so the log reads in order
    bus_->each("onClientMove", [&](Module* m) { m->onClientMove(ev); });
    CrashGuard::run(nullptr, "client move listener", [&] { emit Hub::instance().clientMoved(ev); });
}

int Plugin::onServerError(const ServerErrorEvent& ev)
{
    if (ev.error != ERROR_ok)
        if (evlog::active())
            evlog::emitEvent(ev.sch, QStringLiteral("Error"), i18n("Server error %1: %2%3").arg(ev.error).arg(ev.message, ev.extra.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(ev.extra)), true);
    if (state_->onServerError(ev) || queue_->onServerError(ev))
        return 1;
    bus_->each("onServerError", [&](Module* m) { m->onServerError(ev); });
    CrashGuard::run(nullptr, "server error listener", [&] { emit Hub::instance().serverError(ev); });
    // Our own return codes contain our plugin id; TeamSpeak should not print errors we report ourselves.
    return (!ev.returnCode.isEmpty() && !pluginId_.isEmpty() && ev.returnCode.contains(pluginId_)) ? 1 : 0;
}

}  // namespace doa

namespace doa {

bool Plugin::filterPoke(uint64 sch, anyID from, const QString& fromName, const QString& fromUid, const QString& msg)
{
    bool blocked = false;
    bus_->each("filterPoke", [&](Module* m) { blocked = blocked || m->filterPoke(sch, from, fromName, fromUid, msg); });
    if (evlog::active())
        evlog::emitEvent(sch, QStringLiteral("Poke"), i18n("%1 poked me: %2%3").arg(fromName, msg, blocked ? i18n(" (blocked)") : QString()), true);
    ChatMessage cm;
    cm.kind = ChatMessage::Poke;
    cm.sch = sch;
    cm.from = from;
    cm.to = state_->me(sch);
    cm.fromName = fromName;
    cm.fromUid = fromUid;
    cm.text = msg;
    cm.blocked = blocked;
    bus_->each("onChatMessage", [&](Module* m) { m->onChatMessage(cm); });
    return blocked;
}

void Plugin::onOwnText(uint64 sch, anyID targetMode, anyID to, const QString& msg)
{
    ChatMessage cm;
    cm.kind = static_cast<ChatMessage::Kind>(targetMode);
    cm.sch = sch;
    cm.from = state_->me(sch);
    cm.to = to;
    cm.fromName = state_->nickname(sch, cm.from);
    cm.fromUid = state_->uid(sch, cm.from);
    cm.text = msg;
    cm.mine = true;
    bus_->each("onChatMessage", [&](Module* m) { m->onChatMessage(cm); });
}

bool Plugin::filterText(uint64 sch, anyID targetMode, anyID from, const QString& fromName, const QString& fromUid, const QString& msg)
{
    bool blocked = false;
    bus_->each("filterText", [&](Module* m) { blocked = blocked || m->filterText(sch, targetMode, from, fromName, fromUid, msg); });
    if (evlog::active()) {
        const QString where = targetMode == TextMessageTarget_CLIENT    ? i18nc("kind of a chat message", "private")
                              : targetMode == TextMessageTarget_CHANNEL ? i18nc("kind of a chat message", "channel")
                                                                        : i18nc("kind of a chat message", "server");
        const QString text = QStringLiteral("[%1] %2: %3%4").arg(where, fromName, msg, blocked ? i18n(" (blocked)") : QString());
        if (targetMode == TextMessageTarget_CHANNEL)
            evlog::emitInChannels(sch, QStringLiteral("Message"), text, {state_->myChannel(sch)}, true);
        else
            evlog::emitEvent(sch, QStringLiteral("Message"), text, targetMode == TextMessageTarget_CLIENT);
    }
    ChatMessage cm;
    cm.kind = static_cast<ChatMessage::Kind>(targetMode);
    cm.sch = sch;
    cm.from = from;
    cm.to = targetMode == TextMessageTarget_CLIENT ? state_->me(sch) : anyID(0);
    cm.fromName = fromName;
    cm.fromUid = fromUid;
    cm.text = msg;
    cm.blocked = blocked;
    bus_->each("onChatMessage", [&](Module* m) { m->onChatMessage(cm); });
    return blocked;
}

}  // namespace doa

namespace doa {

void Plugin::onChannelDescription(uint64 sch, uint64 channel)
{
    char* raw = nullptr;
    QString description;
    if (ts3().getChannelVariableAsString(sch, channel, CHANNEL_DESCRIPTION, &raw) == ERROR_ok && raw) {
        description = QString::fromUtf8(raw);
        ts3().freeMemory(raw);
    }
    bus_->each("onChannelDescription", [&](Module* m) { m->onChannelDescription(sch, channel, description); });
}

}  // namespace doa

namespace doa {

QString Plugin::infoData(uint64 sch, uint64 id, PluginItemType type)
{
    QStringList parts;
    bus_->each("infoText", [&](Module* m) {
        const QString t = m->infoText(sch, id, type);
        if (!t.isEmpty())
            parts << t;
    });
    return parts.join(QLatin1Char('\n'));
}

void Plugin::onConnectionInfo(uint64 sch, anyID client)
{
    bus_->each("onConnectionInfo", [&](Module* m) { m->onConnectionInfo(sch, client); });
}

void Plugin::onServerUpdated(uint64 sch)
{
    bus_->each("onServerUpdated", [&](Module* m) { m->onServerUpdated(sch); });
}

}  // namespace doa

namespace doa {

void Plugin::onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker, const QString& invokerName)
{
    if (evlog::active())
        evlog::emitEvent(sch, QStringLiteral("Channel"), invokerName.isEmpty() ? i18n("Channel %1 created").arg(evlog::channelLabel(sch, channel))
                                                    : i18n("Channel %1 created by %2").arg(evlog::channelLabel(sch, channel), invokerName));
    bus_->each("onChannelCreated", [&](Module* m) { m->onChannelCreated(sch, channel, parent, invoker); });
}

void Plugin::onChannelDeleted(uint64 sch, uint64 channel, const QString& channelName, anyID invoker, const QString& invokerName)
{
    if (evlog::active()) {
        const QString label = channelName.isEmpty() ? QStringLiteral("#%1").arg(channel) : channelName;
        evlog::emitEvent(sch, QStringLiteral("Channel"),
                         invokerName.isEmpty() ? i18n("Channel %1 deleted").arg(label) : i18n("Channel %1 deleted by %2").arg(label, invokerName));
    }
    bus_->each("onChannelDeleted", [&](Module* m) { m->onChannelDeleted(sch, channel, invoker, invokerName); });
}

void Plugin::onChannelEdited(uint64 sch, uint64 channel, anyID, const QString& invokerName)
{
    if (evlog::active())
        evlog::emitEvent(sch, QStringLiteral("Channel"), invokerName.isEmpty() ? i18n("Channel %1 edited").arg(evlog::channelLabel(sch, channel))
                                                    : i18n("Channel %1 edited by %2").arg(evlog::channelLabel(sch, channel), invokerName));
    bus_->each("onChannelEdited", [&](Module* m) { m->onChannelEdited(sch, channel); });
}

void Plugin::onChannelMoved(uint64 sch, uint64 channel, uint64 newParent, anyID, const QString& invokerName)
{
    if (evlog::active()) {
        const QString label = evlog::channelLabel(sch, channel), under = evlog::channelLabel(sch, newParent);
        evlog::emitEvent(sch, QStringLiteral("Channel"),
                         !newParent            ? invokerName.isEmpty() ? i18n("Channel %1 moved to the top level").arg(label)
                                                                       : i18n("Channel %1 moved to the top level by %2").arg(label, invokerName)
                         : invokerName.isEmpty() ? i18n("Channel %1 moved under %2").arg(label, under)
                                                 : i18n("Channel %1 moved under %2 by %3").arg(label, under, invokerName));
    }
    bus_->each("onChannelMoved", [&](Module* m) { m->onChannelMoved(sch, channel, newParent); });
}

void Plugin::onChannelPerm(uint64 sch, uint64 channel, unsigned permId, int value, bool negated, bool skip)
{
    bus_->each("onChannelPerm", [&](Module* m) { m->onChannelPerm(sch, channel, permId, value, negated, skip); });
}

void Plugin::onChannelPermListFinished(uint64 sch, uint64 channel)
{
    bus_->each("onChannelPermListFinished", [&](Module* m) { m->onChannelPermListFinished(sch, channel); });
}

void Plugin::onClientUpdated(uint64 sch, anyID client, anyID, const QString& invokerName)
{
    if (evlog::active())
        evlog::emitInChannels(sch, QStringLiteral("Client"), invokerName.isEmpty() ? i18n("%1 was updated").arg(evlog::clientName(sch, client))
                                                        : i18n("%1 was updated by %2").arg(evlog::clientName(sch, client), invokerName),
                              {state_->channelOf(sch, client)});
    bus_->each("onClientUpdated", [&](Module* m) { m->onClientUpdated(sch, client); });
    CrashGuard::run(nullptr, "client update listener", [&] { emit Hub::instance().clientUpdated(sch); });
}

void Plugin::onServerEdited(uint64 sch, const QString& editorName)
{
    state_->onServerEdited(sch);  // the name may have changed
    if (evlog::active())
        evlog::emitEvent(sch, QStringLiteral("Server"), editorName.isEmpty() ? i18n("Server settings edited") : i18n("Server settings edited by %1").arg(editorName));
}

void Plugin::onTalkStatus(uint64 sch, int status, bool whisper, anyID client)
{
    if (evlog::active() && evlog::talkWanted()) {
        const QString text = (status == STATUS_TALKING ? i18n("%1 started talking") : i18n("%1 stopped talking")).arg(evlog::clientName(sch, client));
        if (whisper)  // to this tab
            evlog::emitEvent(sch, QStringLiteral("Talk"), i18n("%1 (whisper)").arg(text), true);
        else
            evlog::emitInChannels(sch, QStringLiteral("Talk"), text, {state_->channelOf(sch, client)}, true);
    }
    bus_->each("onTalkStatusChange", [&](Module* m) { m->onTalkStatusChange(sch, status, whisper, client); });
}

}  // namespace doa

namespace doa {

void Plugin::onQueryLoginPassword(uint64 sch, const QString& password)
{
    bus_->each("onQueryLoginPassword", [&](Module* m) { m->onQueryLoginPassword(sch, password); });
}

}  // namespace doa
