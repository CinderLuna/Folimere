// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "storage/SceneStore.h"
#include "storage/FileLimits.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace
{
bool writeAtomically(const QString &path, const QByteArray &bytes, QString &error)
{
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
    {
        error = file.errorString();
        return false;
    }
    return true;
}
} // namespace

namespace folimere
{
bool SceneStore::load(const QString &path, Scene &scene, QString &error)
{
    error.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = file.errorString();
        return false;
    }
    QJsonParseError parse;
    QByteArray bytes;
    if (!readBoundedFile(file, maximumProjectBytes, bytes, error))
        return false;
    const auto document = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject())
    {
        error = QStringLiteral("Invalid project JSON: %1").arg(parse.errorString());
        return false;
    }
    const auto object = document.object();
    if (object.value("format").toString() != "folimere-scene" || object.value("version").toDouble(-1) != 1)
    {
        error = QStringLiteral("Unsupported project format or version. File was not changed.");
        return false;
    }
    Scene loaded;
    loaded.id = QUuid(object.value("id").toString());
    if (loaded.id.isNull() || !object.value("title").isString() || !object.value("html").isString())
    {
        error = QStringLiteral("Project scene fields are missing or invalid.");
        return false;
    }
    loaded.title = object.value("title").toString();
    loaded.html = object.value("html").toString();
    scene = loaded;
    return true;
}

bool SceneStore::save(const QString &path, const Scene &scene, QString &error)
{
    error.clear();
    if (scene.id.isNull())
    {
        error = QStringLiteral("Cannot save a scene without an identity.");
        return false;
    }
    const QJsonObject object{{"format", "folimere-scene"},
                             {"version", 1},
                             {"id", scene.id.toString(QUuid::WithoutBraces)},
                             {"title", scene.title},
                             {"html", scene.html}};
    const QByteArray bytes = QJsonDocument(object).toJson();
    if (bytes.size() > maximumProjectBytes)
    {
        error = "The scene exceeds the 128 MiB safety limit. Existing files were not changed.";
        return false;
    }
    if (QFileInfo::exists(path))
    {
        Scene previous;
        if (!load(path, previous, error))
            return false; // Never overwrite an invalid or newer-format file.
        QFile original(path);
        if (!original.open(QIODevice::ReadOnly))
        {
            error = original.errorString();
            return false;
        }
        QByteArray previousBytes;
        if (!readBoundedFile(original, maximumProjectBytes, previousBytes, error))
            return false;
        original.close();
        if (QFileInfo::exists(path + ".bak"))
        {
            Scene existingBackup;
            if (!load(path + ".bak", existingBackup, error))
            {
                error = "The existing backup was left untouched because its format could not be safely "
                        "replaced. Use Save As to choose another destination. " +
                        error;
                return false;
            }
        }
        if (!writeAtomically(path + ".bak", previousBytes, error))
            return false;
    }
    return writeAtomically(path, bytes, error);
}
} // namespace folimere
