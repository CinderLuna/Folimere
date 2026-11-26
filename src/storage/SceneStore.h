// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORAGE_SCENESTORE_H
#define FOLIMERE_STORAGE_SCENESTORE_H
#include "story/Scene.h"

namespace folimere
{
// Callers own locking and dirty state. Loading never mutates the destination on failure.
class SceneStore
{
  public:
    static bool load(const QString &path, Scene &scene, QString &error);
    static bool save(const QString &path, const Scene &scene, QString &error);
};
} // namespace folimere

#endif // FOLIMERE_STORAGE_SCENESTORE_H
