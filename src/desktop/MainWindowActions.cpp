// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Manuscript.h"
#include "desktop/MainWindow.h"
#include "desktop/PathsView.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTextDocument>
#include <QTextEdit>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <functional>
#include <limits>
#include <utility>

namespace folimere
{
void MainWindow::addScene()
{
    bool ok = false;
    const auto name = requestTitle(this, "Add scene", "Scene title", "Untitled scene", &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    QUuid chosenChapter;
    if (tree_->currentItem())
        chosenChapter = tree_->currentItem()->data(0, Qt::UserRole + 1).toUuid();
    QUuid anchor = selected_;
    if (!chosenChapter.isNull())
    {
        anchor = QUuid{};
        if (const auto *path = project_.path(pathId_))
            for (const auto &o : std::as_const(path->scenes))
                if (o.chapter == chosenChapter)
                    anchor = o.scene;
    }
    const auto id = project_.addScene(pathId_, anchor, name, chosenChapter);
    if (id.isNull())
        return;
    if (!chosenChapter.isNull())
        if (auto *path = project_.path(pathId_))
            for (auto &o : path->scenes)
                if (o.scene == id)
                    o.chapter = chosenChapter;
    changed();
    rebuildNavigation();
    selectScene(id, true);
    setView(0);
}
void MainWindow::addChapter()
{
    bool ok = false;
    qint64 next = project_.chapters.size() + 1;
    const QRegularExpression numbered("^Chapter\\s+(\\d+)$", QRegularExpression::CaseInsensitiveOption);
    for (const auto &chapter : std::as_const(project_.chapters))
    {
        const auto match = numbered.match(chapter.title.trimmed());
        bool valid = false;
        const auto number = match.captured(1).toLongLong(&valid);
        if (valid && number < std::numeric_limits<qint64>::max())
            next = qMax(next, number + 1);
    }
    const auto name =
        requestTitle(this, "Add chapter", "Chapter title", QString("Chapter %1").arg(next), &ok, 1.6);
    if (!ok || name.trimmed().isEmpty())
        return;
    Chapter chapter;
    chapter.title = name.trimmed();
    project_.chapters << chapter;
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
}
void MainWindow::renameProject()
{
    bool ok = false;
    const auto name = requestTitle(this, "Rename project", "Title", project_.title, &ok);
    if (ok && !name.trimmed().isEmpty())
    {
        project_.title = name.trimmed();
        changed();
        rebuildNavigation();
    }
}
void MainWindow::renameChapter()
{
    const auto chapterId = selectedChapter();
    if (chapterId.isNull())
        return;
    bool ok = false;
    const auto name = requestTitle(this, "Rename chapter", "Title", project_.chapterTitle(chapterId), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    for (auto &c : project_.chapters)
        if (c.id == chapterId)
            c.title = name.trimmed();
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
}
void MainWindow::duplicateScene()
{
    syncDocuments();
    const auto *s = project_.scene(selected_);
    if (!s)
        return;
    const Scene original = *s;
    const auto id = project_.addScene(pathId_, selected_, s->title + " (copy)");
    if (id.isNull())
        return;
    if (auto *copy = project_.scene(id))
    {
        *copy = original;
        copy->id = id;
        copy->title = original.title + " (copy)";
    }
    changed();
    rebuildNavigation();
    selectScene(id, true);
    setView(0);
}
void MainWindow::deleteScene()
{
    const auto *s = project_.scene(selected_);
    if (!s)
        return;
    QMessageBox confirmation(
        QMessageBox::Warning, "Delete scene",
        QString("Delete “%1” from %2 path(s)?\nThis removes its content from the project. Project trash is "
                "not implemented; save an independent copy first.")
            .arg(s->title)
            .arg(project_.memberships(s->id).size()),
        QMessageBox::Cancel | QMessageBox::Yes, this);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.setTextFormat(Qt::PlainText);
    confirmation.button(QMessageBox::Yes)->setText("Delete scene");
    if (confirmation.exec() != QMessageBox::Yes)
        return;
    const auto id = selected_;
    loading_ = true;
    leftWriter_->removeScene(id);
    rightWriter_->removeScene(id);
    loading_ = false;
    delete documents_.take(id);
    wordCounts_.remove(id);
    searchTextCache_.remove(id);
    project_.removeScene(id);
    normalizeWriterPanes();
    const auto *p = project_.path(pathId_);
    selected_ = p && !p->scenes.isEmpty() ? p->scenes.first().scene : QUuid{};
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
    updateCounts();
    if (!selected_.isNull())
        selectScene(selected_, true);
}
void MainWindow::moveScene(int delta)
{
    QString error;
    if (!project_.moveScene(pathId_, selected_, delta, error))
    {
        QMessageBox::information(this, "Cannot reorder scene", error);
        return;
    }
    changed();
    rebuildNavigation();
    refreshViews();
}
void MainWindow::removeFromPath()
{
    const auto *s = project_.scene(selected_);
    if (!s)
        return;
    QMessageBox confirmation(QMessageBox::Question, "Remove from path",
                             "Remove “" + s->title +
                                 "” from the selected reading path? Its writing and other paths are kept.",
                             QMessageBox::Yes | QMessageBox::Cancel, this);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.button(QMessageBox::Yes)->setText("Remove from path");
    confirmation.setTextFormat(Qt::PlainText);
    if (confirmation.exec() != QMessageBox::Yes)
        return;
    QString error;
    if (!project_.removeFromPath(pathId_, selected_, error))
    {
        QMessageBox::information(this, "Cannot remove scene", error);
        return;
    }
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
    updateCounts();
}
void MainWindow::includeScene()
{
    const auto *path = project_.path(pathId_);
    if (!path)
        return;
    QStringList labels;
    QVector<QUuid> ids;
    for (const auto &s : std::as_const(project_.scenes))
    {
        bool found = false;
        for (const auto &o : path->scenes)
            if (o.scene == s.id)
                found = true;
        if (!found)
        {
            labels << s.title + " · " + s.id.toString(QUuid::WithoutBraces).left(8);
            ids << s.id;
        }
    }
    if (labels.isEmpty())
    {
        QMessageBox::information(this, "Add existing scene", "All scenes are already in this reading path.");
        return;
    }
    bool ok = false;
    const auto label = QInputDialog::getItem(
        this, "Add existing scene", "Insert after the selected scene (or at the end)", labels, 0, false, &ok);
    if (!ok)
        return;
    QString error;
    const auto id = ids.value(labels.indexOf(label));
    if (!project_.includeScene(pathId_, selected_, id, error))
    {
        QMessageBox::information(this, "Cannot include scene", error);
        return;
    }
    changed();
    rebuildNavigation();
    selectScene(id, true);
    refreshViews();
    updateCounts();
}
void MainWindow::assignChapter()
{
    Project candidate = project_;
    auto *p = candidate.path(pathId_);
    if (!p)
        return;
    Occurrence occurrence;
    int found = -1;
    for (int i = 0; i < p->scenes.size(); ++i)
        if (p->scenes.at(i).scene == selected_)
        {
            found = i;
            occurrence = p->scenes.at(i);
            break;
        }
    if (found < 0)
        return;
    occurrence.chapter = chapterChoice_->currentData().toUuid();
    p->scenes.removeAt(found);
    int insert = p->scenes.size();
    for (int i = 0; i < p->scenes.size(); ++i)
        if (p->scenes.at(i).chapter == occurrence.chapter)
            insert = i + 1;
    p->scenes.insert(insert, occurrence);
    QString error;
    if (!candidate.validate(error))
    {
        QMessageBox::information(this, "Cannot change chapter", error);
        updateInspector();
        return;
    }
    project_ = candidate;
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
}
void MainWindow::alternatePath()
{
    const auto *s = project_.scene(selected_);
    if (!s)
        return;
    QDialog dialog(this);
    dialog.setWindowTitle("Create alternate path");
    auto *layout = new QVBoxLayout(&dialog);
    auto *info = new QLabel("Copy the selected reading route, insert a new scene after “" + s->title +
                            "”, then rejoin the next shared scene. Existing scenes stay shared.");
    info->setObjectName("alternatePathSummary");
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    layout->addWidget(info);
    auto *form = new QFormLayout;
    auto *name = new QLineEdit("Alternate route");
    auto *scene = new QLineEdit("Alternate scene");
    name->setAccessibleName("Path name (required)");
    scene->setAccessibleName("New scene title (required)");
    form->addRow("Path name", name);
    form->addRow("New scene", scene);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    auto *required = new QLabel("Both a path name and a new scene title are required.");
    required->setWordWrap(true);
    layout->addWidget(required);
    const auto validate = [name, scene, buttons]
    {
        buttons->button(QDialogButtonBox::Ok)
            ->setEnabled(!name->text().trimmed().isEmpty() && !scene->text().trimmed().isEmpty());
    };
    connect(name, &QLineEdit::textChanged, &dialog, validate);
    connect(scene, &QLineEdit::textChanged, &dialog, validate);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const auto id = project_.alternate(pathId_, selected_, name->text(), scene->text());
    if (id.isNull())
    {
        QMessageBox::information(this, "Cannot create route",
                                 "Choose a scene in the selected route and provide both names.");
        return;
    }
    pathId_ = id;
    changed();
    rebuildNavigation();
    updateInspector();
    setView(2);
}
void MainWindow::renamePath()
{
    auto *p = project_.path(pathId_);
    if (!p)
        return;
    bool ok = false;
    const auto name = requestTitle(this, "Rename path", "Name", p->title, &ok);
    if (ok && !name.trimmed().isEmpty())
    {
        p->title = name.trimmed();
        changed();
        rebuildNavigation();
        updateInspector();
        refreshViews();
        updateCounts();
    }
}
void MainWindow::toggleSplit()
{
    if (pages_->currentIndex() != 0)
        setView(0);
    if (rightWriter_->isHidden())
    {
        inspectorBeforeSplit_ = inspectorExpanded_;
        writingSplit_->setOrientation(Qt::Horizontal);
        writingSplit_->insertWidget(0, leftWriter_);
        rightWriter_->show();
        setInspectorVisible(false);
        writingSplit_->setSizes({500, 500});
        activeWriter_ = rightWriter_;
        if (!selected_.isNull())
            selectScene(selected_, true);
    }
    else
    {
        rightWriter_->hide();
        activeWriter_ = leftWriter_;
        if (inspectorBeforeSplit_)
            setInspectorVisible(true);
        if (!selected_.isNull())
            selectScene(selected_, true);
    }
    setView(0);
    layoutTimer_.start();
}

} // namespace folimere
