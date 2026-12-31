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

#include <QString>

#include <optional>

namespace doa {

// An IP address written out: "1.2.3.4" (four numbers) or IPv6. (QHostAddress alone also takes short forms: "404".)
bool isIpLiteral(const QString& text);

constexpr quint16 kDefaultPort = 9987;

// A server address as typed: "host", "host:port", "1.2.3.4:9987", "[2001:db8::1]:9987", "2001:db8::1".
struct ServerAddress {
    QString host;         // lower-case, no brackets
    quint16 port = kDefaultPort;  // the typed port, else TeamSpeak's default
    bool isIp = false;    // already an IP: nothing to resolve
};

ServerAddress parseAddress(const QString& typed);

// The domain whose TSDNS server may know a host name: the part that was registered ("example.com" for
// "ts.voice.example.com"). Below common two-part suffixes it has three labels ("example.co.uk", never "co.uk").
// Empty for an IP, a single label or a bare suffix.
QString tsdnsDomain(const QString& host);

struct TsdnsAnswer {
    QString ip;
    quint16 port = 0;
};

// The answer of a TSDNS server ("404" or anything else that is not an address: nullopt). Its format is described in the
// readme of TeamSpeak's own TSDNS server: "ip", "ip:port" or "ip:$PORT" ($PORT = the port the client typed; no port =
// 9987), IPv6 in brackets, several of them separated by spaces. IPv4 is preferred, as in the A/AAAA lookup.
std::optional<TsdnsAnswer> parseTsdnsAnswer(const QString& answer, quint16 typedPort);

}  // namespace doa
