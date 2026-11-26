// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORAGE_RECOVERYSTORE_H
#define FOLIMERE_STORAGE_RECOVERYSTORE_H
#include "story/Project.h"
#include <QStringList>

namespace folimere
{
// Complete recovery checkpoints, independent of the user's project destination.
class RecoveryStore
{
  public:
    static QString directory();
    static QStringList available(const QString &directory);
    static bool save(const QString &path, const Project &project, QString &error);
    static bool load(const QString &path, Project &project, QString &error, bool *previous = nullptr);
};
} // namespace folimere

#endif // FOLIMERE_STORAGE_RECOVERYSTORE_H
