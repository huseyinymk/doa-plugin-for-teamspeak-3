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
#include "test_registry.h"

#include "core/json_file.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

using namespace doa;

namespace {
bool write(const QString& path, const QByteArray& data)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
}
QByteArray read(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class JsonFileTests : public QObject {
    Q_OBJECT
  private slots:
    void changesOfOthersAreNoticed()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("x.json");
        JsonFile f(path, JsonFile::Root::Array);
        f.load();
        QVERIFY(!f.changedOnDisk());  // none, as before
        QVERIFY(f.save(QJsonDocument(QJsonArray{1}), QJsonDocument::Compact));
        QVERIFY(!f.changedOnDisk());  // written by itself
        QVERIFY(write(path, "[1,2]"));
        QVERIFY(f.changedOnDisk());
        QCOMPARE(f.load().array().size(), 2);
        QVERIFY(!f.changedOnDisk());
    }

    void missingFileIsWritten()
    {
        QTemporaryDir dir;
        JsonFile f(dir.filePath("sub/x.json"), JsonFile::Root::Object);
        QVERIFY(f.load().isNull());
        QVERIFY(f.writable());
        const QJsonDocument doc(QJsonObject{{"a", 1}});
        QVERIFY(f.save(doc, QJsonDocument::Compact));  // makes its folder
        JsonFile again(f.path(), JsonFile::Root::Object);
        QCOMPARE(again.load(), doc);
        QVERIFY(again.save(QJsonDocument(QJsonObject{{"a", 2}}), QJsonDocument::Compact));
        QCOMPARE(read(f.path()), QByteArray("{\"a\":2}"));
    }

    void damagedFileIsNeverOverwritten_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::newRow("cut off") << QByteArray("{\"deleted\":[{\"id\":\"1\"");
        QTest::newRow("another kind") << QByteArray("[1,2]");
        QTest::newRow("zeros") << QByteArray(64, '\0');
    }
    void damagedFileIsNeverOverwritten()
    {
        QFETCH(QByteArray, content);
        QTemporaryDir dir;
        const QString path = dir.filePath("x.json");
        QVERIFY(write(path, content));
        JsonFile f(path, JsonFile::Root::Object);
        QVERIFY(f.load().isNull());
        QVERIFY(!f.writable());
        QVERIFY(!f.save(QJsonDocument(QJsonObject{{"a", 1}}), QJsonDocument::Compact));
        QCOMPARE(read(path), content);
    }

    void unreadableFileIsNeverOverwritten()
    {
        // it exists but cannot be opened (here: a folder with that name; in real life a lock of another program)
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkdir("x.json"));
        JsonFile f(dir.filePath("x.json"), JsonFile::Root::Array);
        QVERIFY(f.load().isNull());
        QVERIFY(!f.writable());
        QVERIFY(!f.save(QJsonDocument(QJsonArray{1}), QJsonDocument::Compact));
    }

    void emptyFileHoldsNothingToLose()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("x.json");
        QVERIFY(write(path, {}));
        JsonFile f(path, JsonFile::Root::Array);
        QVERIFY(f.load().isNull());
        QVERIFY(f.writable());
    }
};
DOA_TEST(JsonFileTests)
#include "test_json_file.moc"
