// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Search.h"
#include <QTextBoundaryFinder>
namespace folimere
{
namespace
{
QString excerptAround(const QString &text, qsizetype match)
{
    auto start = qMax(qsizetype(0), match - 35);
    auto end = qMin(text.size(), start + 130);
    QTextBoundaryFinder boundaries(QTextBoundaryFinder::Grapheme, text);
    boundaries.setPosition(start);
    if (!boundaries.isAtBoundary())
        start = boundaries.toPreviousBoundary();
    boundaries.setPosition(end);
    if (!boundaries.isAtBoundary())
        end = boundaries.toNextBoundary();
    auto excerpt = text.mid(start, end - start).simplified();
    if (start > 0)
        excerpt.prepend("…");
    return excerpt;
}
} // namespace
QVector<SearchHit> searchCharacters(const QVector<Character> &characters, const QString &query, int limit)
{
    QVector<SearchHit> hits;
    const auto needle = query.trimmed();
    if (needle.size() < 2 || limit <= 0)
        return hits;
    for (const auto &character : characters)
    {
        const QList<QPair<QString, QString>> fields{{"Name", character.name},
                                                    {"Aliases", character.aliases},
                                                    {"Role", character.role},
                                                    {"Group", character.group},
                                                    {"Pronouns", character.pronouns},
                                                    {"Description", character.description},
                                                    {"Motivation", character.motivation},
                                                    {"Notes", character.notes}};
        for (const auto &field : fields)
        {
            const auto offset = field.second.indexOf(needle, 0, Qt::CaseInsensitive);
            if (offset < 0)
                continue;
            const auto excerpt = excerptAround(field.second, offset);
            hits << SearchHit{character.id, character.name, field.first, excerpt};
            break;
        }
        if (hits.size() >= limit)
            break;
    }
    return hits;
}
QVector<SearchHit> searchScenes(const QVector<SearchEntry> &entries, const QString &query, int limit)
{
    QVector<SearchHit> hits;
    const auto needle = query.trimmed();
    if (needle.size() < 2 || limit <= 0)
        return hits;
    for (const auto &entry : entries)
    {
        const QList<QPair<QString, QString>> fields{{"Title", entry.title},
                                                    {"Manuscript", entry.prose},
                                                    {"Synopsis", entry.synopsis},
                                                    {"Notes", entry.notes}};
        for (const auto &field : fields)
        {
            const auto offset = field.second.indexOf(needle, 0, Qt::CaseInsensitive);
            if (offset < 0)
                continue;
            const auto excerpt = excerptAround(field.second, offset);
            hits << SearchHit{entry.id, entry.title, field.first, excerpt};
            break;
        }
        if (hits.size() >= limit)
            break;
    }
    return hits;
}
} // namespace folimere
