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
#include "modules/themes/theme_engine.h"

#include "core/hub.h"
#include "core/json_file.h"
#include "core/logger.h"
#include "core/settings_store.h"
#include "logic/i18n.h"
#include "logic/text_fold.h"
#include "logic/themes/theme_template.h"
#include "modules/protection/context.h"
#include "ui/settings_window.h"
#include "ui/themes_page.h"
#include "ui/tray_notify.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextEdit>

#include <algorithm>

namespace doa {

namespace {
ThemeEngineModule* g_instance = nullptr;
bool g_quitting = false;  // Qt's aboutToQuit came (TeamSpeak exits)
const QString& sectionKey()
{
    static const QString k = QString::fromLatin1("themes");
    return k;
}
// marks the templates DOA writes into styles\default (only those are ever replaced or deleted)
const QByteArray& templateMark()
{
    static const QByteArray m("<!-- DOA Plugin theme: this file is written and removed by DOA Plugin -->\n");
    return m;
}
// the same mark heads DOA's chat style (file and documents): a document carrying it was styled by DOA
const QByteArray& chatMark()
{
    static const QByteArray m("/* DOA Plugin theme: this file is written and removed by DOA Plugin */\n");
    return m;
}
// With a style sheet already set, QApplication::setStyleSheet runs QStyleSheetStyle::repolish(qApp), which walks
// every object the style ever cached, including ones destroyed without it noticing: crash dumps show
// QObject::isWidgetType / QMetaObject::cast on a dead object there. Going through "no style sheet" lets
// QApplication::setStyle unpolish and re-polish only the live widgets, and drops those caches on the way.
void setAppStyleSheet(const QString& qss)
{
    if (qApp->styleSheet() == qss)
        return;
    qApp->setStyleSheet(QString());
    if (!qss.isEmpty())
        qApp->setStyleSheet(qss);
}

// What theme.qss sets with "qproperty-" on the tabs stays in the widgets when the style sheet goes, and TeamSpeak's own
// one sets neither: back to Qt's defaults (a tab bar has a base line, except the plain one a QTabWidget makes for itself;
// TeamSpeak's tab widgets have a class of their own).
void resetTabProperties()
{
    for (QWidget* w : QApplication::allWidgets()) {
        if (auto* bar = qobject_cast<QTabBar*>(w)) {
            const auto* tabs = qobject_cast<QTabWidget*>(bar->parentWidget());
            bar->setDrawBase(!tabs || tabs->documentMode() || bar->metaObject() != &QTabBar::staticMetaObject);
        } else if (w->inherits("ImprovedTabBarCloseButton")) {
            if (auto* close = qobject_cast<QAbstractButton*>(w))
                close->setIconSize(QSize());
        }
    }
}

// TeamSpeak's Options window is open: the design chosen there may still change
bool optionsOpen()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->isVisible() && w->objectName() == QLatin1String("OptionsDialog"))
            return true;
    return false;
}

bool isDoaFile(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray head = f.read(qMax(templateMark().size(), chatMark().size()));
    return head.startsWith(templateMark()) || head.startsWith(chatMark());
}
const char* kOriginalCss = "doa_original_css";

QString installedPath(const QString& relativePath) { return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("styles/") + relativePath); }

// A file of TeamSpeak's install folder ("styles/default_chat.qss"); empty if it cannot be read
QString installedStyle(const QString& relativePath)
{
    QFile f(installedPath(relativePath));
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

QString stylesDir()
{
    char buf[1024] = {};
    if (ts3().getConfigPath)
        ts3().getConfigPath(buf, sizeof buf);
    return QDir(QString::fromUtf8(buf)).filePath(QStringLiteral("styles"));
}
}  // namespace

ThemeEngineModule* ThemeEngineModule::instance() { return g_instance; }

