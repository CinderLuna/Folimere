// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_APPLICATION_PROJECTLIBRARY_H
#define FOLIMERE_APPLICATION_PROJECTLIBRARY_H
#include <QDateTime>
#include <QStringList>
#include <QVector>
namespace folimere
{
struct ProjectLibraryEntry
{
    QString path, name;
    QDateTime modified;
    bool exists = false;
};
// Local discovery/history only. Never loads manuscript content or owns widgets.
class ProjectLibrary
{
  public:
    // Resolve existing files/parents so aliases share a lock and recent-project identity.
    static QString resolvedPath(const QString &path);
    static bool samePath(const QString &left, const QString &right);
    static QString folder();
    static bool setFolder(const QString &path);
    static QVector<ProjectLibraryEntry> entries();
    static bool record(const QString &path);
    static bool forget(const QString &path);
    static bool create(const QString &name, const QString &path, QString &error);
};
} // namespace folimere

#endif // FOLIMERE_APPLICATION_PROJECTLIBRARY_H
