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
#include "ui/themes_page.h"

#include "logic/i18n.h"
#include "modules/themes/theme_engine.h"
#include "ui/dialogs.h"

#include <QColorDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace doa {

namespace {
constexpr int kIdRole = Qt::UserRole;

QString kindTitle(const QString& kind)
{
    if (kind == QLatin1String("background"))
        return i18nc("group of theme colors", "Backgrounds");
    if (kind == QLatin1String("border"))
        return i18nc("group of theme colors", "Borders");
    if (kind == QLatin1String("text"))
        return i18nc("group of theme colors", "Text");
    if (kind == QLatin1String("accent"))
        return i18nc("group of theme colors", "Accents");
    if (kind == QLatin1String("icon"))
        return i18nc("group of theme colors", "Icons");
    return i18nc("group of theme colors", "Other");
}

bool isHexColor(const QString& t)
{
    if (t.size() != 7 || t.at(0) != QLatin1Char('#'))
        return false;
    for (int i = 1; i < 7; ++i) {
        const QChar c = t.at(i);
        if (!((c >= QLatin1Char('0') && c <= QLatin1Char('9')) || (c >= QLatin1Char('a') && c <= QLatin1Char('f')) || (c >= QLatin1Char('A') && c <= QLatin1Char('F'))))
            return false;
    }
    return true;
}

QString hexOf(const QColor& c) { return c.name().toUpper(); }

// TeamSpeak loads Qt's translations for the Windows language, so QColorDialog's labels would not follow the chosen one.
// Every text Qt put there is its translation of a known English source: put DOA's text of that source there.
void translateColorDialog(QColorDialog& d)
{
#define QT_TEXT(text) text  // (scripts/update-translations.ps1 finds these)
    static const char* const sources[] = {QT_TEXT("Hu&e:"),          QT_TEXT("&Sat:"),           QT_TEXT("&Val:"),
                                          QT_TEXT("&Red:"),          QT_TEXT("&Green:"),         QT_TEXT("Bl&ue:"),
                                          QT_TEXT("A&lpha channel:"), QT_TEXT("&HTML:"),          QT_TEXT("&Basic colors"),
                                          QT_TEXT("&Custom colors"), QT_TEXT("&Add to Custom Colors"), QT_TEXT("&Pick Screen Color")};
#undef QT_TEXT
    QHash<QString, QString> shown;
    for (const char* s : sources)
        shown.insert(QColorDialog::tr(s), i18n(s));
    for (QLabel* l : d.findChildren<QLabel*>())
        if (shown.contains(l->text()))
            l->setText(shown.value(l->text()));
    for (QPushButton* b : d.findChildren<QPushButton*>()) {
        // screen picking shows a translated hint while it runs: left out
        if (b->text() == QColorDialog::tr("&Pick Screen Color"))
            b->hide();
        else if (shown.contains(b->text()))
            b->setText(shown.value(b->text()));
    }
    for (QDialogButtonBox* box : d.findChildren<QDialogButtonBox*>()) {
        if (QPushButton* ok = box->button(QDialogButtonBox::Ok)) {
            ok->setText(i18n("OK"));
            ok->setObjectName(QStringLiteral("ok"));
        }
        if (QPushButton* cancel = box->button(QDialogButtonBox::Cancel)) {
            cancel->setText(i18n("Cancel"));
            cancel->setObjectName(QStringLiteral("cancel"));
        }
    }
}
}  // namespace

