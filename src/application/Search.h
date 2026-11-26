// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_APPLICATION_SEARCH_H
#define FOLIMERE_APPLICATION_SEARCH_H
#include "story/Character.h"
#include <QString>
#include <QUuid>
#include <QVector>
namespace folimere
{
struct SearchEntry
{
    QUuid id;
    QString title, prose, synopsis, notes;
};
struct SearchHit
{
    QUuid id;
    QString title, field, excerpt;
};
QVector<SearchHit> searchScenes(const QVector<SearchEntry> &entries, const QString &query, int limit = 50);
QVector<SearchHit> searchCharacters(const QVector<Character> &characters, const QString &query,
                                    int limit = 50);
} // namespace folimere

#endif // FOLIMERE_APPLICATION_SEARCH_H
