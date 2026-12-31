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
#pragma once

#include "core/module.h"
#include "logic/themes/palette.h"

#include <QColor>
#include <QPointer>
#include <QTimer>
#include <QWidget>

namespace doa {

// Theme engine. Applies a preset to TeamSpeak:
// - resources/themes/theme.qss as the application style sheet (its icons in %APPDATA%\TS3Client\styles\doa\<id>),
// - the chat style (TeamSpeak's own with the theme's colors) in %APPDATA%\TS3Client\styles\default_chat.qss, which
//   TeamSpeak reads for every new chat/info document, and in the documents that already exist (a sweep),
// - TeamSpeak's templates (tool tips in readable colors, info panel) in %APPDATA%\TS3Client\styles\default (files marked
//   as DOA's; never someone else's),
// - DOA's own chat lines in the theme's text color.
// "Normal" gives TeamSpeak back its own style sheet (the one on screen before DOA's theme, taken again whenever
// TeamSpeak's design changed), documents and templates; at exit only DOA's files go. When another design is chosen in
// TeamSpeak while a theme is on (Options > Design), DOA's theme steps back completely until it is chosen again or TeamSpeak
// starts again. The same style sheet set once more is no new design: DOA's theme comes back by itself.
// Restored settings (General > Restore) change the theme like choosing it.
class ThemeEngineModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("themes"); }
    void init() override;
    void shutdown() override;
    bool onCommand(uint64 sch, const QStringList& args) override;
    QList<MenuItemSpec> menuItems() override;  // top menu "Themes…" (settings page "Themes")
    // Moments TeamSpeak creates or refills chat/info documents: a sweep follows shortly (besides a slow safety tick).
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onChatMessage(const ChatMessage& m) override;
    QString infoText(uint64 sch, uint64 id, PluginItemType type) override;
    bool eventFilter(QObject* watched, QEvent* ev) override;  // TeamSpeak's main window: the style sheet changed

    static ThemeEngineModule* instance();
    // Presets: the three built-ins, then the user's. activeId(): the one applied at start.
    static QList<ThemePreset> presets();
    static QString activeId();
    // Stores the user's presets (built-ins are skipped); the image folders of deleted presets go.
    static void saveUserPresets(const QList<ThemePreset>& user);
    void setActive(const QString& id);       // apply and remember
    void preview(const ThemePreset& p);      // apply without remembering (the editor's live preview)
    void revertPreview();                    // back to the remembered one
    void revertSoon();                       // the same from the event loop (not inside a click or a signal)
    bool shows(const QString& id) const { return shown_.id == id; }  // on screen; TeamSpeak may have replaced it
    void endPreview();                       // the editor closed without keeping its preview (from its close event)
    static bool teamSpeakShown();            // TeamSpeak's main window is visible (false while it exits)
    // TeamSpeak runs: its main window is visible, or hidden in the tray (then its tray icon shows).
    static bool teamSpeakRuns();
    // TeamSpeak is quitting (Qt's aboutToQuit came, or the application is closing down): never restyle then.
    static bool exiting();

  private:
    void apply(const ThemePreset& p);
    void applyAtStart(int tries);             // the saved theme, once TeamSpeak's window and its own style are there
    QString teamSpeaksOwnStyleSheet() const;  // the one on screen with TeamSpeak's in place of DOA's
    void restoreTeamSpeak();
    void styleSheetReplaced(const QString& current);  // somebody set another one over DOA's theme
    void teamSpeakTookOver();                         // … and it is a new design
    static QString savedKey();  // changes with the remembered theme and its colors
    static void removeUnknownImageFolders();  // of presets deleted, or previewed and never saved
    void sweepDocuments();
    void sweepSoon();
    void writeFiles(const ThemePreset& p);  // icons, templates, chat style
    static QString imageFolder(const ThemePreset& p);  // "doa/<id>/<palette key>" under styles
    void removeDoaFiles();
    QString teamSpeakChatCss() const;  // TeamSpeak's own chat style (captured, else its install folder's file)
    const QStringList& teamSpeakChatStyles();  // TeamSpeak's chat style files (install folder, the user's own)
    bool writeFile(const QString& path, const QByteArray& data);
    void writeShared(const QString& path, const QByteArray& data);  // a file every running TeamSpeak uses

    QString tsStyleSheet_;    // TeamSpeak's own style sheet under DOA's theme
    QString appliedQss_;      // the style sheet DOA set last while a theme is on
    QString tsChatCss_;       // TeamSpeak's own chat style (from a document that has one of its files)
    QString appliedChatCss_;  // ours while a theme is on
    QStringList files_;       // DOA's chat style and templates, as written last
    QStringList tsChatStyles_;
    bool chatStylesRead_ = false;
    bool themed_ = false;
    bool applied_ = false;  // a preset was applied since init: the delayed start has nothing left to do
    ThemePreset shown_ = builtInPresets().first();  // the preset applied last (Normal at first)
    QString savedKey_;                              // savedKey() when the remembered theme was applied last
    QPointer<QWidget> watched_;                     // TeamSpeak's main window (eventFilter)
    QMetaObject::Connection quitConnection_;
    QTimer sweep_{this};       // safety tick while themed
    QTimer sweepSoon_{this};   // single shot after events
    QTimer revertSoon_{this};  // single shot (revertSoon)
};

}  // namespace doa
