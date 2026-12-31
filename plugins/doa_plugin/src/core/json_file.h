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

#include <QJsonDocument>
#include <QPair>
#include <QString>

namespace doa {

// Tells whether a file was written in between: its time and size (-1 when there is none).
using FileStamp = QPair<qint64, qint64>;
FileStamp fileStamp(const QString& path);

// The whole content of a file that exists. Somebody (a virus scanner, a backup program) may hold it for a moment: tried
// again after a short wait. False with the reason when it cannot be read.
bool readWholeFile(const QString& path, QByteArray* data, QString* why);

// Replaces the whole file (atomic; its folder is made when there is none). Tried again a few times when somebody holds the
// file for a moment, as above. False with the reason when it was not written.
bool writeWholeFile(const QString& path, const QByteArray& data, QString* why);

// Renames a damaged file: it is kept, and a new one can be written. The new name, or nothing when that is not possible.
QString setAside(const QString& path);

// A JSON file in DOA's data folder that is read once and then rewritten as a whole (a server's channel backup, the
// connection history). A file that exists but cannot be read (locked by another program, damaged) is never written in
// this session: everything in it would be replaced by the little this session knows.
class JsonFile {
  public:
    enum class Root { Object, Array };  // what the file holds; anything else counts as damaged
    JsonFile() = default;
    JsonFile(QString path, Root root) : path_(std::move(path)), root_(root) {}

    const QString& path() const { return path_; }
    // The content; a null document when there is no file (or an empty one), or when it cannot be read (writable() is
    // false from then on, and the reason was logged).
    QJsonDocument load();
    bool writable() const { return writable_; }
    bool damaged() const { return damaged_; }  // that is why: its content was read, but it is not such a file
    // Somebody else (a second TeamSpeak process) wrote the file since the last load() or save().
    bool changedOnDisk() const { return stamp_ != fileStamp(path_); }
    // Replaces the file (atomic). False when it was not written: refused after a failed load(), or a write error (logged).
    bool save(const QJsonDocument& doc, QJsonDocument::JsonFormat format);

  private:
    QString path_;
    Root root_ = Root::Object;
    bool writable_ = true, damaged_ = false;
    FileStamp stamp_{-1, -1};
};

}  // namespace doa
