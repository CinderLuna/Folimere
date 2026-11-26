// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "storage/RecoveryStore.h"
#include "storage/ProjectStore.h"
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>

namespace folimere
{
QString RecoveryStore::directory()
{
    const auto fallback =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/recovery";
    const auto configured = QSettings().value("recovery/directory", fallback).toString();
    return configured.trimmed().isEmpty() ? fallback : configured;
}
QStringList RecoveryStore::available(const QString &directory)
{
    QStringList result;
    if (directory.trimmed().isEmpty())
        return result;
    const QDir dir(directory);
    QSet<QString> seen;
    for (auto name : dir.entryList({"*.folimere", "*.folimere.bak"}, QDir::Files, QDir::Time))
    {
        if (name.endsWith(".bak", Qt::CaseInsensitive))
            name.chop(4);
        const auto path = dir.absoluteFilePath(name);
        if (seen.contains(path))
            continue;
        seen.insert(path);
        QLockFile owner(path + ".active.lock");
        if (owner.tryLock())
            result << path;
    }
    return result;
}
bool RecoveryStore::save(const QString &path, const Project &project, QString &error)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    return ProjectStore::save(path, project, ProjectStore::digest(path), error);
}
bool RecoveryStore::load(const QString &path, Project &project, QString &error, bool *previous)
{
    if (previous)
        *previous = false;
    if (ProjectStore::load(path, project, error))
        return true;
    const auto currentError = error;
    if (ProjectStore::load(path + ".bak", project, error))
    {
        if (previous)
            *previous = true;
        return true;
    }
    error = currentError + " No valid previous checkpoint was available.";
    return false;
}
} // namespace folimere