ThemesPage::ThemesPage(QWidget* parent) : SettingsPage(parent)
{
    auto* intro = new QLabel(i18n("Normal is TeamSpeak's own look. Dark and Black are built in; duplicate any theme to "
                                  "change its colors. A theme shows at once while you choose; OK or Apply keeps it. "
                                  "Chat lines already shown keep their colors; new lines use the theme."),
                             this);
    intro->setWordWrap(true);
    previewTimer_ = new QTimer(this);
    previewTimer_->setSingleShot(true);
    previewTimer_->setInterval(kPreviewDelayMs);
    connect(previewTimer_, &QTimer::timeout, this, &ThemesPage::previewNow);

    presets_ = new QListWidget(this);
    presets_->setObjectName(QStringLiteral("presets"));
    presets_->setMaximumHeight(160);
    const auto button = [this](const char* name, const QString& text) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(QLatin1String(name));
        return b;
    };
    duplicate_ = button("duplicate", i18n("Duplicate…"));
    rename_ = button("rename", i18n("Rename…"));
    delete_ = button("delete", i18n("Delete"));
    auto* presetButtons = new QVBoxLayout;
    presetButtons->addWidget(duplicate_);
    presetButtons->addWidget(rename_);
    presetButtons->addWidget(delete_);
    presetButtons->addStretch(1);
    auto* presetRow = new QHBoxLayout;
    presetRow->addWidget(presets_, 1);
    presetRow->addLayout(presetButtons);

    roles_ = new QTreeWidget(this);
    roles_->setObjectName(QStringLiteral("roles"));
    roles_->setHeaderLabels({i18nc("what a theme color is used for (table column)", "Role"), i18n("Color")});
    roles_->setRootIsDecorated(true);
    roles_->setMinimumHeight(320);
    roles_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    roles_->header()->setStretchLastSection(false);
    roles_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    hint_ = new QLabel(this);
    hint_->setObjectName(QStringLiteral("hint"));
    hint_->setWordWrap(true);
    hex_ = new QLineEdit(this);
    hex_->setObjectName(QStringLiteral("hex"));
    hex_->setPlaceholderText(QStringLiteral("#RRGGBB"));
    hex_->setMaxLength(7);
    pick_ = button("pick", i18n("Pick…"));
    reset_ = button("resetColor", i18n("Reset to Base"));
    auto* colorRow = new QHBoxLayout;
    colorRow->addWidget(new QLabel(i18n("Color:"), this));
    colorRow->addWidget(hex_);
    colorRow->addWidget(pick_);
    colorRow->addWidget(reset_);
    colorRow->addStretch(1);

    auto* l = new QVBoxLayout(this);
    l->addWidget(intro);
    l->addLayout(presetRow);
    l->addWidget(roles_, 1);
    l->addLayout(colorRow);
    l->addWidget(hint_);

    connect(presets_, &QListWidget::currentRowChanged, this, &ThemesPage::onPresetChosen);
    connect(roles_, &QTreeWidget::currentItemChanged, this, &ThemesPage::updateControls);
    connect(roles_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {
        if (item && !item->data(0, kIdRole).toString().isEmpty())
            pickColor();
    });
    connect(hex_, &QLineEdit::textChanged, this, [this](const QString& text) {
        QTreeWidgetItem* item = roles_->currentItem();
        if (filling_ || !item || !isHexColor(text))
            return;
        const QString role = item->data(0, kIdRole).toString();
        if (!role.isEmpty() && selected() && hexOf(presetColor(*selected(), role)) != text.toUpper())
            setColor(role, QColor(text));
    });
    connect(pick_, &QPushButton::clicked, this, &ThemesPage::pickColor);
    connect(reset_, &QPushButton::clicked, this, [this] {
        QTreeWidgetItem* item = roles_->currentItem();
        ThemePreset* p = selected();
        if (!item || !p)
            return;
        const QString role = item->data(0, kIdRole).toString();
        p->colors.remove(role);
        dirty_ = true;
        showRoleColor(item, presetColor(*p, role));
        updateControls();
        preview();
    });
    connect(duplicate_, &QPushButton::clicked, this, &ThemesPage::duplicate);
    connect(rename_, &QPushButton::clicked, this, &ThemesPage::rename);
    connect(delete_, &QPushButton::clicked, this, &ThemesPage::remove);
}

void ThemesPage::cancel()
{
    // closed without OK: TeamSpeak goes back to the saved theme (from the close event, never the destructor)
    previewTimer_->stop();  // a preview still waiting is dropped
    if (!previewing_)
        return;
    previewing_ = false;
    if (ThemeEngineModule* e = ThemeEngineModule::instance())
        e->endPreview();
}

void ThemesPage::reload()
{
    // Restored settings: a preview on screen (or waiting) is no longer anybody's; TeamSpeak shows the saved theme again
    previewTimer_->stop();
    if (previewing_ && ThemeEngineModule::instance())
        ThemeEngineModule::instance()->revertSoon();
    previewing_ = false;
    load();
}

void ThemesPage::load()
{
    all_ = ThemeEngineModule::presets();
    savedId_ = selectedId_ = ThemeEngineModule::activeId();
    dirty_ = false;
    fillPresets();
}

void ThemesPage::apply()
{
    previewTimer_->stop();  // the saved version is applied below
    ThemeEngineModule* e = ThemeEngineModule::instance();
    // TeamSpeak's own design may have replaced the theme: OK on this page brings it back (OK on another page of the window
    // is not about themes)
    const bool bringBack = e && isVisible() && !e->shows(selectedId_);
    if (!e || (!dirty_ && selectedId_ == savedId_ && !previewing_ && !bringBack))
        return;
    QList<ThemePreset> user;
    for (const ThemePreset& p : all_)
        if (!p.builtIn)
            user.append(p);
    ThemeEngineModule::saveUserPresets(user);
    e->setActive(selectedId_);  // applies the saved version
    savedId_ = selectedId_;
    dirty_ = previewing_ = false;
    fillPresets();
}

