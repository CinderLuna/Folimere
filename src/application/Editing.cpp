// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Editing.h"
#include <QTextCursor>
namespace folimere
{
QVector<TextMatch> findMatches(QTextDocument &document, const QString &needle, QTextDocument::FindFlags flags)
{
    QVector<TextMatch> result;
    if (needle.isEmpty())
        return result;
    QTextCursor cursor(&document);
    if (flags.testFlag(QTextDocument::FindBackward))
        cursor.movePosition(QTextCursor::End);
    while (!(cursor = document.find(needle, cursor, flags)).isNull())
        result << TextMatch{cursor.selectionStart(), cursor.selectionEnd()};
    return result;
}
QStringList importSections(const QString &text, bool split)
{
    QString normalized = text;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');
    QStringList sections, lines;
    const auto append = [&]
    {
        const auto section = lines.join('\n');
        if (!section.trimmed().isEmpty())
            sections << section;
        lines.clear();
    };
    for (const auto &line : normalized.split('\n'))
    {
        if (split && line.trimmed() == "***")
            append();
        else
            lines << line;
    }
    append();
    return sections;
}
QVector<QUuid> importPlainText(Project &project, QUuid path, QUuid after, const QString &title,
                               const QString &text, bool split, QString &error)
{
    Project candidate = project;
    QVector<QUuid> ids;
    const auto sections = importSections(text, split);
    if (sections.isEmpty() || title.trimmed().isEmpty())
    {
        error = "Provide a title and nonempty text.";
        return {};
    }
    for (int i = 0; i < sections.size(); ++i)
    {
        const auto id = candidate.addScene(
            path, after, title.trimmed() + (sections.size() == 1 ? QString() : QString(" · %1").arg(i + 1)));
        if (id.isNull())
        {
            error = "The selected reading path is unavailable.";
            return {};
        }
        QTextDocument document;
        document.setPlainText(sections[i]);
        candidate.scene(id)->html = document.toHtml();
        ids << id;
        after = id;
    }
    if (!candidate.validate(error))
        return {};
    project = candidate;
    return ids;
}
} // namespace folimere
