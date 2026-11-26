// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_APPLICATION_MANUSCRIPT_H
#define FOLIMERE_APPLICATION_MANUSCRIPT_H
#include "story/Project.h"
namespace folimere
{
// Renders exactly one path. Private notes, synopsis, and unused scenes are never included.
QString renderManuscript(const Project &project, const QUuid &pathId, bool markdown);
} // namespace folimere

#endif // FOLIMERE_APPLICATION_MANUSCRIPT_H
