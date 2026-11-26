// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/MainWindow.h"
#include "desktop/WriterPane.h"
#include <QScopedValueRollback>
#include <QSplitter>
#include <QTextDocument>
#include <QTextEdit>

namespace folimere
{
void MainWindow::dockDocumentTab(WriterPane *source, QWidget *page, WriterPane *target, int position)
{
    if (!source || !page || source->window() != this || target->window() != this || source->indexOf(page) < 0)
        return;
    const auto id = page->property("sceneId").toUuid();
    const bool characters = page->property("viewId").toString() == "characters";
    if (!project_.scene(id) && !characters)
        return;
    if (characters && rightWriter_->isHidden() && source->count() == 1 && position != WriterPane::IntoPane)
        return;
    WriterPane *destination = target;
    {
        // Docking is UI state only. Keep view creation/activation from editing
        // project metadata, and retain the document's existing default font.
        QScopedValueRollback<bool> guard(loading_, true);
        if (position == WriterPane::IntoPane)
            destination->adoptTab(source, page);
        else
        {
            const bool newSplit = rightWriter_->isHidden();
            if (newSplit)
            {
                inspectorBeforeSplit_ = inspectorExpanded_;
                setInspectorVisible(false);
                rightWriter_->show();
                destination = rightWriter_;
            }
            else if (source->count() == 1)
                // With two occupied panes, keep a sole view in its pane and
                // reposition that pane instead of merging away the split.
                destination = source;
            else if (target == source)
                destination = source == leftWriter_ ? rightWriter_ : leftWriter_;
            const bool vertical = position == WriterPane::SplitAbove || position == WriterPane::SplitBelow;
            const bool leading = position == WriterPane::SplitLeft || position == WriterPane::SplitAbove;
            writingSplit_->setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);
            writingSplit_->insertWidget(leading ? 0 : 1, destination);
            if (newSplit && source->count() == 1)
            {
                // A sole tab opens a second view; it never leaves an empty pane.
                auto *editor = source->editorAt(source->indexOf(page));
                const auto *scene = project_.scene(id);
                if (!editor || !scene)
                    return;
                auto *doc = editor->document();
                const auto font = doc->defaultFont();
                destination->openScene(id, scene->title, doc);
                if (doc->defaultFont() != font)
                    doc->setDefaultFont(font);
            }
            else
                destination->adoptTab(source, page);
            writingSplit_->setSizes({500, 500});
        }
    }
    activeWriter_ = destination;
    selectScene(id);
    normalizeWriterPanes();
    layoutTimer_.start();
}
void MainWindow::normalizeWriterPanes()
{
    if (loading_)
        return;
    if (!rightWriter_->isHidden() && (!leftWriter_->count() || !rightWriter_->count()))
    {
        const auto current = rightWriter_->currentScene();
        {
            QScopedValueRollback<bool> guard(loading_, true);
            if (!leftWriter_->count())
            {
                while (rightWriter_->count())
                    leftWriter_->adoptTab(rightWriter_, rightWriter_->widget(0));
                for (int index = 0; index < leftWriter_->count(); ++index)
                    if (leftWriter_->widget(index)->property("sceneId").toUuid() == current)
                        leftWriter_->setCurrentIndex(index);
            }
            rightWriter_->hide();
            writingSplit_->setOrientation(Qt::Horizontal);
            writingSplit_->insertWidget(0, leftWriter_);
            activeWriter_ = leftWriter_;
        }
        if (inspectorBeforeSplit_)
            setInspectorVisible(true);
        if (!activeWriter_->currentScene().isNull())
            selectScene(activeWriter_->currentScene());
    }
    updateFormattingActions();
    layoutTimer_.start();
}
} // namespace folimere
