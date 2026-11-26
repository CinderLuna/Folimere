// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/MainWindow.h"
#include "desktop/WriterPane.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTreeWidget>

namespace folimere
{
void MainWindow::setupKeyboardActions(QMenu *view)
{
    auto *navigation = view->addMenu("Keyboard navigation");
    const auto command = [this, navigation](const QString &label, const QString &id,
                                            const QKeySequence &shortcut, const auto &run)
    {
        auto *action = navigation->addAction(label, this, run);
        action->setObjectName(id);
        action->setShortcut(shortcut);
        action->setAutoRepeat(false);
        action->setToolTip(label + " (" + shortcut.toString(QKeySequence::NativeText) + ")");
        addAction(action);
        return action;
    };
    command("Focus manuscript navigator", "focusNavigator", QKeySequence("Ctrl+Shift+L"),
            [this]
            {
                setView(0);
                tree_->setFocus();
            });
    command("Focus writing", "focusWriting", QKeySequence("Ctrl+Shift+E"),
            [this]
            {
                setView(0);
                if (activeEditor())
                {
                    activeEditor()->moveCursor(QTextCursor::End);
                    activeEditor()->setFocus();
                    activeEditor()->ensureCursorVisible();
                }
            });
    command("Focus scene inspector", "focusInspector", QKeySequence("Ctrl+Shift+I"),
            [this]
            {
                setView(0);
                setInspectorVisible(true);
                inspectorTabs_->setCurrentIndex(0);
                for (auto *parent = title_->parentWidget(); parent; parent = parent->parentWidget())
                    if (auto *scroll = qobject_cast<QScrollArea *>(parent))
                        scroll->verticalScrollBar()->setValue(0);
                title_->setFocus();
                title_->selectAll();
            });
    command("Choose reading path", "focusReadingPath", QKeySequence("Ctrl+Shift+R"),
            [this]
            {
                setView(0);
                pathChoice_->setFocus();
                pathChoice_->showPopup();
            });
    command("Focus other editor pane", "focusOtherPane", QKeySequence("Ctrl+Shift+P"),
            [this]
            {
                setView(0);
                auto *other = activeWriter_ == leftWriter_ ? rightWriter_ : leftWriter_;
                if (rightWriter_->isHidden())
                    toggleSplit();
                if (other->currentEditor())
                    other->currentEditor()->setFocus();
            });
    command("Next document tab", "nextDocument", QKeySequence("Ctrl+Tab"),
            [this]
            {
                QTabWidget *tabs = activeWriter_;
                if (tabs->count())
                    tabs->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count());
            });
    command("Previous document tab", "previousDocument", QKeySequence("Ctrl+Shift+Tab"),
            [this]
            {
                QTabWidget *tabs = activeWriter_;
                if (tabs->count())
                    tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() - 1) % tabs->count());
            });
    command("Close current document tab", "closeDocument", QKeySequence("Ctrl+W"),
            [this]
            {
                if (pages_->currentIndex() != 0 || !activeWriter_->currentWidget() ||
                    QApplication::activeModalWidget())
                    return;
                activeWriter_->closeTab(activeWriter_->currentIndex());
                normalizeWriterPanes();
                if (auto *editor = activeEditor())
                    editor->setFocus();
                else if (!activeWriter_->currentWidget())
                    tree_->setFocus();
            });
    auto *docking = view->addMenu("Dock active document");
    for (const auto &entry : {qMakePair(QString("Split left"), WriterPane::SplitLeft),
                              qMakePair(QString("Split right"), WriterPane::SplitRight),
                              qMakePair(QString("Split above"), WriterPane::SplitAbove),
                              qMakePair(QString("Split below"), WriterPane::SplitBelow),
                              qMakePair(QString("Move to other pane"), WriterPane::IntoPane)})
    {
        auto *action = docking->addAction(
            entry.first, this,
            [this, position = entry.second]
            {
                if (pages_->currentIndex() != 0 || !activeWriter_->currentWidget())
                    return;
                auto *target = activeWriter_ == leftWriter_ ? rightWriter_ : leftWriter_;
                if (position == WriterPane::IntoPane && target->isHidden())
                    return;
                dockDocumentTab(activeWriter_, activeWriter_->currentWidget(), target, position);
                if (activeEditor())
                    activeEditor()->setFocus();
            });
        action->setObjectName(QString("dockDocument%1").arg(int(entry.second)));
        connect(docking, &QMenu::aboutToShow, action,
                [this, action, position = entry.second]
                {
                    action->setEnabled(pages_->currentIndex() == 0 && activeWriter_->currentWidget() &&
                                       (position != WriterPane::IntoPane || !rightWriter_->isHidden()));
                });
    }
    for (int i = 0; i < 4; ++i)
        command(QStringList{"Show Write", "Show Outline", "Show Paths", "Show Characters"}[i],
                QString("showWorkspace%1").arg(i), QKeySequence(QString("Ctrl+%1").arg(i + 1)),
                [this, i]
                {
                    if (i == 3)
                        setLibrarySection(1);
                    else
                        setView(i);
                });
    connect(qApp, &QApplication::focusChanged, this,
            [this](QWidget *, QWidget *now)
            {
                if (now && now->window() == this)
                {
                    for (auto *parent = now; parent; parent = parent->parentWidget())
                        if (auto *pane = qobject_cast<WriterPane *>(parent))
                        {
                            activeWriter_ = pane;
                            break;
                        }
                    updateFormattingActions();
                }
            });
}
} // namespace folimere