ThemePreset* ThemesPage::selected()
{
    for (ThemePreset& p : all_)
        if (p.id == selectedId_)
            return &p;
    return nullptr;
}

void ThemesPage::fillPresets()
{
    filling_ = true;
    presets_->clear();
    for (const ThemePreset& p : all_) {
        auto* item = new QListWidgetItem(p.builtIn ? i18n("%1 (built-in)").arg(p.name) : p.name, presets_);
        item->setData(kIdRole, p.id);
        if (p.id == savedId_) {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
            item->setToolTip(i18n("The saved theme"));
        }
        if (p.id == selectedId_)
            presets_->setCurrentItem(item);
    }
    filling_ = false;
    fillRoles();
}

void ThemesPage::fillRoles()
{
    filling_ = true;
    const QString current = roles_->currentItem() ? roles_->currentItem()->data(0, kIdRole).toString() : QString();
    roles_->clear();
    const ThemePreset* p = selected();
    if (p && p->base != QLatin1String("normal")) {
        QHash<QString, QTreeWidgetItem*> groups;
        for (const ColorRole& r : colorRoles()) {
            QTreeWidgetItem*& group = groups[r.kind];
            if (!group) {
                group = new QTreeWidgetItem(roles_, {kindTitle(r.kind)});
                group->setFlags(Qt::ItemIsEnabled);
                group->setExpanded(true);
            }
            auto* item = new QTreeWidgetItem(group, {i18n(r.label)});
            item->setData(0, kIdRole, r.id);
            showRoleColor(item, presetColor(*p, r.id));
            if (r.id == current)
                roles_->setCurrentItem(item);
        }
    }
    filling_ = false;
    updateControls();
}

void ThemesPage::showRoleColor(QTreeWidgetItem* item, const QColor& color)
{
    QPixmap swatch(16, 16);
    swatch.fill(color);
    {
        // a grey frame: visible on light and dark lists, also when the color is the list's own background
        QPainter frame(&swatch);
        frame.setPen(QColor(128, 128, 128));
        frame.drawRect(0, 0, 15, 15);
    }
    item->setIcon(1, QIcon(swatch));
    item->setText(1, hexOf(color));
    const ThemePreset* p = selected();
    QFont f = item->font(1);
    f.setBold(p && p->colors.contains(item->data(0, kIdRole).toString()));  // changed from the base
    item->setFont(1, f);
}

void ThemesPage::updateControls()
{
    const ThemePreset* p = selected();
    const bool editable = p && !p->builtIn;
    QTreeWidgetItem* item = roles_->currentItem();
    const QString role = item ? item->data(0, kIdRole).toString() : QString();
    rename_->setEnabled(editable);
    delete_->setEnabled(editable);
    duplicate_->setEnabled(p != nullptr);
    hex_->setEnabled(editable && !role.isEmpty());
    pick_->setEnabled(editable && !role.isEmpty());
    reset_->setEnabled(editable && !role.isEmpty() && p->colors.contains(role));
    const bool wasFilling = filling_;
    filling_ = true;
    hex_->setText(p && !role.isEmpty() ? hexOf(presetColor(*p, role)) : QString());
    filling_ = wasFilling;
    if (!p)
        hint_->clear();
    else if (p->base == QLatin1String("normal"))
        hint_->setText(i18n("Normal is TeamSpeak's own look and has no colors here. Duplicate it for a light theme you can change."));
    else if (p->builtIn)
        hint_->setText(i18n("Built-in themes cannot be changed: duplicate one to edit its colors."));
    else
        hint_->setText(i18n("Double-click a role (or select it and type a color) to change it. Bold colors differ from the base theme."));
}

void ThemesPage::onPresetChosen()
{
    if (filling_ || !presets_->currentItem())
        return;
    const QString id = presets_->currentItem()->data(kIdRole).toString();
    if (id == selectedId_)
        return;
    selectedId_ = id;
    fillRoles();
    preview();
}

void ThemesPage::preview()
{
    if (!selected() || !ThemeEngineModule::instance())
        return;
    previewing_ = true;  // Cancel goes back even if the preview has not run yet
    previewTimer_->start();
}

void ThemesPage::previewNow()
{
    ThemePreset* p = selected();
    ThemeEngineModule* e = ThemeEngineModule::instance();
    if (!p || !e || !previewing_)
        return;
    e->preview(*p);
}

