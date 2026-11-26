// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORY_SCENE_H
#define FOLIMERE_STORY_SCENE_H
#include <QString>
#include <QUuid>
#include <QVector>

namespace folimere
{
struct Scene
{
    QUuid id = QUuid::createUuid();
    QString title = QStringLiteral("Untitled scene");
    QString html;
    QString synopsis;
    QString notes;
    QString status = QStringLiteral("Draft");
    QVector<QUuid> characters;
    QString proofingLanguage; // Empty inherits the project language; "none" disables checking.
};
} // namespace folimere

#endif // FOLIMERE_STORY_SCENE_H
