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

#include "logic/project_link.h"

#include <functional>

class QObject;
class QWidget;

namespace doa {

// Asks yamakoglu.com where a link of the project leads now. `done` gets the address, or an empty one when there was no usable
// answer within three seconds. Deleting `owner` cancels the question.
void askLinkServer(QObject* owner, const ProjectLink& link, std::function<void(const QString& address)> done);

// The address this copy uses without an answer: the last one the user confirmed, else its own.
QString knownAddress(const ProjectLink& link);

enum class LinkAsked {
    ByUser,   // a click: asks about a new address every time
    ByTimer,  // nobody clicked: asks once about each new address
};
// Asks the server, and the user when it names another address than the known one. `done` gets the address to use (a new one only
// after it was confirmed); refused: the user did not want the new one. Only while `context` lives.
void findLink(QWidget* parent, QObject* context, const ProjectLink& link, LinkAsked by, std::function<void(const QString& address, bool refused)> done);

// Opens a link of the project in the browser, unless a new address was refused. `finished` (optional) comes in any case.
void openLink(QWidget* parent, const ProjectLink& link, std::function<void()> finished = {});

}  // namespace doa
