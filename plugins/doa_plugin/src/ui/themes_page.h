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

#include "logic/themes/palette.h"
#include "ui/settings_window.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace doa {

// Settings page "Themes" (page_themes): list "presets" (built-ins end in " (built-in)", the saved one is bold);
// buttons "duplicate", "rename", "delete" (names asked in doa_theme_name); tree "roles" (Role, Color) grouped by
// kind, double click opens the color dialog doa_color; for the selected role a field "hex" (#RRGGBB) and buttons
// "pick", "resetColor"; label "hint". Choosing a preset or changing a color previews it a moment later (also while
// the color dialog is open; its Cancel puts the color back); OK/Apply keep it, Cancel (or closing the window) goes
// back to the saved one. Built-ins are read-only: duplicate one to edit it.
class ThemesPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit ThemesPage(QWidget* parent = nullptr);
    void cancel() override;
    void load() override;
    void apply() override;
    void reload() override;
    static constexpr int kPreviewDelayMs = 200;

  private:
    ThemePreset* selected();
    void fillPresets();
    void fillRoles();
    void updateControls();
    void onPresetChosen();
    void duplicate();
    void rename();
    void remove();
    void pickColor();
    void setColor(const QString& role, const QColor& color);
    void showRoleColor(QTreeWidgetItem* item, const QColor& color);
    // Previews the selected preset a moment later, from the event loop: typing a color or dragging in the color
    // dialog restyles TeamSpeak once, never inside the widget's own key or mouse handling.
    void preview();
    void previewNow();

    QList<ThemePreset> all_;  // built-ins, then the user's (the working copy until OK/Apply)
    QString selectedId_, savedId_;
    bool previewing_ = false;  // TeamSpeak shows (or is about to show) something that is not saved
    bool dirty_ = false;       // the user's presets changed
    bool filling_ = false;
    QTimer* previewTimer_ = nullptr;
    QListWidget* presets_ = nullptr;
    QTreeWidget* roles_ = nullptr;
    QLineEdit* hex_ = nullptr;
    QPushButton* duplicate_ = nullptr;
    QPushButton* rename_ = nullptr;
    QPushButton* delete_ = nullptr;
    QPushButton* pick_ = nullptr;
    QPushButton* reset_ = nullptr;
    QLabel* hint_ = nullptr;
};

}  // namespace doa
