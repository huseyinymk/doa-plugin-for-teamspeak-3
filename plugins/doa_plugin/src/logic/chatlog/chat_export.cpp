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
#include "logic/chatlog/chat_export.h"

#include "logic/i18n.h"

namespace doa {

namespace {
QString when(const QDateTime& t) { return t.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")); }
QString toPart(const ChatEntry& e) { return e.toNick.isEmpty() ? QString() : QStringLiteral(" -> ") + e.toNick; }
// A bare carriage return starts a new line in many editors: a message could pretend to be another entry.
QString oneLineBreak(QString s) { return s.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n')); }
}  // namespace

QString chatKindName(const QString& kind)
{
    if (kind == QLatin1String("server"))
        return i18nc("kind of a chat message", "server");
    if (kind == QLatin1String("channel"))
        return i18nc("kind of a chat message", "channel");
    if (kind == QLatin1String("private"))
        return i18nc("kind of a chat message", "private");
    if (kind == QLatin1String("poke"))
        return i18nc("kind of a chat message", "poke");
    return kind;
}

const QString kBlockedPrefix = QStringLiteral("[blocked] ");
QString chatText(const QString& stored)
{
    return stored.startsWith(kBlockedPrefix) ? withoutDirectionMarks(i18n("[blocked] %1")).arg(stored.mid(kBlockedPrefix.size())) : stored;
}

QString exportText(const QList<ChatEntry>& entries)
{
    QString out;
    for (const ChatEntry& e : entries) {
        QString text = oneLineBreak(chatText(e.text));
        text.replace(QLatin1Char('\n'), QStringLiteral("\n    "));
        out += QStringLiteral("%1 [%2] [%3]%4 %5%6: %7\n")
                   .arg(when(e.at), e.serverName, withoutDirectionMarks(chatKindName(e.kind)), e.channelName.isEmpty() ? QString() : QStringLiteral(" [%1]").arg(e.channelName), e.fromNick,
                        toPart(e), text);
    }
    return out;
}

QString exportHtmlHeader()
{
    return withoutDirectionMarks(QStringLiteral("<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>%1</title>"
                          "<style>body{font-family:sans-serif}table{border-collapse:collapse}td,th{border:1px solid #ccc;padding:2px 6px;"
                          "vertical-align:top}</style></head><body>\n<table>\n<tr><th>%2</th><th>%3</th><th>%4</th><th>%5</th>"
                          "<th>%6</th><th>%7</th><th>%8</th></tr>\n")
        .arg(i18n("DOA Plugin Chat Log").toHtmlEscaped(), i18n("Time").toHtmlEscaped(), i18n("Server").toHtmlEscaped(),
             i18nc("column: kind of chat message", "Kind").toHtmlEscaped(), i18n("Channel").toHtmlEscaped(),
             i18nc("column: who sent the message", "From").toHtmlEscaped(), i18nc("column: who the message went to", "To").toHtmlEscaped(),
             i18nc("column: the message itself", "Text").toHtmlEscaped()));
}

QString exportHtmlRows(const QList<ChatEntry>& entries)
{
    QString rows;
    for (const ChatEntry& e : entries)
        rows += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>\n")
                    .arg(when(e.at), e.serverName.toHtmlEscaped(), withoutDirectionMarks(chatKindName(e.kind)).toHtmlEscaped(), e.channelName.toHtmlEscaped(), e.fromNick.toHtmlEscaped(),
                         e.toNick.toHtmlEscaped(), oneLineBreak(chatText(e.text)).toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>")));
    return rows;
}

QString exportHtmlFooter() { return QStringLiteral("</table>\n</body></html>\n"); }

QString exportHtml(const QList<ChatEntry>& entries) { return exportHtmlHeader() + exportHtmlRows(entries) + exportHtmlFooter(); }

}  // namespace doa
