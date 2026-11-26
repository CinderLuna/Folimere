// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORY_PROJECT_H
#define FOLIMERE_STORY_PROJECT_H
#include "story/Character.h"
#include "story/Scene.h"
#include <QStringList>
#include <QVector>

namespace folimere
{
struct Chapter
{
    QUuid id = QUuid::createUuid();
    QString title = "Chapter 1";
};
struct Occurrence
{
    QUuid scene;
    QUuid chapter;
};
struct ReadingPath
{
    QUuid id = QUuid::createUuid();
    QString title = "Main manuscript";
    QVector<Occurrence> scenes;
};
struct Project
{
    QUuid id = QUuid::createUuid();
    QString title = "Untitled novel";
    QVector<Scene> scenes;
    QVector<Chapter> chapters;
    QVector<ReadingPath> paths;
    QVector<Character> characters;
    QString proofingLanguage = "none";
    QStringList proofingWords;
    Character *character(const QUuid &id);
    const Character *character(const QUuid &id) const;
    void removeCharacter(const QUuid &id);
    Scene *scene(const QUuid &id);
    const Scene *scene(const QUuid &id) const;
    ReadingPath *path(const QUuid &id);
    const ReadingPath *path(const QUuid &id) const;
    QString chapterTitle(const QUuid &id) const;
    QStringList memberships(const QUuid &sceneId) const;
    bool validate(QString &error) const;
    bool moveScene(const QUuid &pathId, const QUuid &sceneId, int delta, QString &error);
    bool moveChapter(const QUuid &chapterId, int delta, QString &error);
    bool removeChapter(const QUuid &chapterId, const QUuid &destination, QString &error);
    QUuid addScene(const QUuid &pathId, const QUuid &after, const QString &title,
                   const QUuid &chapterId = {});
    QUuid alternate(const QUuid &pathId, const QUuid &anchor, const QString &name, const QString &sceneTitle);
    void removeScene(const QUuid &id);
    bool removeFromPath(const QUuid &pathId, const QUuid &sceneId, QString &error);
    bool includeScene(const QUuid &pathId, const QUuid &after, const QUuid &sceneId, QString &error);
    static Project blank();
    static Project sample();
};
} // namespace folimere

#endif // FOLIMERE_STORY_PROJECT_H
