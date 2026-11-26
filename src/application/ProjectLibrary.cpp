// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/ProjectLibrary.h"
#include "storage/ProjectStore.h"
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
namespace folimere
{
namespace
{
QString absolute(const QString &path)
{
    return ProjectLibrary::resolvedPath(path);
}
QString key(const QString &path)
{
    const auto value = absolute(path);
#if defined(Q_OS_WIN)
    return value.toCaseFolded();
#else
    return value;
#endif
}
void remove(QStringList &paths, const QString &path)
{
    for (int i = paths.size() - 1; i >= 0; --i)
        if (key(paths[i]) == key(path))
            paths.removeAt(i);
}
} // namespace
QString ProjectLibrary::resolvedPath(const QString &path)
{
    if (path.trimmed().isEmpty())
        return {};
    const QFileInfo info(path);
    const auto file = info.canonicalFilePath();
    if (!file.isEmpty())
        return QDir::cleanPath(file);
    const auto parent = QFileInfo(info.absolutePath()).canonicalFilePath();
    return QDir::cleanPath(parent.isEmpty() ? info.absoluteFilePath()
                                            : QDir(parent).filePath(info.fileName()));
}
bool ProjectLibrary::samePath(const QString &left, const QString &right)
{
    return key(left) == key(right);
}
QString ProjectLibrary::folder()
{
    return QSettings()
        .value("projects/folder",
               QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/Folimere")
        .toString();
}
bool ProjectLibrary::setFolder(const QString &path)
{
    if (path.trimmed().isEmpty())
        return false;
    QSettings settings;
    settings.setValue("projects/folder", absolute(path));
    settings.sync();
    return settings.status() == QSettings::NoError;
}
QVector<ProjectLibraryEntry> ProjectLibrary::entries()
{
    QSettings settings;
    QVector<ProjectLibraryEntry> result;
    QSet<QString> seen, hidden;
    for (const auto &path : settings.value("projects/hiddenPaths").toStringList())
        hidden.insert(key(path));
    auto paths = settings.value("projects/recentPaths").toStringList();
    for (const auto &info : QDir(folder()).entryInfoList({"*.folimere"}, QDir::Files, QDir::Time))
        paths << info.absoluteFilePath();
    for (const auto &path : paths)
    {
        if (path.trimmed().isEmpty())
            continue;
        const auto identity = key(path);
        if (seen.contains(identity) || hidden.contains(identity))
            continue;
        seen.insert(identity);
        const QFileInfo info(absolute(path));
        result << ProjectLibraryEntry{info.absoluteFilePath(), info.completeBaseName(), info.lastModified(),
                                      info.isFile()};
    }
    return result;
}
bool ProjectLibrary::record(const QString &path)
{
    if (path.trimmed().isEmpty())
        return false;
    QSettings settings;
    const auto previousRecent = settings.value("projects/recentPaths").toStringList();
    auto recent = previousRecent;
    remove(recent, path);
    recent.prepend(absolute(path));
    while (recent.size() > 30)
        recent.removeLast();
    const auto previousHidden = settings.value("projects/hiddenPaths").toStringList();
    auto hidden = previousHidden;
    remove(hidden, path);
    if (recent == previousRecent && hidden == previousHidden)
        return settings.status() == QSettings::NoError;
    settings.setValue("projects/recentPaths", recent);
    settings.setValue("projects/hiddenPaths", hidden);
    settings.sync();
    return settings.status() == QSettings::NoError;
}
bool ProjectLibrary::forget(const QString &path)
{
    if (path.trimmed().isEmpty())
        return false;
    QSettings settings;
    auto recent = settings.value("projects/recentPaths").toStringList();
    remove(recent, path);
    auto hidden = settings.value("projects/hiddenPaths").toStringList();
    remove(hidden, path);
    hidden << absolute(path);
    settings.setValue("projects/recentPaths", recent);
    settings.setValue("projects/hiddenPaths", hidden);
    settings.sync();
    return settings.status() == QSettings::NoError;
}
bool ProjectLibrary::create(const QString &name, const QString &path, QString &error)
{
    error.clear();
    if (name.trimmed().isEmpty() || path.trimmed().isEmpty())
    {
        error = "Enter a project name and choose a project file.";
        return false;
    }
    const QFileInfo target(absolute(path));
    if (target.exists())
    {
        error = "That file already exists. Choose a new filename; existing files are never replaced by New "
                "project.";
        return false;
    }
    if (!QDir().mkpath(target.absolutePath()))
    {
        error = "The project folder could not be created. Choose a writable folder.";
        return false;
    }
    QLockFile owner(target.absoluteFilePath() + ".lock");
    if (!owner.tryLock())
    {
        error = "The new file could not be locked. Check the folder or choose another filename.";
        return false;
    }
    auto project = Project::blank();
    project.title = name.trimmed();
    return ProjectStore::save(target.absoluteFilePath(), project, {}, error);
}
} // namespace folimere
