// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Manuscript.h"
#include <QTextDocument>

namespace folimere
{
QString renderManuscript(const Project &project, const QUuid &pathId, bool markdown)
{
    const auto *path = project.path(pathId);
    if (!path)
        return {};
    QString output = (markdown ? "# " : "") + project.title + "\n\n";
    QUuid chapter;
    for (const auto &occurrence : path->scenes)
    {
        if (chapter != occurrence.chapter)
        {
            chapter = occurrence.chapter;
            output += (markdown ? "## " : "") + project.chapterTitle(chapter) + "\n\n";
        }
        const auto *scene = project.scene(occurrence.scene);
        if (!scene)
            return {};
        output += (markdown ? "### " : "") + scene->title + "\n\n";
        QTextDocument document;
        document.setHtml(scene->html);
        output += (markdown ? document.toMarkdown() : document.toPlainText()) + "\n\n";
    }
    return output;
}
} // namespace folimere
