// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/MainWindow.h"
#include "application/Manuscript.h"
#include "desktop/EditorZoom.h"
#include "desktop/FormattingToolbar.h"
#include "desktop/ManuscriptEditor.h"
#include "desktop/PathsView.h"
#include "desktop/ProofingController.h"
#include "desktop/Theme.h"
#include "desktop/TutorialCoach.h"
#include "desktop/UiIcons.h"
#include "desktop/WindowHeader.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextEdit>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QWindow>
#include <functional>
#include <utility>

namespace
{
int words(const QTextDocument *doc)
{
    return doc->toPlainText().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts).size();
}
} // namespace
namespace folimere
{
void MainWindow::setupMenus()
{
    auto *file = appMenu_->addMenu("&File");
    file->addAction("&New project", QKeySequence::New, this, &MainWindow::newProject)
        ->setObjectName("newProject");
    file->addAction("&Open…", QKeySequence::Open, this,
                    [this]
                    {
                        const auto path = QFileDialog::getOpenFileName(
                            this, "Open project", {}, "Folimere (*.folimere);;All files (*)");
                        if (!path.isEmpty())
                            openPath(path);
                    });
    file->addAction("Open sample project", this,
                    [this]
                    {
                        if (mayDiscard())
                            loadProject(Project::sample());
                    });
    file->addAction("&Save", QKeySequence::Save, this, [this] { save(); })->setObjectName("saveProject");
    file->addAction("Save &As…", QKeySequence::SaveAs, this, [this] { save(true); })
        ->setObjectName("saveProjectAs");
    file->addAction("Open recovery copy…", this, &MainWindow::recover);
    file->addAction("Recover unsaved edits…", this, &MainWindow::reviewUnsavedRecovery)
        ->setObjectName("recoverUnsaved");
    file->addAction("Import plain text…", this, &MainWindow::importText)->setObjectName("importText");
    file->addSeparator();
    file->addAction("Export selected path…", this, &MainWindow::exportPath)->setObjectName("exportPath");
    file->addSeparator();
    file->addAction("E&xit", QKeySequence::Quit, this, &QWidget::close);
    auto *edit = appMenu_->addMenu("&Edit");
    edit->addAction(undoAction_);
    edit->addAction(redoAction_);
    edit->addAction("&Find…", QKeySequence::Find, this, &MainWindow::findText);
    edit->addAction("Replace…", QKeySequence("Ctrl+H"), this, &MainWindow::replaceText)
        ->setObjectName("replaceText");
    edit->addAction(boldAction_);
    edit->addAction(italicAction_);
    proofing_->addMenu(edit);
    connect(edit, &QMenu::aboutToShow, this, &MainWindow::updateFormattingActions);
    auto *view = appMenu_->addMenu("&View");
    fullScreenAction_ = view->addAction("Full screen");
    fullScreenAction_->setObjectName("fullScreenAction");
    fullScreenAction_->setCheckable(true);
    fullScreenAction_->setShortcut(QKeySequence(Qt::Key_F11));
    fullScreenAction_->setAutoRepeat(false);
    connect(fullScreenAction_, &QAction::triggered, this, &MainWindow::toggleFullScreen);
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escape, &QShortcut::activated, this,
            [this]
            {
                if (isFullScreen() && !QApplication::activePopupWidget() &&
                    !(searchCompleter_ && searchCompleter_->popup()->isVisible()))
                    toggleFullScreen();
            });
    view->addAction("Write", this, [this] { setView(0); });
    view->addAction("Outline", this, [this] { setView(1); });
    view->addAction("Paths", this, [this] { setView(2); });
    view->addAction("Characters", this, [this] { setLibrarySection(1); });
    view->addAction("Read chapter…", this, &MainWindow::readChapter)->setObjectName("readChapter");
    view->addAction("Read manuscript…", this, &MainWindow::readManuscript)->setObjectName("readManuscript");
    view->addAction("Toggle split editor", QKeySequence("Ctrl+\\"), this, &MainWindow::toggleSplit)
        ->setObjectName("toggleSplitEditor");
    view->addAction("Toggle inspector", this, [this] { setInspectorVisible(!inspectorExpanded_, true); });
    setupEditorZoom(view);
    setupKeyboardActions(view);
    setupAppearanceMenus(view);
    auto *project = appMenu_->addMenu("&Project");
    project->addAction("Rename project…", this, &MainWindow::renameProject);
    project->addAction("Add chapter…", this, &MainWindow::addChapter)->setObjectName("addChapter");
    project->addAction("Rename chapter…", this, &MainWindow::renameChapter);
    project->addAction("Manage chapters…", this, &MainWindow::manageChapters)
        ->setObjectName("manageChapters");
    project->addAction("Add character", this, &MainWindow::addCharacter)->setObjectName("addCharacterAction");
    auto *scene = appMenu_->addMenu("&Scene");
    scene->addAction("Add scene…", QKeySequence("Ctrl+Shift+N"), this, &MainWindow::addScene)
        ->setObjectName("addScene");
    scene->addAction("Duplicate scene", this, &MainWindow::duplicateScene)->setObjectName("duplicateScene");
    scene->addAction("Delete scene…", this, &MainWindow::deleteScene)->setObjectName("deleteScene");
    scene->addAction("Remove from selected path…", this, &MainWindow::removeFromPath)
        ->setObjectName("removeFromPath");
    scene->addAction("Add existing scene to path…", this, &MainWindow::includeScene);
    scene->addAction("Move up", QKeySequence("Alt+Up"), this, [this] { moveScene(-1); });
    scene->addAction("Move down", QKeySequence("Alt+Down"), this, [this] { moveScene(1); });
    scene->addAction("Create alternate path…", this, &MainWindow::alternatePath)
        ->setObjectName("alternatePath");
    scene->addAction("Rename reading path…", this, &MainWindow::renamePath);
    for (auto *action : scene->actions())
        if (action->text() == "Move up" || action->text() == "Move down")
        {
            action->setObjectName(action->text() == "Move up" ? "moveSceneUp" : "moveSceneDown");
            action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
            tree_->addAction(action);
            outline_->addAction(action);
        }
    connect(scene, &QMenu::aboutToShow, this, &MainWindow::updateCommandAvailability);
    auto *help = appMenu_->addMenu("&Help");
    setupHelp(help);
    for (auto *action : appMenu_->findChildren<QAction *>())
        action->setAutoRepeat(false);
}

