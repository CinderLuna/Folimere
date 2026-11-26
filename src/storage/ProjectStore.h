// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORAGE_PROJECTSTORE_H
#define FOLIMERE_STORAGE_PROJECTSTORE_H
#include "story/Project.h"

namespace folimere
{
class ProjectStore
{
  public:
    static bool load(const QString &path, Project &project, QString &error, bool *legacy = nullptr);
    // expectedDigest is required for overwrites; empty permits creation only.
    static bool save(const QString &path, const Project &project, const QByteArray &expectedDigest,
                     QString &error);
    static QByteArray digest(const QString &path);
};
} // namespace folimere

#endif // FOLIMERE_STORAGE_PROJECTSTORE_H
