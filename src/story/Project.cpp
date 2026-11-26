// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "story/Project.h"
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>

namespace folimere
{
Character *Project::character(const QUuid &id)
{
    for (auto &c : characters)
        if (c.id == id)
            return &c;
    return nullptr;
}
const Character *Project::character(const QUuid &id) const
{
    for (const auto &c : characters)
        if (c.id == id)
            return &c;
    return nullptr;
}
void Project::removeCharacter(const QUuid &id)
{
    for (auto &s : scenes)
        s.characters.removeAll(id);
    for (int i = characters.size() - 1; i >= 0; --i)
        if (characters[i].id == id)
            characters.removeAt(i);
}
Scene *Project::scene(const QUuid &id)
{
    for (auto &s : scenes)
        if (s.id == id)
            return &s;
    return nullptr;
}
const Scene *Project::scene(const QUuid &id) const
{
    for (const auto &s : scenes)
        if (s.id == id)
            return &s;
    return nullptr;
}
ReadingPath *Project::path(const QUuid &id)
{
    for (auto &p : paths)
        if (p.id == id)
            return &p;
    return nullptr;
}
const ReadingPath *Project::path(const QUuid &id) const
{
    for (const auto &p : paths)
        if (p.id == id)
            return &p;
    return nullptr;
}
QString Project::chapterTitle(const QUuid &id) const
{
    for (const auto &c : chapters)
        if (c.id == id)
            return c.title;
    return {};
}
QStringList Project::memberships(const QUuid &id) const
{
    QStringList result;
    for (const auto &p : paths)
        for (const auto &o : p.scenes)
            if (o.scene == id)
            {
                result << p.title;
                break;
            }
    return result;
}
bool Project::validate(QString &error) const
{
    error.clear();
    auto fail = [&](const QString &text)
    {
        error = text;
        return false;
    };
    if (id.isNull() || title.trimmed().isEmpty() || paths.isEmpty() || chapters.isEmpty())
        return fail("Project identity, title, chapters, or paths are missing.");
    QSet<QUuid> identities{id}, sceneIds, chapterIds, characterIds;
    auto unique = [&](const QUuid &value)
    {
        if (value.isNull() || identities.contains(value))
            return false;
        identities.insert(value);
        return true;
    };
    const QRegularExpression languageCode("\\A[A-Za-z0-9_-]{2,64}\\z");
    if (!languageCode.match(proofingLanguage).hasMatch() || proofingWords.size() > 50000)
        return fail("Invalid proofing language or oversized project vocabulary.");
    for (const auto &word : proofingWords)
        if (word.trimmed().isEmpty() || word.size() > 128 || word.contains('\n') || word.contains('\r'))
            return fail("Invalid project vocabulary word.");
    for (const auto &scene : scenes)
        if (!scene.proofingLanguage.isEmpty() && !languageCode.match(scene.proofingLanguage).hasMatch())
            return fail("Invalid scene proofing language.");
    for (const auto &c : characters)
    {
        if (!unique(c.id) || c.name.trimmed().isEmpty())
            return fail("Invalid or duplicate character identity, or missing character name.");
        characterIds.insert(c.id);
    }
    for (const auto &s : scenes)
    {
        if (!unique(s.id) || s.title.trimmed().isEmpty() ||
            !QStringList{"Planned", "Draft", "Revised"}.contains(s.status))
            return fail("Invalid or duplicate scene identity, title, or status.");
        sceneIds.insert(s.id);
        QSet<QUuid> cast;
        for (const auto &characterId : s.characters)
        {
            if (!characterIds.contains(characterId) || cast.contains(characterId))
                return fail("A scene references a missing character or repeats a character.");
            cast.insert(characterId);
        }
    }
    for (const auto &c : chapters)
    {
        if (!unique(c.id) || c.title.trimmed().isEmpty())
            return fail("Invalid chapter identity or title.");
        chapterIds.insert(c.id);
    }
    QHash<QUuid, QSet<QUuid>> edges;
    for (const auto &p : paths)
    {
        if (!unique(p.id) || p.title.trimmed().isEmpty())
            return fail("Invalid path identity or title.");
        QSet<QUuid> visited, closedChapters;
        QUuid previous, chapter;
        for (const auto &o : p.scenes)
        {
            if (!sceneIds.contains(o.scene) || !chapterIds.contains(o.chapter) || visited.contains(o.scene))
                return fail("A path references a missing chapter/scene or repeats a scene.");
            if (chapter != o.chapter)
            {
                if (closedChapters.contains(o.chapter))
                    return fail("Keep each chapter together within a reading path.");
                if (!chapter.isNull())
                    closedChapters.insert(chapter);
                chapter = o.chapter;
            }
            visited.insert(o.scene);
            if (!previous.isNull())
                edges[previous].insert(o.scene);
            previous = o.scene;
        }
    }
    // Imported manuscripts can contain long scene chains. Avoid recursive DFS,
    // whose call stack otherwise grows with manuscript length.
    QHash<QUuid, int> incoming;
    for (const auto &scene : scenes)
        incoming.insert(scene.id, 0);
    for (auto it = edges.cbegin(); it != edges.cend(); ++it)
        for (const auto &next : it.value())
            ++incoming[next];
    QVector<QUuid> ready;
    ready.reserve(scenes.size());
    for (auto it = incoming.cbegin(); it != incoming.cend(); ++it)
        if (it.value() == 0)
            ready.append(it.key());
    qsizetype visited = 0;
    while (!ready.isEmpty())
    {
        const auto current = ready.takeLast();
        ++visited;
        for (const auto &next : edges.value(current))
            if (--incoming[next] == 0)
                ready.append(next);
    }
    if (visited != scenes.size())
        return fail("This change creates a story cycle across reading paths.");
    return true;
}
bool Project::moveScene(const QUuid &pathId, const QUuid &sceneId, int delta, QString &error)
{
    Project candidate = *this;
    auto *p = candidate.path(pathId);
    if (!p)
    {
        error = "Reading path is missing.";
        return false;
    }
    for (int i = 0; i < p->scenes.size(); ++i)
        if (p->scenes[i].scene == sceneId)
        {
            if (delta < -i || delta >= p->scenes.size() - i)
            {
                error = "Move within this chapter, or change chapter in the inspector.";
                return false;
            }
            const int target = i + delta;
            if (p->scenes[target].chapter != p->scenes[i].chapter)
            {
                error = "Move within this chapter, or change chapter in the inspector.";
                return false;
            }
            p->scenes.swapItemsAt(i, target);
            if (!candidate.validate(error))
                return false;
            *this = candidate;
            return true;
        }
    error = "Scene is not in the selected path.";
    return false;
}
bool Project::moveChapter(const QUuid &chapterId, int delta, QString &error)
{
    Project candidate = *this;
    int index = -1;
    for (int i = 0; i < chapters.size(); ++i)
        if (chapters[i].id == chapterId)
            index = i;
    if (index < 0 || delta < -index || delta >= chapters.size() - index)
    {
        error = "Chapter cannot move beyond this boundary.";
        return false;
    }
    candidate.chapters.swapItemsAt(index, index + delta);
    QHash<QUuid, int> rank;
    for (int i = 0; i < candidate.chapters.size(); ++i)
        rank[candidate.chapters[i].id] = i;
    for (auto &path : candidate.paths)
        std::stable_sort(path.scenes.begin(), path.scenes.end(), [&](const Occurrence &a, const Occurrence &b)
                         { return rank.value(a.chapter) < rank.value(b.chapter); });
    if (!candidate.validate(error))
        return false;
    *this = candidate;
    return true;
}
bool Project::removeChapter(const QUuid &chapterId, const QUuid &destination, QString &error)
{
    Project candidate = *this;
    if (chapters.size() <= 1 || chapterId == destination || chapterTitle(chapterId).isEmpty() ||
        chapterTitle(destination).isEmpty())
    {
        error = "Keep at least one chapter and choose another destination for its scenes.";
        return false;
    }
    for (auto &path : candidate.paths)
    {
        QVector<Occurrence> moved;
        for (int i = path.scenes.size() - 1; i >= 0; --i)
            if (path.scenes[i].chapter == chapterId)
            {
                auto occurrence = path.scenes.takeAt(i);
                occurrence.chapter = destination;
                moved.prepend(occurrence);
            }
        int insert = path.scenes.size();
        for (int i = 0; i < path.scenes.size(); ++i)
            if (path.scenes[i].chapter == destination)
                insert = i + 1;
        for (const auto &occurrence : moved)
            path.scenes.insert(insert++, occurrence);
    }
    for (int i = candidate.chapters.size() - 1; i >= 0; --i)
        if (candidate.chapters[i].id == chapterId)
            candidate.chapters.removeAt(i);
    if (!candidate.validate(error))
        return false;
    *this = candidate;
    return true;
}
QUuid Project::addScene(const QUuid &pathId, const QUuid &after, const QString &title, const QUuid &chapterId)
{
    auto *p = path(pathId);
    if (!p || chapters.isEmpty() || title.trimmed().isEmpty())
        return {};
    if (!chapterId.isNull() && chapterTitle(chapterId).isEmpty())
        return {};
    Scene s;
    s.title = title.trimmed();
    int position = p->scenes.size();
    QUuid chapter = p->scenes.isEmpty() ? chapters.last().id : p->scenes.last().chapter;
    for (int i = 0; i < p->scenes.size(); ++i)
        if (p->scenes[i].scene == after)
        {
            position = i + 1;
            chapter = p->scenes[i].chapter;
            break;
        }
    if (!chapterId.isNull())
    {
        chapter = chapterId;
        QHash<QUuid, int> rank;
        for (int i = 0; i < chapters.size(); ++i)
            rank[chapters[i].id] = i;
        position = p->scenes.size();
        bool found = false;
        for (int i = 0; i < p->scenes.size(); ++i)
            if (p->scenes[i].chapter == chapterId)
            {
                position = i + 1;
                found = true;
            }
        if (!found)
            for (int i = 0; i < p->scenes.size(); ++i)
                if (rank.value(p->scenes[i].chapter) > rank.value(chapterId))
                {
                    position = i;
                    break;
                }
    }
    p->scenes.insert(position, {s.id, chapter});
    scenes << s;
    return s.id;
}
QUuid Project::alternate(const QUuid &pathId, const QUuid &anchor, const QString &name,
                         const QString &sceneTitle)
{
    const auto *source = path(pathId);
    if (!source || !scene(anchor) || name.trimmed().isEmpty() || sceneTitle.trimmed().isEmpty())
        return {};
    bool included = false;
    for (const auto &o : source->scenes)
        if (o.scene == anchor)
            included = true;
    if (!included)
        return {};
    ReadingPath copy = *source;
    copy.id = QUuid::createUuid();
    copy.title = name.trimmed();
    paths << copy;
    addScene(copy.id, anchor, sceneTitle);
    return copy.id;
}
void Project::removeScene(const QUuid &id)
{
    for (auto &p : paths)
        for (int i = p.scenes.size() - 1; i >= 0; --i)
            if (p.scenes[i].scene == id)
                p.scenes.removeAt(i);
    for (int i = scenes.size() - 1; i >= 0; --i)
        if (scenes[i].id == id)
            scenes.removeAt(i);
}
bool Project::removeFromPath(const QUuid &pathId, const QUuid &sceneId, QString &error)
{
    Project candidate = *this;
    auto *p = candidate.path(pathId);
    if (!p)
    {
        error = "Reading path is missing.";
        return false;
    }
    bool removed = false;
    for (int i = p->scenes.size() - 1; i >= 0; --i)
        if (p->scenes[i].scene == sceneId)
        {
            p->scenes.removeAt(i);
            removed = true;
        }
    if (!removed)
    {
        error = "Scene is not in this path.";
        return false;
    }
    if (!candidate.validate(error))
        return false;
    *this = candidate;
    return true;
}
bool Project::includeScene(const QUuid &pathId, const QUuid &after, const QUuid &sceneId, QString &error)
{
    Project candidate = *this;
    auto *p = candidate.path(pathId);
    if (!p || candidate.chapters.isEmpty() || !candidate.scene(sceneId))
    {
        error = "Scene or path is missing.";
        return false;
    }
    for (const auto &o : p->scenes)
        if (o.scene == sceneId)
        {
            error = "This scene is already in the reading path.";
            return false;
        }
    int position = p->scenes.size();
    QUuid chapter = p->scenes.isEmpty() ? chapters.last().id : p->scenes.last().chapter;
    for (int i = 0; i < p->scenes.size(); ++i)
        if (p->scenes[i].scene == after)
        {
            position = i + 1;
            chapter = p->scenes[i].chapter;
            break;
        }
    p->scenes.insert(position, {sceneId, chapter});
    if (!candidate.validate(error))
        return false;
    *this = candidate;
    return true;
}
Project Project::blank()
{
    Project p;
    p.chapters << Chapter{};
    p.paths << ReadingPath{};
    p.addScene(p.paths.first().id, {}, "Untitled scene");
    return p;
}
Project Project::sample()
{
    Project p = blank();
    p.title = "The Last Train North";
    p.scenes.clear();
    p.paths[0].scenes.clear();
    p.chapters[0].title = "01 · Departure";
    Chapter letter;
    letter.title = "02 · The letter";
    p.chapters << letter;
    Chapter north;
    north.title = "03 · The Northern Line";
    p.chapters << north;
    const QStringList titles{"The platform", "An unopened envelope", "A familiar stranger",
                             "At the river", "Winter Halt",          "Morning arrival"};
    const QStringList prose{
        "The train waited beneath a sky the color of unpolished silver. Mira found her carriage and put her "
        "notebook on the empty seat.",
        "Mira waited until the train had left the city before opening the envelope. Her name was written in "
        "a hand she had spent ten years trying to forget.\n\nBeyond the window, the river kept pace with the "
        "carriage. She turned the letter over. No return address. Only a small blue mark where the paper had "
        "been folded and unfolded.\n\nAt the next station, she could still turn back. She rested her thumb "
        "beneath the seal and listened to the wheels find their rhythm.\n\nThe seat opposite her was empty. "
        "For the first time that morning, she was grateful.",
        "The man stopped beside her seat as though he had mistaken it for his own. He glanced at the "
        "envelope before looking at her face.\n\n“I thought you might be on this train,” he said.\n\nMira "
        "folded the letter once and slipped it into her notebook. There was something familiar in his voice, "
        "but she could not place it.\n\n“Do I know you?” she asked.\n\nHe rested one hand on the empty seat. "
        "“Not yet.”",
        "At the river crossing, Mira watched a narrow road curve away from the railway. She could stay "
        "aboard, or leave at the station and follow it.",
        "Snow covered the platform at Winter Halt. Mira stayed in her seat as the conductor called the last "
        "boarding time.",
        "By morning the mountains had lifted out of the mist. Mira opened her notebook and began a new "
        "page."};
    QUuid previous;
    for (int i = 0; i < titles.size(); ++i)
    {
        const auto id = p.addScene(p.paths[0].id, previous, titles[i]);
        auto *s = p.scene(id);
        s->synopsis = prose[i].section('.', 0, 0) + '.';
        QString html;
        for (const auto &paragraph : prose[i].split("\n\n"))
            html += "<p>" + paragraph.toHtmlEscaped() + "</p>";
        s->html = html;
        p.paths[0].scenes.last().chapter = i == 0 ? p.chapters[0].id : (i < 4 ? letter.id : north.id);
        previous = id;
    }
    p.scenes[1].notes = "Keep the sender unnamed until the river crossing.";
    const auto mainId = p.paths[0].id;
    const auto altId = p.alternate(mainId, p.scenes[3].id, "Riverside detour", "The riverside inn");
    // Replace Winter Halt on the alternate route; both routes rejoin at Morning arrival.
    auto *alt = p.path(altId);
    alt->scenes.removeAt(5);
    p.scenes.last().html = "<p>Mira left the train and followed the river to an inn with a blue door. For "
                           "the first time, she let herself read the letter.</p>";
    Character mira;
    mira.name = "Mira";
    mira.pronouns = "she/her";
    mira.role = "Protagonist";
    mira.description = "A traveler carrying a notebook and an unopened letter.";
    mira.motivation = "Decide whether to confront the past or keep traveling north.";
    Character stranger;
    stranger.name = "The stranger";
    stranger.role = "Fellow traveler";
    stranger.notes = "Keep his connection to the letter ambiguous.";
    p.characters = {mira, stranger};
    for (auto &scene : p.scenes)
        scene.characters << mira.id;
    p.scenes[2].characters << stranger.id;
    return p;
}
} // namespace folimere