void ThemesPage::setColor(const QString& role, const QColor& color)
{
    ThemePreset* p = selected();
    if (!p || p->builtIn)
        return;
    setPresetColor(*p, role, color);
    dirty_ = true;
    if (QTreeWidgetItem* item = roles_->currentItem(); item && item->data(0, kIdRole).toString() == role)
        showRoleColor(item, presetColor(*p, role));
    updateControls();
    preview();
}

void ThemesPage::pickColor()
{
    ThemePreset* p = selected();
    QTreeWidgetItem* item = roles_->currentItem();
    if (!p || p->builtIn || !item)
        return;
    const QString role = item->data(0, kIdRole).toString();
    if (role.isEmpty())
        return;
    const QString presetId = p->id;
    const QColor original = presetColor(*p, role);
    const bool hadOwnColor = p->colors.contains(role);
    // on the heap: plugin shutdown deletes every open DOA window, also this one while it runs (and this page with it)
    const QPointer<QColorDialog> dialog = new QColorDialog(original, window());
    QColorDialog& d = *dialog;
    d.setObjectName(QStringLiteral("doa_color"));
    d.setWindowTitle(QStringLiteral("%1 — DOA Plugin").arg(item->text(0)));
    d.setOption(QColorDialog::DontUseNativeDialog);
    translateColorDialog(d);
    // live: TeamSpeak shows the color while it is being chosen (coalesced, see preview())
    bool changedLive = false;
    connect(&d, &QColorDialog::currentColorChanged, this, [this, presetId, role, &changedLive](const QColor& c) {
        ThemePreset* q = selected();
        if (!q || q->id != presetId || !c.isValid())
            return;
        setPresetColor(*q, role, c);
        changedLive = true;
        preview();
    });
    const bool accepted = dialog->exec() == QDialog::Accepted;
    if (!dialog)
        return;
    const QColor color = d.selectedColor();
    const bool chosen = accepted && color.isValid();
    delete dialog.data();
    ThemePreset* q = selected();
    if (!q || q->id != presetId)
        return;
    if (chosen) {
        setColor(role, color);
        return;
    }
    // Cancel: the color from before the dialog, shown again
    if (hadOwnColor)
        q->colors.insert(role, original);
    else
        q->colors.remove(role);
    if (QTreeWidgetItem* current = roles_->currentItem(); current && current->data(0, kIdRole).toString() == role)
        showRoleColor(current, presetColor(*q, role));
    updateControls();
    if (changedLive)
        preview();
}

void ThemesPage::duplicate()
{
    ThemePreset* p = selected();
    if (!p)
        return;
    const std::optional<QString> name = askText(this, QStringLiteral("doa_theme_name"), i18n("Name of the new theme:"),
                                                uniquePresetName(all_, withoutDirectionMarks(i18nc("name of a duplicated theme", "%1 copy")).arg(p->name)));
    if (!name)
        return;
    if (!presetNameFree(all_, *name, QString())) {
        warningBox(this, i18n("There is already a theme called \"%1\" (or the name is empty).").arg(name->trimmed()));
        return;
    }
    ThemePreset copy = duplicatePreset(*p, name->trimmed(), newPresetId(all_));
    all_.append(copy);
    selectedId_ = copy.id;
    dirty_ = true;
    fillPresets();
    preview();
}

void ThemesPage::rename()
{
    ThemePreset* p = selected();
    if (!p || p->builtIn)
        return;
    const std::optional<QString> name = askText(this, QStringLiteral("doa_theme_name"), i18n("New name of the theme:"), p->name);
    if (!name || name->trimmed() == p->name)
        return;
    if (!presetNameFree(all_, *name, p->id)) {
        warningBox(this, i18n("There is already a theme called \"%1\" (or the name is empty).").arg(name->trimmed()));
        return;
    }
    p->name = name->trimmed();
    dirty_ = true;
    fillPresets();
}

void ThemesPage::remove()
{
    ThemePreset* p = selected();
    if (!p || p->builtIn || !askYesNo(this, i18n("Delete the theme \"%1\"?").arg(p->name)))
        return;
    // the built-in it was made from takes its place
    const QString next = p->base == QLatin1String("light") ? QStringLiteral("normal") : p->base;
    const QString gone = p->id;
    all_.erase(std::remove_if(all_.begin(), all_.end(), [&](const ThemePreset& x) { return x.id == gone; }), all_.end());
    selectedId_ = next;
    dirty_ = true;
    fillPresets();
    preview();
}

}  // namespace doa