QList<ThemePreset> ThemeEngineModule::presets()
{
    QList<ThemePreset> all = builtInPresets();
    for (const QJsonValue& v : prot::globalSection(sectionKey()).value(QStringLiteral("presets")).toArray()) {
        const ThemePreset p = ThemePreset::fromJson(v.toObject());
        if (!p.id.isEmpty() && !p.builtIn)
            all.append(p);
    }
    return all;
}

QString ThemeEngineModule::activeId()
{
    const QString id = prot::globalSection(sectionKey()).value(QStringLiteral("active")).toString(QStringLiteral("normal"));
    for (const ThemePreset& p : presets())
        if (p.id == id)
            return id;
    return QStringLiteral("normal");
}

void ThemeEngineModule::saveUserPresets(const QList<ThemePreset>& user)
{
    QJsonObject o = prot::globalSection(sectionKey());
    QJsonArray list;
    for (const ThemePreset& p : user)
        if (!p.builtIn)
            list.append(p.toJson());
    o[QStringLiteral("presets")] = list;
    prot::saveGlobalSection(sectionKey(), o);
    removeUnknownImageFolders();
}

void ThemeEngineModule::removeUnknownImageFolders()
{
    // styles\doa holds only DOA's rendered images, one folder per preset
    QDir doa(QDir(stylesDir()).filePath(QStringLiteral("doa")));
    if (!ts3().getConfigPath || !doa.exists())
        return;
    QStringList keep;
    for (const ThemePreset& p : presets())
        keep << p.id;
    for (const QString& folder : doa.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (!keep.contains(folder))
            QDir(doa.filePath(folder)).removeRecursively();
}

QString ThemeEngineModule::savedKey()
{
    const QString id = activeId();
    for (const ThemePreset& p : presets())
        if (p.id == id)
            return id + QString::fromUtf8(QJsonDocument(p.toJson()).toJson(QJsonDocument::Compact));
    return id;
}

bool ThemeEngineModule::teamSpeakShown()
{
    if (!qApp)
        return false;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->isVisible() && w->inherits("QMainWindow"))
            return true;
    return false;
}

bool ThemeEngineModule::teamSpeakRuns() { return !exiting() && (teamSpeakShown() || teamSpeakTrayIconVisible()); }

bool ThemeEngineModule::exiting() { return g_quitting || !qApp || QCoreApplication::closingDown(); }

QList<MenuItemSpec> ThemeEngineModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Themes…"), QString(), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("themes")); }}};
}

void ThemeEngineModule::endPreview()
{
    // Called from the settings window's close event, while every widget is still whole (never from a destructor:
    // restyling then puts half-destroyed widgets into Qt's style-sheet caches). Not while TeamSpeak exits.
    if (teamSpeakRuns())
        revertPreview();
}

void ThemeEngineModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("themes"), I18N_NOOP("Themes"), [] { return new ThemesPage; }});
    if (!Plugin::instance().ready())
        return;
    g_instance = this;
    g_quitting = applied_ = false;
    // disconnected in shutdown: nothing of the DLL may stay connected to the application
    quitConnection_ = connect(qApp, &QCoreApplication::aboutToQuit, this, [] { g_quitting = true; });
    sweep_.setInterval(10000);
    onTimeout(sweep_, this, [this] { sweepDocuments(); });
    sweepSoon_.setSingleShot(true);
    sweepSoon_.setInterval(300);
    onTimeout(sweepSoon_, this, [this] { sweepDocuments(); });
    revertSoon_.setSingleShot(true);
    revertSoon_.setInterval(0);
    onTimeout(revertSoon_, this, [this] { endPreview(); });
    // Restored settings: another theme, or the same with other colors. Every applied settings page sends this signal,
    // so a preview on the Themes page stays unless the stored theme really changed.
    savedKey_ = savedKey();
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, [this] {
        if (g_instance == this && savedKey() != savedKey_)
            revertSoon();
    });
    removeUnknownImageFolders();  // TeamSpeak ended while an unsaved theme was previewed
    // The files now, so the tabs TeamSpeak opens at start already get the theme's chat style; the style sheet
    // a moment later, when TeamSpeak's main window and its own style are ready.
    removeDoaFiles();  // left over if TeamSpeak ended without a shutdown (a crash): gone before new tabs read them
    const QString active = activeId();
    for (const ThemePreset& p : presets())
        if (p.id == active && p.base != QLatin1String("normal"))
            writeFiles(p);
    after(3000, [this] { applyAtStart(0); }, this);
}

