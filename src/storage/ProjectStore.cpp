// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "storage/ProjectStore.h"
#include "storage/FileLimits.h"
#include "storage/SceneStore.h"
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace
{
QString id(const QUuid &value)
{
    return value.toString(QUuid::WithoutBraces);
}
bool atomicWrite(const QString &path, const QByteArray &bytes, QString &error)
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
QByteArray ProjectStore::digest(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return hash.addData(&file) ? hash.result() : QByteArray{};
}
bool ProjectStore::load(const QString &path, Project &project, QString &error, bool *legacy)
{
    error.clear();
    if (legacy)
        *legacy = false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = file.errorString();
        return false;
    }
    QByteArray bytes;
    if (!readBoundedFile(file, maximumProjectBytes, bytes, error))
        return false;
    QJsonParseError parse;
    const auto doc = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject())
    {
        error = "Invalid project JSON.";
        return false;
    }
    const auto root = doc.object();
    if (root.value("format").toString() == "folimere-scene")
    {
        Scene scene;
        if (!SceneStore::load(path, scene, error))
            return false;
        if (scene.title.trimmed().isEmpty())
            scene.title = "Imported scene";
        Project converted = Project::blank();
        converted.scenes = {scene};
        converted.title = scene.title;
        converted.paths[0].scenes = {{scene.id, converted.chapters[0].id}};
        project = converted;
        if (legacy)
            *legacy = true;
        return true;
    }
    const auto version = root.value("version").toDouble(-1);
    if (root.value("format").toString() != "folimere-project" || (version != 1 && version != 2))
    {
        error = "Unsupported project format or version. File was not changed.";
        return false;
    }
    if (!root.value("title").isString() || !root.value("scenes").isArray() ||
        !root.value("chapters").isArray() || !root.value("paths").isArray())
    {
        error = "Project fields are missing.";
        return false;
    }
    Project loaded;
    loaded.id = QUuid(root.value("id").toString());
    loaded.title = root.value("title").toString();
    if (root.contains("proofing"))
    {
        const auto value = root.value("proofing");
        if (!value.isObject() || !value.toObject().value("language").isString() ||
            !value.toObject().value("words").isArray())
        {
            error = "Invalid project proofing settings.";
            return false;
        }
        loaded.proofingLanguage = value.toObject().value("language").toString();
        for (const auto &word : value.toObject().value("words").toArray())
        {
            if (!word.isString())
            {
                error = "Invalid project vocabulary.";
                return false;
            }
            loaded.proofingWords << word.toString();
        }
    }
    if (version == 2)
    {
        if (!root.value("characters").isArray())
        {
            error = "Character records are missing.";
            return false;
        }
        for (const auto &value : root.value("characters").toArray())
        {
            const auto o = value.toObject();
            for (const auto &key :
                 {"name", "aliases", "pronouns", "role", "group", "description", "motivation", "notes"})
                if (!o.value(key).isString())
                {
                    error = "Invalid character fields.";
                    return false;
                }
            Character c;
            c.id = QUuid(o.value("id").toString());
            c.name = o.value("name").toString();
            c.aliases = o.value("aliases").toString();
            c.pronouns = o.value("pronouns").toString();
            c.role = o.value("role").toString();
            c.group = o.value("group").toString();
            c.description = o.value("description").toString();
            c.motivation = o.value("motivation").toString();
            c.notes = o.value("notes").toString();
            loaded.characters << c;
        }
    }
    for (const auto &value : root.value("scenes").toArray())
    {
        const auto o = value.toObject();
        for (const auto &key : {"title", "html", "synopsis", "notes", "status"})
            if (!o.value(key).isString())
            {
                error = "Invalid scene fields.";
                return false;
            }
        Scene s;
        s.id = QUuid(o.value("id").toString());
        s.title = o.value("title").toString();
        s.html = o.value("html").toString();
        s.synopsis = o.value("synopsis").toString();
        s.notes = o.value("notes").toString();
        s.status = o.value("status").toString();
        if (o.contains("proofingLanguage") && !o.value("proofingLanguage").isString())
        {
            error = "Invalid scene proofing language.";
            return false;
        }
        s.proofingLanguage = o.value("proofingLanguage").toString();
        if (version == 2)
        {
            if (!o.value("characters").isArray())
            {
                error = "Scene cast is missing.";
                return false;
            }
            for (const auto &entry : o.value("characters").toArray())
                s.characters << QUuid(entry.toString());
        }
        loaded.scenes << s;
    }
    for (const auto &value : root.value("chapters").toArray())
    {
        const auto o = value.toObject();
        if (!o.value("title").isString())
        {
            error = "Invalid chapter fields.";
            return false;
        }
        Chapter c;
        c.id = QUuid(o.value("id").toString());
        c.title = o.value("title").toString();
        loaded.chapters << c;
    }
    for (const auto &value : root.value("paths").toArray())
    {
        const auto o = value.toObject();
        if (!o.value("title").isString() || !o.value("scenes").isArray())
        {
            error = "Invalid path fields.";
            return false;
        }
        ReadingPath p;
        p.id = QUuid(o.value("id").toString());
        p.title = o.value("title").toString();
        for (const auto &entry : o.value("scenes").toArray())
        {
            const auto item = entry.toObject();
            p.scenes << Occurrence{QUuid(item.value("scene").toString()),
                                   QUuid(item.value("chapter").toString())};
        }
        loaded.paths << p;
    }
    if (!loaded.validate(error))
        return false;
    project = loaded;
    return true;
}
bool ProjectStore::save(const QString &path, const Project &project, const QByteArray &expectedDigest,
                        QString &error)
{
    if (!project.validate(error))
        return false;
    QJsonArray scenes, chapters, paths, characters;
    for (const auto &s : project.scenes)
    {
        QJsonArray cast;
        for (const auto &characterId : s.characters)
            cast << id(characterId);
        scenes << QJsonObject{{"id", id(s.id)},     {"title", s.title},
                              {"html", s.html},     {"synopsis", s.synopsis},
                              {"notes", s.notes},   {"status", s.status},
                              {"characters", cast}, {"proofingLanguage", s.proofingLanguage}};
    }
    for (const auto &c : project.characters)
        characters << QJsonObject{{"id", id(c.id)},
                                  {"name", c.name},
                                  {"aliases", c.aliases},
                                  {"pronouns", c.pronouns},
                                  {"role", c.role},
                                  {"group", c.group},
                                  {"description", c.description},
                                  {"motivation", c.motivation},
                                  {"notes", c.notes}};
    for (const auto &c : project.chapters)
        chapters << QJsonObject{{"id", id(c.id)}, {"title", c.title}};
    for (const auto &p : project.paths)
    {
        QJsonArray entries;
        for (const auto &o : p.scenes)
            entries << QJsonObject{{"scene", id(o.scene)}, {"chapter", id(o.chapter)}};
        paths << QJsonObject{{"id", id(p.id)}, {"title", p.title}, {"scenes", entries}};
    }
    const QJsonObject root{
        {"format", "folimere-project"},
        {"version", 2},
        {"id", id(project.id)},
        {"title", project.title},
        {"scenes", scenes},
        {"chapters", chapters},
        {"paths", paths},
        {"characters", characters},
        {"proofing", QJsonObject{{"language", project.proofingLanguage},
                                 {"words", QJsonArray::fromStringList(project.proofingWords)}}}};
    const QByteArray bytes = QJsonDocument(root).toJson();
    if (bytes.size() > maximumProjectBytes)
    {
        error = "The project exceeds the 128 MiB safety limit. Existing files were not changed.";
        return false;
    }
    if (QFileInfo::exists(path))
    {
        if (expectedDigest.isEmpty() || digest(path) != expectedDigest)
        {
            error = "The destination changed externally. Save As to preserve both versions.";
            return false;
        }
        Project previous;
        bool legacy = false;
        if (!load(path, previous, error, &legacy))
            return false;
        if (legacy)
        {
            error = "Use Save As to migrate the legacy scene without replacing its original.";
            return false;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
        {
            error = file.errorString();
            return false;
        }
        QByteArray backup;
        if (!readBoundedFile(file, maximumProjectBytes, backup, error))
            return false;
        file.close();
        if (QFileInfo::exists(path + ".bak"))
        {
            Project existingBackup;
            bool legacyBackup = false;
            if (!load(path + ".bak", existingBackup, error, &legacyBackup) || legacyBackup)
            {
                error = "The existing backup was left untouched because its format could not be safely "
                        "replaced. Use Save As to choose another destination. " +
                        error;
                return false;
            }
        }
        if (!atomicWrite(path + ".bak", backup, error))
            return false;
    }
    else if (!expectedDigest.isEmpty())
    {
        error = "The saved project disappeared. Use Save As to choose a new destination.";
        return false;
    }
    return atomicWrite(path, bytes, error);
}
} // namespace folimere
