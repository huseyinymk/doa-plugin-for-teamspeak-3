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
#include "core/json_file.h"

#include "core/logger.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QThread>

namespace doa {

FileStamp fileStamp(const QString& path)
{
    const QFileInfo info(path);
    return info.exists() ? FileStamp(info.lastModified().toMSecsSinceEpoch(), info.size()) : FileStamp(-1, -1);
}

bool readWholeFile(const QString& path, QByteArray* data, QString* why)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QThread::msleep(100);
        if (!f.open(QIODevice::ReadOnly)) {
            *why = f.errorString();
            return false;
        }
    }
    *data = f.readAll();
    *why = f.errorString();
    return f.error() == QFileDevice::NoError;  // (opened, but e.g. its content is locked)
}

bool writeWholeFile(const QString& path, const QByteArray& data, QString* why)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    for (const int wait : {0, 20, 50, 100, 150}) {  // ms; TeamSpeak stands still meanwhile
        QThread::msleep(wait);
        QSaveFile f(path);
        if (f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit())
            return true;
        *why = f.errorString();
    }
    return false;
}

QString setAside(const QString& path)
{
    const QString kept = path + QStringLiteral(".corrupt-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    return QFile::rename(path, kept) ? kept : QString();
}

QJsonDocument JsonFile::load()
{
    stamp_ = fileStamp(path_);
    if (!QFileInfo::exists(path_))
        return {};
    QString why;
    QJsonDocument doc;
    QByteArray data;
    if (readWholeFile(path_, &data, &why)) {
        if (data.isEmpty())
            return {};  // nothing in it to lose
        QJsonParseError pe;
        doc = QJsonDocument::fromJson(data, &pe);
        if (pe.error != QJsonParseError::NoError)
            why = QStringLiteral("damaged: %1 at %2").arg(pe.errorString()).arg(pe.offset);
        else if (root_ == Root::Object ? !doc.isObject() : !doc.isArray())
            why = QStringLiteral("not a file of this kind");
        else
            return doc;
        damaged_ = true;
    }
    writable_ = false;
    logError(QStringLiteral("files"), QStringLiteral("Cannot read %1 (%2): it is not written over.").arg(path_, why));
    return {};
}

bool JsonFile::save(const QJsonDocument& doc, QJsonDocument::JsonFormat format)
{
    if (!writable_)
        return false;
    QString why;
    if (writeWholeFile(path_, doc.toJson(format), &why)) {
        stamp_ = fileStamp(path_);
        return true;
    }
    logError(QStringLiteral("files"), QStringLiteral("Could not write %1: %2").arg(path_, why));
    return false;
}

}  // namespace doa