void ThemeEngineModule::applyAtStart(int tries)
{
    if (applied_)
        return;  // the user was quicker (Themes page, /doa theme)
    // A slow start: TeamSpeak's own style sheet, set after DOA's, would look like a design chosen over it. Waited for at
    // most half a minute (a TeamSpeak without any style sheet).
    if (tries < 30 && (qApp->styleSheet().isEmpty() || !teamSpeakRuns())) {
        after(1000, [this, tries] { applyAtStart(tries + 1); }, this);
        return;
    }
    const QString id = activeId();
    if (id == QLatin1String("normal")) {
        removeDoaFiles();
        sweepDocuments();  // documents created from a leftover chat style get TeamSpeak's own back
        return;
    }
    for (const ThemePreset& p : presets())
        if (p.id == id)
            apply(p);
}

void ThemeEngineModule::shutdown()
{
    sweep_.stop();
    sweepSoon_.stop();
    revertSoon_.stop();
    if (watched_)
        watched_->removeEventFilter(this);
    watched_.clear();
    QObject::disconnect(quitConnection_);
    // When TeamSpeak exits it is already tearing its windows down: setting the application style sheet then
    // repolishes half-destroyed widgets (crashes seen in QStyleSheetStyle and at ~QApplication). Our style sheet
    // and chat style are heap strings with nothing of the DLL in them, so they may stay for the rest of the exit;
    // only DOA's files go. Switched off while TeamSpeak runs, the plugin gives TeamSpeak its own look back.
    if (teamSpeakShown() && !exiting()) {
        logInfo(id(), QStringLiteral("Plugin stops while TeamSpeak runs: TeamSpeak's own look restored"));
        restoreTeamSpeak();  // the style sheet only if DOA's theme is on
    }
    themed_ = false;
    setChatTextColor(QString());
    removeDoaFiles();  // also the files written at start when the theme was not applied yet
    g_instance = nullptr;
}

void ThemeEngineModule::onConnectStatusChange(uint64, int, unsigned) { sweepSoon(); }

void ThemeEngineModule::onChatMessage(const ChatMessage&) { sweepSoon(); }  // a new chat tab may have opened

QString ThemeEngineModule::infoText(uint64, uint64, PluginItemType)
{
    sweepSoon();  // TeamSpeak refills its info panel
    return QString();
}

bool ThemeEngineModule::eventFilter(QObject* watched, QEvent* ev)
{
    if (ev->type() == QEvent::StyleChange)
        sweepSoon();  // perhaps TeamSpeak's doing: the sweep looks
    return Module::eventFilter(watched, ev);
}

void ThemeEngineModule::sweepSoon()
{
    if (themed_ && !sweepSoon_.isActive())
        sweepSoon_.start();
}

bool ThemeEngineModule::onCommand(uint64, const QStringList& args)
{
    // /doa theme <id or name>
    if (args.size() < 2 || args.at(0) != QLatin1String("theme"))
        return false;
    const QString want = args.mid(1).join(QLatin1Char(' '));
    for (const ThemePreset& p : presets())
        if (p.id.compare(want, Qt::CaseInsensitive) == 0 || searchFold(p.name) == searchFold(want)) {
            setActive(p.id);
            printToTab(i18n("Theme: %1").arg(p.name));
            return true;
        }
    printToTab(i18n("No theme called \"%1\".").arg(want));
    return true;
}

void ThemeEngineModule::setActive(const QString& id)
{
    QJsonObject o = prot::globalSection(sectionKey());
    o[QStringLiteral("active")] = id;
    prot::saveGlobalSection(sectionKey(), o);
    revertPreview();
}

