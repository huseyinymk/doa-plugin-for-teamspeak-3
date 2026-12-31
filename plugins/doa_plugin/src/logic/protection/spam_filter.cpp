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
#include "logic/protection/spam_filter.h"

#include "logic/i18n.h"
#include "logic/text_fold.h"

#include <QRegularExpression>
#include <algorithm>

namespace doa {

namespace {
constexpr qint64 kSweepEveryMs = 60000;

// Without the characters nobody sees (zero width spaces, soft hyphens, …): they would hide a word from the filter.
QString visible(const QString& text)
{
    QString out;
    out.reserve(text.size());
    for (const uint c : text.toUcs4())
        if (QChar::category(c) != QChar::Other_Format)
            out += QString::fromUcs4(&c, 1);
    return out;
}

qint64 keepMs(const SpamTypeRules& r) { return std::max<qint64>(qint64(r.duplicateSeconds), qint64(r.floodSeconds)) * 1000; }
}  // namespace

void SpamFilter::setRules(const SpamConfig& c)
{
    config_ = c;
    for (MsgType t : {MsgType::Poke, MsgType::Private, MsgType::Channel, MsgType::Server}) {
        QStringList& words = foldedWords_[static_cast<int>(t)];
        words.clear();
        for (const QString& w : rulesFor(t).blockedWords) {
            const QString f = searchFold(visible(w).trimmed());
            if (!f.isEmpty())
                words << f;
        }
    }
}

const SpamTypeRules& SpamFilter::rulesFor(MsgType t) const
{
    switch (t) {
        case MsgType::Poke: return config_.pokes;
        case MsgType::Private: return config_.privateMsgs;
        case MsgType::Channel: return config_.channelMsgs;
        case MsgType::Server: return config_.serverMsgs;
    }
    return config_.pokes;
}

void SpamFilter::sweep(qint64 nowMs)
{
    if (nowMs >= lastSweep_ && nowMs - lastSweep_ < kSweepEveryMs)
        return;
    lastSweep_ = nowMs;
    const qint64 keep = std::max({keepMs(config_.pokes), keepMs(config_.privateMsgs), keepMs(config_.channelMsgs), keepMs(config_.serverMsgs)});
    for (auto it = history_.begin(); it != history_.end();) {
        QList<Entry>& hist = it.value();
        hist.erase(std::remove_if(hist.begin(), hist.end(), [&](const Entry& e) { return e.time > nowMs || nowMs - e.time > keep; }), hist.end());
        it = hist.isEmpty() ? history_.erase(it) : std::next(it);
    }
}

std::optional<QString> SpamFilter::check(uint64 tab, MsgType type, const QString& senderUid, const QString& text, qint64 nowMs)
{
    if (!config_.enabled)
        return std::nullopt;
    const SpamTypeRules& r = rulesFor(type);
    const QString trimmed = text.trimmed();
    if (r.blockAll)
        return I18N_NOOP("blocked");
    const QString seen = visible(trimmed).trimmed();
    if (r.blockEmpty && seen.isEmpty())
        return I18N_NOOP("empty");
    if (r.blockLong && trimmed.toUcs4().size() > r.maxLength)  // characters, not UTF-16 units (emoji = 1)
        return I18N_NOOP("too long");
    const QString folded = searchFold(seen);
    static const QRegularExpression tag(QStringLiteral("\\[[^\\[\\]]*\\]"));
    const QString withoutTags = QString(folded).remove(tag);  // "bad[b][/b]word"
    for (const QString& w : foldedWords_[static_cast<int>(type)])
        if (folded.contains(w) || withoutTags.contains(w))
            return I18N_NOOP("blocked word");

    sweep(nowMs);
    auto& hist = history_[QStringLiteral("%1|%2|%3").arg(tab).arg(static_cast<int>(type)).arg(senderUid)];
    if (!hist.isEmpty() && hist.last().time > nowMs)
        hist.clear();  // messages "in the future": the clock went back
    const qint64 keep = keepMs(r);
    while (!hist.isEmpty() && nowMs - hist.first().time > keep)
        hist.removeFirst();
    std::optional<QString> verdict;
    if (r.blockDuplicates)
        for (const Entry& e : hist)
            if (e.text == folded && nowMs - e.time <= qint64(r.duplicateSeconds) * 1000)
                verdict = I18N_NOOP("duplicate");
    if (!verdict && r.blockFlood) {
        int recent = 0;
        for (const Entry& e : hist)
            if (nowMs - e.time <= qint64(r.floodSeconds) * 1000)
                ++recent;
        if (recent >= r.floodCount)
            verdict = I18N_NOOP("flood");
    }
    hist.append({nowMs, folded});
    return verdict;
}

}  // namespace doa
