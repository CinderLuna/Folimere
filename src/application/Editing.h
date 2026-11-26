// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_APPLICATION_EDITING_H
#define FOLIMERE_APPLICATION_EDITING_H
#include "story/Project.h"
#include <QTextDocument>
namespace folimere
{
struct TextMatch
{
    int start, end;
};
QVector<TextMatch> findMatches(QTextDocument &document, const QString &needle,
                               QTextDocument::FindFlags flags = {});
QStringList importSections(const QString &text, bool split);
QVector<QUuid> importPlainText(Project &project, QUuid path, QUuid after, const QString &title,
                               const QString &text, bool split, QString &error);
} // namespace folimere

#endif // FOLIMERE_APPLICATION_EDITING_H