void ThemeEngineModule::preview(const ThemePreset& p) { apply(p); }

void ThemeEngineModule::revertPreview()
{
    const QString id = activeId();
    savedKey_ = savedKey();
    for (const ThemePreset& p : presets())
        if (p.id == id)
            apply(p);
    removeUnknownImageFolders();  // the images of a preview that was not kept
}

void ThemeEngineModule::revertSoon() { revertSoon_.start(); }

bool ThemeEngineModule::writeFile(const QString& path, const QByteArray& data)
{
    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly) && existing.readAll() == data)
        return true;  // unchanged
    existing.close();
    QString why;
    if (writeWholeFile(path, data, &why))
        return true;
    logWarning(id(), QStringLiteral("Could not write %1: %2").arg(path, why));
    return false;
}

void ThemeEngineModule::writeShared(const QString& path, const QByteArray& data)
{
    if (writeFile(path, data))  // (one that cannot be written is not tried again at every sweep)
        files_ << path;
}

QString ThemeEngineModule::teamSpeaksOwnStyleSheet() const
{
    // only DOA's part is taken out (another plugin may have added to it); all of it is TeamSpeak's when no theme is on or
    // TeamSpeak replaced DOA's
    QString current = qApp->styleSheet();
    return themed_ ? current.replace(appliedQss_, tsStyleSheet_) : current;
}