QTextDocument *MainWindow::document(QUuid id)
{
    if (documents_.contains(id))
        return documents_[id];
    const auto *s = project_.scene(id);
    if (!s)
        return nullptr;
    auto *doc = new QTextDocument(this);
    doc->setDefaultFont(QFont("Georgia", 14));
    doc->setDocumentMargin(28);
    doc->setDefaultStyleSheet("p { margin-top:0; margin-bottom:20px; line-height:145%; }");
    doc->setHtml(s->html);
    doc->setModified(false);
    applyEditorZoom(doc, editorZoom_, logicalDpiX(), logicalDpiY());
    documents_[id] = doc;
    proofing_->attachDocument(id, doc);
    wordCounts_[id] = words(doc);
    connect(doc, &QTextDocument::contentsChanged, this,
            [this, id]
            {
                if (loading_)
                    return;
                // Keep the active document authoritative; serialize only on save or structural duplication.
                wordCounts_.remove(id);
                searchTextCache_.remove(id);
                counts_.start();
                changed();
            });
    return doc;
}
void MainWindow::syncDocuments()
{
    for (auto it = documents_.cbegin(); it != documents_.cend(); ++it)
        if (auto *s = project_.scene(it.key()))
            s->html = it.value()->toHtml();
}
void MainWindow::updateWritingWidths()
{
    if (inspectorAnimation_ && inspectorAnimation_->state() == QAbstractAnimation::Running)
        return;
    for (auto *document : documents_)
        applyEditorZoom(document, editorZoom_, logicalDpiX(), logicalDpiY());
    for (auto *pane : {leftWriter_, rightWriter_})
        for (int i = 0; i < pane->count(); ++i)
            if (auto *editor = qobject_cast<ManuscriptEditor *>(pane->editorAt(i)))
                editor->setViewZoom(editorZoom_);
    // QTextDocument has one layout shared by all its views. Give every view of a
    // document the same explicit width so hidden editors cannot overwrite it.
    QHash<QTextDocument *, int> widths;
    for (auto *pane : {leftWriter_, rightWriter_})
        if (pane->isVisible())
            if (auto *editor = pane->currentEditor())
            {
                const int width = qMax(80, editor->viewport()->width());
                auto *doc = editor->document();
                widths[doc] = widths.contains(doc) ? qMin(widths[doc], width) : width;
            }
    for (auto *pane : {leftWriter_, rightWriter_})
        for (int i = 0; i < pane->count(); ++i)
        {
            auto *editor = pane->editorAt(i);
            if (editor && widths.contains(editor->document()))
            {
                const int width = widths.value(editor->document());
                if (editor->lineWrapColumnOrWidth() != width)
                    editor->setLineWrapColumnOrWidth(width);
            }
        }
}
QTextEdit *MainWindow::activeEditor() const
{
    return activeWriter_ ? activeWriter_->currentEditor() : nullptr;
}
void MainWindow::loadProject(Project project)
{
    QString error;
    if (!project.validate(error))
    {
        QMessageBox::warning(this, "Invalid project", error);
        return;
    }
    storeWorkspace();
    clearRecovery();
    tutorialActive_ = false;
    delete tutorialCoach_;
    tutorialCoach_ = nullptr;
    if (tutorialDock_)
    {
        delete tutorialDock_;
        tutorialDock_ = nullptr;
    }
    lastSaveError_.clear();
    if (saveDetailsButton_)
        saveDetailsButton_->hide();
    loading_ = true;
    while (characterTabs_->count())
    {
        auto *page = characterTabs_->widget(0);
        characterTabs_->removeTab(0);
        delete page;
    }
    characterTabs_->hide();
    characterEmpty_->show();
    characterFilter_->clear();
    navigatorPages_->setCurrentIndex(0);
    formatting_->show();
    inspectorShell_->show();
    searchTimer_.stop();
    search_->clear();
    searchTimer_.stop();
    if (searchCompleter_)
    {
        searchCompleter_->popup()->hide();
        searchModel_->clear();
    }
    searchTextCache_.clear();
    autosave_.stop();
    counts_.stop();
    for (auto *pane : {leftWriter_, rightWriter_})
        while (pane->count())
        {
            pane->closeTab(0);
        }
    qDeleteAll(documents_);
    documents_.clear();
    wordCounts_.clear();
    collapsedChapters_.clear();
    tree_->setProperty("navigationProject", QVariant());
    lock_.reset();
    project_ = std::move(project);
    proofing_->reset();
    filePath_.clear();
    fileDigest_.clear();
    legacy_ = false;
    dirty_ = false;
    pathId_ = project_.paths.first().id;
    selected_ =
        project_.paths.first().scenes.isEmpty() ? QUuid{} : project_.paths.first().scenes.first().scene;
    rightWriter_->hide();
    activeWriter_ = leftWriter_;
    loading_ = false;
    setView(0);
    rebuildNavigation();
    updateInspector();
    refreshViews();
    updateCounts();
    if (!selected_.isNull())
        selectScene(selected_, true);
    status_->setText("Unsaved project — choose Save to enable autosave");
    saveActionButton_->setText("Save project…");
    saveActionButton_->show();
}
void MainWindow::changed()
{
    if (loading_)
        return;
    dirty_ = true;
    recoveryCurrent_ = false;
    recoveryTimer_.start();
    status_->setText(legacy_               ? "Legacy scene imported — Save As to create a project"
                     : filePath_.isEmpty() ? "Unsaved project — choose Save to enable autosave"
                                           : "Unsaved changes");
    if (!lastSaveError_.isEmpty())
        status_->setText("Save failed — writing remains in memory. Use Save As or retry Save.");
    if (!filePath_.isEmpty() && !legacy_)
        autosave_.start();
}
void MainWindow::rebuildNavigation()
{
    const QSignalBlocker treeBlock(tree_), pathBlock(pathChoice_), outBlock(outline_);
    if (tree_->property("navigationProject").toUuid() == project_.id)
    {
        QSet<QUuid> collapsed;
        for (int index = 0; index < tree_->topLevelItemCount(); ++index)
        {
            auto *chapter = tree_->topLevelItem(index);
            if (!chapter->isExpanded())
                collapsed.insert(chapter->data(0, Qt::UserRole + 1).toUuid());
        }
        collapsedChapters_[tree_->property("navigationPath").toUuid()] = collapsed;
    }
    tree_->setProperty("navigationProject", project_.id);
    tree_->setProperty("navigationPath", pathId_);
    updateProjectTitle();
    pathChoice_->clear();
    for (const auto &p : std::as_const(project_.paths))
        pathChoice_->addItem(uiIcon("branch", ThemeManager::instance().colors().text), p.title, p.id);
    pathChoice_->setCurrentIndex(pathChoice_->findData(pathId_));
    tree_->clear();
    const auto *p = project_.path(pathId_);
    if (!p)
        return;
    // Preserve the order of chapter groups in the chosen path; include empty chapters last.
    QVector<QUuid> chapterOrder;
    for (const auto &o : p->scenes)
        if (!chapterOrder.contains(o.chapter))
            chapterOrder << o.chapter;
    for (int index = 0; index < project_.chapters.size(); ++index)
    {
        const auto id = project_.chapters.at(index).id;
        if (chapterOrder.contains(id))
            continue;
        int insert = chapterOrder.size();
        for (int next = index + 1; next < project_.chapters.size(); ++next)
            if (chapterOrder.contains(project_.chapters.at(next).id))
            {
                insert = chapterOrder.indexOf(project_.chapters[next].id);
                break;
            }
        chapterOrder.insert(insert, id);
    }
    for (const auto &chapter : chapterOrder)
    {
        auto *parent = new QTreeWidgetItem(tree_, {project_.chapterTitle(chapter)});
        parent->setData(0, Qt::UserRole + 1, chapter);
        auto chapterFont = tree_->font();
        chapterFont.setWeight(QFont::DemiBold);
        parent->setFont(0, chapterFont);
        parent->setSizeHint(0, QSize(0, qMax(38, QFontMetrics(chapterFont).height() + 18)));
        parent->setToolTip(0, project_.chapterTitle(chapter));
        parent->setExpanded(!collapsedChapters_.value(pathId_).contains(chapter));
        for (const auto &o : p->scenes)
            if (o.chapter == chapter)
            {
                auto *item = new QTreeWidgetItem(parent, {project_.scene(o.scene)->title});
                item->setData(0, Qt::UserRole, o.scene);
                item->setSizeHint(0, QSize(0, qMax(34, tree_->fontMetrics().height() + 14)));
                item->setToolTip(0, item->text(0));
                if (o.scene == selected_)
                    tree_->setCurrentItem(item);
            }
    }
    updateCommandAvailability();
}
void MainWindow::updateProjectTitle()
{
    // Saving a default-titled project names its file, not its story metadata.
    // Use that filename as the display fallback without rewriting the project.
    const bool useFilename = !filePath_.isEmpty() && !legacy_ && project_.title == "Untitled novel";
    const auto name = useFilename ? QFileInfo(filePath_).completeBaseName() : project_.title;
    projectTitle_->setText(name);
    projectTitle_->setToolTip(filePath_.isEmpty() ? name : name + "\n" + filePath_);
    projectTitle_->setAccessibleName("Project: " + name);
    setWindowTitle("Folimere — " + name);
}
void MainWindow::selectScene(QUuid id, bool open)
{
    if (loading_ || !project_.scene(id))
        return;
    selected_ = id;
    QPointer<QWidget> navigatorFocus;
    if (QApplication::focusWidget() == tree_ || QApplication::focusWidget() == outline_)
        navigatorFocus = QApplication::focusWidget();
    if (open)
    {
        loading_ = true;
        activeWriter_->openScene(id, project_.scene(id)->title, document(id));
        loading_ = false;
    }
    updateInspector();
    updateFormattingActions();
    if (pages_->currentIndex() == 2)
        graph_->highlightScene(id);
    updateCounts();
    const QSignalBlocker block(tree_);
    for (QTreeWidgetItemIterator it(tree_); *it; ++it)
        if ((*it)->data(0, Qt::UserRole).toUuid() == id)
        {
            tree_->setCurrentItem(*it);
            break;
        }
    if (open && navigatorFocus)
        navigatorFocus->setFocus();
}
void MainWindow::updateInspector()
{
    const bool previous = loading_;
    loading_ = true;
    refreshSceneCast();
    if (proofing_)
        proofing_->selectionChanged();
    const auto *s = project_.scene(selected_);
    // Proofing language/settings remain available for empty routes.
    inspector_->setEnabled(true);
    inspector_->findChild<QWidget *>("sceneDetails")->setEnabled(s);
    notes_->setEnabled(s);
    title_->setText(s ? s->title : QString());
    synopsis_->setPlainText(s ? s->synopsis : QString());
    notes_->setPlainText(s ? s->notes : QString());
    draftStatus_->setCurrentText(s ? s->status : "Draft");
    chapterChoice_->clear();
    for (const auto &c : std::as_const(project_.chapters))
        chapterChoice_->addItem(c.title, c.id);
    QUuid chapter;
    bool inPath = false;
    if (const auto *p = project_.path(pathId_))
        for (const auto &o : p->scenes)
            if (o.scene == selected_)
            {
                chapter = o.chapter;
                inPath = true;
            }
    chapterChoice_->setCurrentIndex(chapterChoice_->findData(chapter));
    chapterChoice_->setEnabled(inPath);
    for (auto *pane : {leftWriter_, rightWriter_})
        for (int i = 0; i < pane->count(); ++i)
        {
            const auto sceneId = pane->widget(i)->property("sceneId").toUuid();
            const auto *scene = project_.scene(sceneId);
            if (!scene)
                continue;
            QString crumb = "Reference scene · not in selected path";
            if (const auto *path = project_.path(pathId_))
                for (const auto &o : path->scenes)
                    if (o.scene == sceneId)
                        crumb = project_.chapterTitle(o.chapter);
            pane->updateSceneDetails(sceneId, scene->title, crumb);
        }

    int position = 0, chapterSize = 0;
    if (const auto *path = project_.path(pathId_))
        for (const auto &occurrence : path->scenes)
            if (occurrence.chapter == chapter)
            {
                ++chapterSize;
                if (occurrence.scene == selected_)
                    position = chapterSize;
            }
    positionLabel_->setText(inPath ? QString("%1 of %2").arg(position).arg(chapterSize) : "Reference");
    const auto names = project_.memberships(selected_);
    membership_->setText(
        names.isEmpty()
            ? QString()
            : QString("Used in %1 path(s)\n%2%3")
                  .arg(names.size())
                  .arg(names.join("\n"),
                       names.size() > 1 ? "\n\nEdits appear in every path using this scene." : ""));
    loading_ = previous;
    updateCommandAvailability();
}
void MainWindow::updateCommandAvailability()
{
    const bool hasScene = project_.scene(selected_);
    int index = -1;
    const auto *path = project_.path(pathId_);
    if (path)
        for (int i = 0; i < path->scenes.size(); ++i)
            if (path->scenes[i].scene == selected_)
            {
                index = i;
                break;
            }
    const auto enable = [this](const char *name, bool enabled)
    {
        if (auto *action = findChild<QAction *>(name))
            action->setEnabled(enabled);
    };
    enable("deleteScene", hasScene);
    enable("duplicateScene", hasScene);
    enable("removeFromPath", index >= 0);
    enable("alternatePath", index >= 0);
    enable("moveSceneUp", index > 0 && path->scenes[index - 1].chapter == path->scenes[index].chapter);
    enable("moveSceneDown", index >= 0 && index + 1 < path->scenes.size() &&
                                path->scenes[index + 1].chapter == path->scenes[index].chapter);
}
void MainWindow::updateCounts()
{
    for (const auto &s : std::as_const(project_.scenes))
        if (!wordCounts_.contains(s.id))
        {
            if (documents_.contains(s.id))
                wordCounts_[s.id] = words(documents_[s.id]);
            else
            {
                QTextDocument doc;
                doc.setHtml(s.html);
                wordCounts_[s.id] = words(&doc);
            }
        }
    int total = 0;
    const auto *p = project_.path(pathId_);
    if (p)
        for (const auto &o : p->scenes)
            total += wordCounts_.value(o.scene);
    sceneWordCount_->setText(QString::number(wordCounts_.value(selected_)) + " words");
    countLabel_->setText(QString("%1 scene words  |  %2 path words  |  %3")
                             .arg(wordCounts_.value(selected_))
                             .arg(total)
                             .arg(p ? p->title : QString()));
}
void MainWindow::refreshViews()
{
    refreshCharacters();
    if (pages_->currentIndex() == 1)
    {
        updateCounts();
        const QSignalBlocker block(outline_);
        outline_->clear();
        const auto *p = project_.path(pathId_);
        if (!p)
            return;
        QTreeWidgetItem *parent = nullptr;
        QUuid previous;
        for (const auto &o : p->scenes)
        {
            if (o.chapter != previous)
            {
                parent = new QTreeWidgetItem(outline_, {project_.chapterTitle(o.chapter)});
                parent->setExpanded(true);
                previous = o.chapter;
            }
            const auto *s = project_.scene(o.scene);
            auto *item = new QTreeWidgetItem(
                parent, {s->title, s->synopsis, s->status, QString::number(wordCounts_.value(s->id))});
            item->setData(0, Qt::UserRole, s->id);
            item->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
            if (s->id == selected_)
                outline_->setCurrentItem(item);
        }
    }
    if (pages_->currentIndex() == 2)
        graph_->rebuild(project_, pathId_, selected_);
}
void MainWindow::setView(int index)
{
    if (index == 3)
    {
        setLibrarySection(1);
        return;
    }
    index = qBound(0, index, 2);
    manuscriptMode_ = index;
    navigatorPages_->setCurrentIndex(0);
    formatting_->show();
    inspectorShell_->show();
    pages_->setCurrentIndex(index);
    if (index == 0 && activeWriter_->currentWidget() == characterWorkspace_ && !selected_.isNull())
        selectScene(selected_, true);
    updateFormattingActions();
    {
        const QSignalBlocker block(views_);
        views_->setCurrentIndex(index);
    }
    refreshViews();
    if (index == 2)
        QTimer::singleShot(0, graph_, &PathsView::fit);
}
void MainWindow::updateFormattingActions()
{
    formatting_->setEditor(pages_->currentIndex() == 0 ? activeEditor() : nullptr);
    for (const auto &name : {"nextDocument", "previousDocument"})
        if (auto *action = findChild<QAction *>(name))
            action->setEnabled(pages_->currentIndex() == 0);
    if (auto *close = findChild<QAction *>("closeDocument"))
        close->setEnabled(pages_->currentIndex() == 0 && activeWriter_->currentWidget());
    auto *focus = QApplication::focusWidget();
    if (focus && focus->window() == this)
    {
        if (auto *line = qobject_cast<QLineEdit *>(focus))
        {
            undoAction_->setEnabled(line->isUndoAvailable());
            redoAction_->setEnabled(line->isRedoAvailable());
        }
        else if (auto *plain = qobject_cast<QPlainTextEdit *>(focus))
        {
            undoAction_->setEnabled(plain->document()->isUndoAvailable());
            redoAction_->setEnabled(plain->document()->isRedoAvailable());
        }
    }
}
void MainWindow::setInspectorVisible(bool visible, bool animated)
{
    const bool running = inspectorAnimation_ && inspectorAnimation_->state() == QAbstractAnimation::Running;
    if (visible == inspectorExpanded_ && (!running || animated))
        return;
    auto sizes = workspaceSplit_->sizes();
    if (!visible && inspectorExpanded_ && !running)
        inspectorWidth_ = qMax(263, sizes.value(2));
    inspectorExpanded_ = visible;
    if (inspectorAnimation_)
        inspectorAnimation_->stop();
    auto *handle = workspaceSplit_->handle(2);
    handle->setEnabled(false);
    handle->setCursor(Qt::ArrowCursor);
    inspectorCollapse_->setIcon(
        uiIcon(visible ? "chevron_right" : "chevron_left", ThemeManager::instance().colors().accent));
    inspectorCollapse_->setAccessibleName(visible ? "Collapse inspector" : "Expand inspector");
    inspectorCollapse_->setToolTip(inspectorCollapse_->accessibleName());
    formatting_->setInspectorExpanded(visible);
    if (visible)
        inspectorTabs_->setCurrentIndex(0);
    const int target = visible ? inspectorWidth_ : 18;
    const auto resizePanel = [this](int width)
    {
        auto sizes = workspaceSplit_->sizes();
        const int available = sizes.value(1) + sizes.value(2);
        inspectorShell_->setFixedWidth(width);
        sizes[1] = qMax(0, available - width);
        sizes[2] = width;
        workspaceSplit_->setSizes(sizes);
    };
    const auto finish = [this]
    {
        inspector_->setVisible(inspectorExpanded_);
        inspectorShell_->setMinimumWidth(inspectorExpanded_ ? 263 : 18);
        inspectorShell_->setMaximumWidth(inspectorExpanded_ ? QWIDGETSIZE_MAX : 18);
        auto *handle = workspaceSplit_->handle(2);
        handle->setEnabled(inspectorExpanded_);
        handle->setCursor(inspectorExpanded_ ? Qt::SplitHCursor : Qt::ArrowCursor);
        layoutTimer_.start();
    };
    if (animated && isVisible() && !loading_)
    {
        if (inspectorAnimation_)
            delete inspectorAnimation_;
        inspectorAnimation_ = new QVariantAnimation(this);
        inspectorAnimation_->setObjectName("inspectorWidthAnimation");
        inspectorAnimation_->setDuration(180);
        inspectorAnimation_->setEasingCurve(QEasingCurve::InOutCubic);
        inspectorAnimation_->setStartValue(sizes.value(2));
        inspectorAnimation_->setEndValue(target);
        // Keep the contents visible and clipped by the shrinking shell.
        inspector_->show();
        connect(inspectorAnimation_, &QVariantAnimation::valueChanged, this,
                [resizePanel](const QVariant &value) { resizePanel(value.toInt()); });
        connect(inspectorAnimation_, &QVariantAnimation::finished, this, finish);
        inspectorAnimation_->start();
    }
    else
    {
        inspector_->setVisible(visible);
        resizePanel(target);
        finish();
    }
}
void MainWindow::toggleFullScreen()
{
    QPointer<QWidget> previousFocus = QApplication::focusWidget();
    const bool restoreActivation = extendedHeader_ && isActiveWindow();
    if (isFullScreen())
    {
        if (extendedHeader_)
        {
            // A flag change alone leaves Qt 6.9.3's caption helper alive.
            // Recreate the native surface so fullscreen has no helper HWND.
            hide();
            destroy();
            setWindowFlags(windowedFlags_);
            setGeometry(windowedGeometry_);
        }
        restoreMaximized_ ? showMaximized() : showNormal();
        if (!restoreMaximized_ && windowedGeometry_.isValid())
            setGeometry(windowedGeometry_);
    }
    else
    {
        restoreMaximized_ = isMaximized();
        windowedFlags_ = windowFlags();
        windowedGeometry_ = isMaximized() ? normalGeometry() : geometry();
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        // Qt 6.9 implements expanded Windows captions with an auxiliary native
        // window. Use the standard fullscreen frame so no caption overlay remains.
        if (extendedHeader_)
        {
            hide();
            destroy();
            setWindowFlags((windowedFlags_ & ~Qt::ExpandedClientAreaHint & ~Qt::NoTitleBarBackgroundHint) |
                           Qt::FramelessWindowHint);
        }
#endif
        showFullScreen();
    }
    // Native surface recreation must restore activation as well as geometry;
    // otherwise the next physical key can go to the previously active HWND.
    if (restoreActivation)
    {
        activateWindow();
        if (windowHandle())
            windowHandle()->requestActivate();
        if (previousFocus && previousFocus->window() == this)
            previousFocus->setFocus();
        QTimer::singleShot(0, this,
                           [this, previousFocus]
                           {
                               if (!isVisible() || QApplication::activeModalWidget() ||
                                   (QApplication::activeWindow() && QApplication::activeWindow() != this))
                                   return;
                               activateWindow();
                               auto *focus = QApplication::focusWidget();
                               if ((!focus || focus == this) && previousFocus &&
                                   previousFocus->window() == this)
                                   previousFocus->setFocus();
                           });
    }
}
bool MainWindow::eventFilter(QObject *object, QEvent *event)
{
    // Reserve F11 before child controls/popup shortcut handling consumes it.
    // Keep the action's shortcut for menu presentation; accepting Override
    // prevents Qt from dispatching that same physical key a second time.
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress &&
        event->type() != QEvent::KeyRelease)
        return QMainWindow::eventFilter(object, event);
    auto *widget = qobject_cast<QWidget *>(object);
    auto *completion = searchCompleter_ ? searchCompleter_->popup() : nullptr;
    const auto belongsToWindow = [this](const QObject *object)
    {
        for (auto *owner = object; owner; owner = owner->parent())
            if (owner == this)
                return true;
        return false;
    };
    const bool ownSurface =
        widget && (widget->window() == this ||
                   (widget->window()->windowType() == Qt::Popup && belongsToWindow(widget)) ||
                   (completion && (widget == completion || completion->isAncestorOf(widget))));
    if (ownSurface && !QApplication::activeModalWidget())
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (event->type() == QEvent::ShortcutOverride && widget->window() == this)
        {
            const bool textInput = qobject_cast<QLineEdit *>(widget) ||
                                   qobject_cast<QPlainTextEdit *>(widget) ||
                                   qobject_cast<QTextEdit *>(widget);
            const bool manuscript = qobject_cast<QTextEdit *>(widget) &&
                                    (leftWriter_->isAncestorOf(widget) || rightWriter_->isAncestorOf(widget));
            if (textInput &&
                (key->matches(QKeySequence::Undo) || key->matches(QKeySequence::Redo) ||
                 (!manuscript && (key->matches(QKeySequence::Bold) || key->matches(QKeySequence::Italic) ||
                                  key->matches(QKeySequence::Underline)))))
            {
                key->accept();
                return true; // Let the focused text control process the ensuing key press.
            }
        }
        if (key->key() == Qt::Key_F11 && key->modifiers() == Qt::NoModifier)
        {
            key->accept();
            if (event->type() == QEvent::KeyPress && !key->isAutoRepeat())
            {
                if (auto *popup = QApplication::activePopupWidget())
                    if (belongsToWindow(popup) || popup == completion)
                        popup->close();
                fullScreenAction_->trigger();
            }
            return true;
        }
    }
    return QMainWindow::eventFilter(object, event);
}
void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    syncWindowsChrome();
    if (header_)
        header_->updateCaptionSpace();
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    if (windowHandle())
    {
        disconnect(safeMarginsConnection_);
        disconnect(screenConnection_);
        safeMarginsConnection_ = connect(windowHandle(), &QWindow::safeAreaMarginsChanged, this,
                                         [this] { header_->updateCaptionSpace(); });
        screenConnection_ =
            connect(windowHandle(), &QWindow::screenChanged, this, [this] { header_->updateCaptionSpace(); });
    }
#endif
}
void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange)
    {
        if (fullScreenAction_)
        {
            const QSignalBlocker blocker(fullScreenAction_);
            fullScreenAction_->setChecked(isFullScreen());
        }
        if (header_)
            header_->updateCaptionSpace();
    }
}

} // namespace folimere