void ThemeEngineModule::apply(const ThemePreset& p)
{
    QElapsedTimer took;
    took.start();
    if (!qApp || exiting())
        return;
    applied_ = true;
    shown_ = p;
    if (p.base == QLatin1String("normal")) {
        restoreTeamSpeak();
        return;
    }
    tsStyleSheet_ = teamSpeaksOwnStyleSheet();  // now: its design may have changed since the last time
    writeFiles(p);
    // application style sheet (a heap string built here: nothing of the DLL stays in Qt)
    const QString images = imageFolder(p);
    QString qss = renderTemplate(themeTemplate(QStringLiteral("theme.qss")), presetPalette(p));
    qss.replace(QLatin1String("styles:images/"), QStringLiteral("styles:") + images + QLatin1Char('/'));
    setAppStyleSheet(qss);
    appliedQss_ = qApp->styleSheet();
    // image folders of this preset's earlier palettes (and the pre-0.5 layout) are no longer used; only ever below
    // styles\doa (preset ids are checked when read, this is the second lock)
    const QString doaRoot = QDir(QDir(stylesDir()).filePath(QStringLiteral("doa"))).canonicalPath();
    const QDir presetDir(QDir(stylesDir()).filePath(QStringLiteral("doa/") + p.id));
    if (!doaRoot.isEmpty() && presetDir.canonicalPath().startsWith(doaRoot + QLatin1Char('/')))
        for (const QString& old : presetDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            if (QStringLiteral("doa/%1/%2").arg(p.id, old) != images)
                QDir(presetDir.filePath(old)).removeRecursively();
    setChatTextColor(presetColor(p, QStringLiteral("Text")).name());  // TeamSpeak prints plugin lines in dark blue
    themed_ = true;
    if (QWidget* window = mainWindowWidget(); window && window != watched_) {
        if (watched_)
            watched_->removeEventFilter(this);
        watched_ = window;
        window->installEventFilter(this);
    }
    sweepDocuments();
    sweep_.start();
    logInfo(id(), QStringLiteral("Theme %1 applied (%2 ms)").arg(p.name, QString::number(took.elapsed())));
}

QString ThemeEngineModule::imageFolder(const ThemePreset& p)
{
    return QStringLiteral("doa/%1/%2").arg(p.id, paletteKey(presetPalette(p)));
}

void ThemeEngineModule::writeFiles(const ThemePreset& p)
{
    const QHash<QString, QColor> palette = presetPalette(p);
    const QString styles = stylesDir();
    files_.clear();
    // images, in a folder of their own per palette: TeamSpeak's image caches go by path (and file time in seconds),
    // so a changed icon color shows at once
    const QDir folder(QDir(styles).filePath(imageFolder(p)));
    for (const QString& name : themeImages())
        writeFile(folder.filePath(name), renderTemplate(themeTemplate(QStringLiteral("gfx/") + name), palette).toUtf8());
    // TeamSpeak's templates, for the readable colors in the tool tips of the server tree. All of them: as soon as the user's
    // styles\default folder exists, TeamSpeak looks for its templates only there, and its info panel stays empty without them.
    for (const QString& name : QDir(installedPath(QStringLiteral("default"))).entryList({QStringLiteral("*.tpl")}, QDir::Files)) {
        const QString path = QDir(styles).filePath(QStringLiteral("default/") + name);
        const QString own = installedStyle(QStringLiteral("default/") + name);
        if (!own.isEmpty() && (!QFile::exists(path) || isDoaFile(path)))  // someone else's template is left alone
            writeShared(path, templateMark() + themedTemplate(own, palette).toUtf8());
    }
    // chat style: TeamSpeak reads styles:default_chat.qss for every new chat/info document (the user's folder
    // first), so new tabs start themed; documents that already exist get it from the sweep. The layout is
    // TeamSpeak's own, the theme's colors come after it.
    appliedChatCss_ = QString::fromUtf8(chatMark()) + installedStyle(QStringLiteral("default_chat.qss")) +
                      renderTemplate(themeTemplate(QStringLiteral("chat.qss")), palette);
    const QString chatFile = QDir(styles).filePath(QStringLiteral("default_chat.qss"));
    if (!QFile::exists(chatFile) || isDoaFile(chatFile))
        writeShared(chatFile, appliedChatCss_.toUtf8());
}

const QStringList& ThemeEngineModule::teamSpeakChatStyles()
{
    // read once: TeamSpeak's chat style files (its install folder, every skin and dark mode) and the user's own
    // default_chat.qss (not DOA's); a document styled with one of them is a chat/info document of TeamSpeak
    if (!chatStylesRead_) {
        chatStylesRead_ = true;
        const QDir install(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("styles")));
        for (const QString& name : install.entryList({QStringLiteral("*chat*.qss")}, QDir::Files)) {
            QFile f(install.filePath(name));
            if (f.open(QIODevice::ReadOnly))
                tsChatStyles_ << plainStyle(QString::fromUtf8(f.readAll()));  // once here, not at every sweep
        }
        const QString user = QDir(stylesDir()).filePath(QStringLiteral("default_chat.qss"));
        QFile f(user);
        if (!isDoaFile(user) && f.open(QIODevice::ReadOnly))
            tsChatStyles_ << plainStyle(QString::fromUtf8(f.readAll()));
    }
    return tsChatStyles_;
}

void ThemeEngineModule::sweepDocuments()
{
    if (!qApp || exiting())
        return;
    if (themed_) {
        const QString current = qApp->styleSheet();
        if (current != appliedQss_ && !current.contains(appliedQss_)) {  // (someone may have added to DOA's)
            styleSheetReplaced(current);
            return;
        }
        if (std::any_of(files_.cbegin(), files_.cend(), [](const QString& f) { return !QFile::exists(f); })) {
            // a second TeamSpeak took them along when it quit; or another theme was chosen there: then it is not ours
            // to bring them back
            const QJsonObject o = JsonFile(QDir(Plugin::instance().settings().dir()).filePath(QStringLiteral("global.json")), JsonFile::Root::Object).load().object();
            if (o.value(sectionKey()).toObject().value(QStringLiteral("active")) == shown_.id)
                writeFiles(shown_);
            else
                files_.clear();
        }
    }
    const QString mark = QString::fromUtf8(chatMark());
    for (QWidget* w : QApplication::allWidgets()) {
        auto* edit = qobject_cast<QTextEdit*>(w);
        if (!edit)
            continue;
        QTextDocument* doc = edit->document();
        const QString css = doc->defaultStyleSheet();
        const bool ours = css.startsWith(mark);
        const QVariant known = doc->property(kOriginalCss);
        if (!known.isValid()) {
            // TeamSpeak's chat and info documents only: never a text box of DOA's own windows, nor someone else's
            // text box with a style sheet of its own
            if (css.isEmpty() || edit->window()->objectName().startsWith(QLatin1String("doa_")) || !isChatStyle(css, mark, teamSpeakChatStyles()))
                continue;
            // a document TeamSpeak created while DOA's chat file was in place carries DOA's style: its own is
            // TeamSpeak's default
            const QString own = ours ? teamSpeakChatCss() : css;
            if (own.isEmpty())
                continue;
            if (tsChatCss_.isEmpty() && !ours)
                tsChatCss_ = own;
            doc->setProperty(kOriginalCss, own);
        } else if (!ours && !css.isEmpty() && css != known.toString()) {
            tsChatCss_ = css;  // TeamSpeak styled it anew (another design)
            doc->setProperty(kOriginalCss, css);
        }
        const QString want = themed_ ? appliedChatCss_ : doc->property(kOriginalCss).toString();
        if (css != want)
            doc->setDefaultStyleSheet(want);
    }
    if (!themed_)
        sweep_.stop();
}

void ThemeEngineModule::styleSheetReplaced(const QString& current)
{
    // The one TeamSpeak had before (it may set it again although nothing changed), or its first one: no new design
    if (current == tsStyleSheet_ || tsStyleSheet_.isEmpty()) {
        if (teamSpeakRuns())
            apply(ThemePreset(shown_));
        return;
    }
    if (optionsOpen())
        sweepSoon_.start();  // decided when the window is closed: the choice may be undone (Cancel)
    else
        teamSpeakTookOver();
}

void ThemeEngineModule::teamSpeakTookOver()
{
    // Options > Design while a theme is on. The style sheet is TeamSpeak's already and is not touched; DOA's chat style,
    // files and chat color go with the theme, or the new design would show a mix of both.
    const QString name = shown_.name;
    shown_ = builtInPresets().first();
    restoreTeamSpeak();
    logInfo(id(), QStringLiteral("TeamSpeak set its own style sheet: theme %1 is off").arg(name));
    printToTab(i18n("TeamSpeak's own design was set, so the theme %1 is off until TeamSpeak starts again. DOA Plugin > Themes: OK brings it back now, Normal keeps TeamSpeak's design.").arg(name));
}

void ThemeEngineModule::restoreTeamSpeak()
{
    if (!qApp)
        return;
    setAppStyleSheet(teamSpeaksOwnStyleSheet());  // (nothing to do when it is on screen already)
    if (themed_)
        resetTabProperties();
    themed_ = false;
    appliedQss_.clear();
    appliedChatCss_.clear();
    setChatTextColor(QString());
    sweepDocuments();  // every document back to TeamSpeak's own chat style
    // DOA's chat style and templates out of the way (TeamSpeak's own are in its install folder)
    removeDoaFiles();
}

void ThemeEngineModule::removeDoaFiles()
{
    const QDir styles(stylesDir());
    const QString chatFile = styles.filePath(QStringLiteral("default_chat.qss"));
    if (isDoaFile(chatFile))
        QFile::remove(chatFile);
    const QDir def(styles.filePath(QStringLiteral("default")));
    for (const QString& name : def.entryList({QStringLiteral("*.tpl")}, QDir::Files))
        if (isDoaFile(def.filePath(name)))
            QFile::remove(def.filePath(name));
    styles.rmdir(QStringLiteral("default"));  // only if it is empty: TeamSpeak would find no templates at all then (see writeFiles)
}

QString ThemeEngineModule::teamSpeakChatCss() const
{
    return tsChatCss_.isEmpty() ? installedStyle(QStringLiteral("default_chat.qss")) : tsChatCss_;
}

}  // namespace doa
