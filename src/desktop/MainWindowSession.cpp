// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/CharacterEditor.h"
#include "desktop/MainWindow.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include "storage/RecoveryStore.h"
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QSettings>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace folimere
{
namespace
{
QString workspaceKey(QString path)
{
#if defined(Q_OS_WIN)
    path = path.toLower();
#endif
    return "workspace/" +
           QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex());
}
QJsonArray sizes(const QList<int> &values)
{
    QJsonArray result;
    for (const auto value : values)
        result << value;
    return result;
}
QList<int> sizes(const QJsonArray &values)
{
    QList<int> result;
    for (const auto &value : values)
        result << qBound(0, value.toInt(), 10000);
    return result;
}
} // namespace
void MainWindow::writeRecovery(bool includeClean)
{
    if (loading_ || (!dirty_ && !includeClean) || recoveryCurrent_)
        return;
    const QString prefix = !lastSaveError_.isEmpty() ? "Save failed; writing remains in memory — "
                           : dirty_                  ? "Unsaved changes — "
                                                     : "Project saved — ";
    if (recoveryPath_.isEmpty())
    {
        const auto directory = RecoveryStore::directory();
        if (!QDir().mkpath(directory))
        {
            status_->setText(prefix + "recovery folder could not be created.");
            return;
        }
        const auto path =
            QDir(directory).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + ".folimere");
        auto owner = std::make_unique<QLockFile>(path + ".active.lock");
        if (!owner->tryLock())
        {
            status_->setText(prefix + "recovery checkpoint could not be locked.");
            return;
        }
        recoveryPath_ = path;
        recoveryLock_ = std::move(owner);
    }
    syncDocuments();
    QString error;
    if (!RecoveryStore::save(recoveryPath_, project_, error))
        status_->setText(prefix + "recovery checkpoint failed: " + error);
    else
        recoveryCurrent_ = true;
}
void MainWindow::clearRecovery()
{
    recoveryTimer_.stop();
    if (!recoveryPath_.isEmpty())
    {
        bool removed = true;
        for (const auto &path : {recoveryPath_, recoveryPath_ + ".bak"})
            if (QFile::exists(path) && !QFile::remove(path))
                removed = false;
        if (!removed)
            status_->setText("A previous recovery checkpoint could not be removed.");
    }
    recoveryLock_.reset();
    recoveryPath_.clear();
    recoveryCurrent_ = false;
}
bool MainWindow::hasUnsavedRecovery()
{
    return !RecoveryStore::available(RecoveryStore::directory()).isEmpty();
}
bool MainWindow::reviewUnsavedRecovery()
{
    const auto entries = RecoveryStore::available(RecoveryStore::directory());
    QDialog dialog(this);
    dialog.setObjectName("unsavedRecoveryDialog");
    dialog.setWindowTitle("Recover unsaved edits");
    dialog.resize(650, 450);
    auto *layout = new QVBoxLayout(&dialog);
    auto *explain = new QLabel("These completed checkpoints survived an interrupted session and may match "
                               "an already saved project. Open a copy to inspect "
                               "it, then Save As. Original projects are never replaced automatically. The "
                               "most recent keystrokes may not have reached a checkpoint.");
    explain->setWordWrap(true);
    layout->addWidget(explain);
    auto *list = new QListWidget;
    list->setObjectName("unsavedRecoveryList");
    for (const auto &path : entries)
    {
        Project recovered;
        QString error;
        bool previous = false;
        const bool valid = RecoveryStore::load(path, recovered, error, &previous);
        auto *item = new QListWidgetItem(
            (valid ? recovered.title : "Unreadable checkpoint") + (previous ? " (previous checkpoint)" : "") +
                "\n" + QFileInfo(previous ? path + ".bak" : path).lastModified().toString(Qt::ISODate),
            list);
        item->setData(Qt::UserRole, path);
        item->setToolTip(path + (valid ? QString() : "\n" + error));
    }
    if (entries.isEmpty())
        layout->addWidget(new QLabel("No inactive recovery checkpoints were found."));
    layout->addWidget(list);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Open | QDialogButtonBox::Cancel);
    auto *remove = buttons->addButton("Delete checkpoint…", QDialogButtonBox::ActionRole);
    connect(
        remove, &QPushButton::clicked, &dialog,
        [&]
        {
            if (!list->currentItem())
                return;
            const auto path = list->currentItem()->data(Qt::UserRole).toString();
            QLockFile owner(path + ".active.lock");
            if (!owner.tryLock())
            {
                QMessageBox::warning(&dialog, "Checkpoint in use", "Another session owns this checkpoint.");
                return;
            }
            if (QMessageBox::question(&dialog, "Delete checkpoint",
                                      "Permanently delete this recovery checkpoint? Original project files "
                                      "remain unchanged.") != QMessageBox::Yes)
                return;
            bool removed = true;
            for (const auto &file : {path, path + ".bak"})
                if (QFile::exists(file) && !QFile::remove(file))
                    removed = false;
            if (removed)
                delete list->takeItem(list->currentRow());
            else
                QMessageBox::warning(&dialog, "Removal failed", "A checkpoint file could not be removed.");
        });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (list->count())
        list->setCurrentRow(0);
    if (dialog.exec() != QDialog::Accepted || !list->currentItem())
        return false;
    const auto path = list->currentItem()->data(Qt::UserRole).toString();
    // Hold ownership across validation and the dirty-project prompt.
    QLockFile owner(path + ".active.lock");
    if (!owner.tryLock())
    {
        QMessageBox::warning(this, "Recovery unavailable", "Another session is using this checkpoint.");
        return false;
    }
    Project recovered;
    QString error;
    if (!RecoveryStore::load(path, recovered, error))
    {
        fileProblem("Recovery failed",
                    "This checkpoint could not be opened. It was preserved, and your "
                    "current project is unchanged. Check Details, or inspect another checkpoint from File → "
                    "Recover unsaved edits.",
                    error);
        return false;
    }
    if (!mayDiscard())
        return false;
    loadProject(recovered);
    changed();
    status_->setText("Recovered unsaved edits — inspect and Save As. The source checkpoint is retained.");
    return true;
}
void MainWindow::storeWorkspace()
{
    if (filePath_.isEmpty() || loading_)
        return;
    QJsonObject root;
    root["version"] = 1;
    root["project"] = project_.id.toString();
    root["path"] = pathId_.toString();
    root["selected"] = selected_.toString();
    root["mode"] = manuscriptMode_;
    root["section"] = navigatorPages_->currentIndex();
    root["inspector"] = inspectorExpanded_;
    root["inspectorTab"] = inspectorTabs_->currentIndex();
    root["inspectorWidth"] = inspectorWidth_;
    root["split"] = !rightWriter_->isHidden();
    root["vertical"] = writingSplit_->orientation() == Qt::Vertical;
    root["leadingRight"] = writingSplit_->indexOf(rightWriter_) == 0;
    root["inspectorBeforeSplit"] = inspectorBeforeSplit_;
    root["active"] = activeWriter_ == rightWriter_ ? 1 : 0;
    root["workspaceSizes"] = sizes(workspaceSplit_->sizes());
    root["paneSizes"] = sizes(writingSplit_->sizes());
    QJsonArray panes;
    for (auto *pane : {leftWriter_, rightWriter_})
    {
        QJsonArray tabs;
        for (int i = 0; i < pane->count(); ++i)
        {
            auto *editor = pane->editorAt(i);
            if (!editor)
            {
                tabs << QJsonObject{{"view", "characters"}};
                continue;
            }
            const auto cursor = editor->textCursor();
            tabs << QJsonObject{{"scene", pane->widget(i)->property("sceneId").toUuid().toString()},
                                {"position", cursor.position()},
                                {"anchor", cursor.anchor()},
                                {"scroll", editor->verticalScrollBar()->value()}};
        }
        panes << QJsonObject{{"tabs", tabs}, {"current", pane->currentIndex()}};
    }
    root["panes"] = panes;
    QJsonArray profiles;
    for (int i = 0; i < characterTabs_->count(); ++i)
        profiles << qobject_cast<CharacterEditor *>(characterTabs_->widget(i))->characterId().toString();
    root["profiles"] = profiles;
    root["profileCurrent"] = characterTabs_->currentIndex();
    QJsonArray collapsed;
    for (QTreeWidgetItemIterator it(tree_); *it; ++it)
        if (!(*it)->parent() && !(*it)->isExpanded())
            collapsed << (*it)->data(0, Qt::UserRole + 1).toUuid().toString();
    root["collapsed"] = collapsed;
    QSettings settings;
    settings.setValue(workspaceKey(filePath_), QJsonDocument(root).toJson(QJsonDocument::Compact));
    settings.sync();
    if (settings.status() != QSettings::NoError)
        status_->setText("Project content retained; workspace preferences could not be saved.");
}
void MainWindow::restoreWorkspace()
{
    QSettings settings;
    const auto root = QJsonDocument::fromJson(settings.value(workspaceKey(filePath_)).toByteArray()).object();
    if (root["version"].toInt() != 1 || QUuid(root["project"].toString()) != project_.id)
        return;
    const auto savedPath = QUuid(root["path"].toString());
    if (project_.path(savedPath))
        pathId_ = savedPath;
    const auto savedScene = QUuid(root["selected"].toString());
    if (project_.scene(savedScene))
        selected_ = savedScene;
    {
        QScopedValueRollback<bool> guard(loading_, true);
        const auto panes = root["panes"].toArray();
        for (int paneIndex = 0; paneIndex < qMin(2, int(panes.size())); ++paneIndex)
        {
            auto *pane = paneIndex == 0 ? leftWriter_ : rightWriter_;
            while (pane->count())
            {
                pane->closeTab(0);
            }
            const auto saved = panes[paneIndex].toObject();
            for (const auto &value : saved["tabs"].toArray())
            {
                const auto tab = value.toObject();
                if (tab["view"].toString() == "characters")
                {
                    bool alreadyOpen = false;
                    for (auto *other : {leftWriter_, rightWriter_})
                        alreadyOpen |= other->indexOf(characterWorkspace_) >= 0;
                    if (!alreadyOpen)
                        pane->addTab(characterWorkspace_, "Characters");
                    continue;
                }
                const auto id = QUuid(tab["scene"].toString());
                if (!project_.scene(id))
                    continue;
                pane->openScene(id, project_.scene(id)->title, document(id));
                auto *editor = pane->currentEditor();
                auto cursor = editor->textCursor();
                const int end = editor->document()->characterCount() - 1;
                cursor.setPosition(qBound(0, tab["anchor"].toInt(), end));
                cursor.setPosition(qBound(0, tab["position"].toInt(), end), QTextCursor::KeepAnchor);
                editor->setTextCursor(cursor);
                QPointer<QTextEdit> view(editor);
                QTimer::singleShot(200, editor,
                                   [view, tab]
                                   {
                                       if (view)
                                           view->verticalScrollBar()->setValue(tab["scroll"].toInt());
                                   });
            }
            pane->setCurrentIndex(qBound(0, saved["current"].toInt(), qMax(0, pane->count() - 1)));
        }
        rightWriter_->setVisible(root["split"].toBool() && rightWriter_->count());
        activeWriter_ = root["active"].toInt() && !rightWriter_->isHidden() ? rightWriter_ : leftWriter_;
        writingSplit_->setOrientation(root["vertical"].toBool() ? Qt::Vertical : Qt::Horizontal);
        writingSplit_->insertWidget(0, root["leadingRight"].toBool() ? rightWriter_ : leftWriter_);
        inspectorBeforeSplit_ = root["inspectorBeforeSplit"].toBool(true);
        const auto paneSizes = sizes(root["paneSizes"].toArray());
        if (paneSizes.size() == 2)
            writingSplit_->setSizes(paneSizes);
        for (const auto &id : root["profiles"].toArray())
            openCharacter(QUuid(id.toString()));
        characterTabs_->setCurrentIndex(
            qBound(0, root["profileCurrent"].toInt(), qMax(0, characterTabs_->count() - 1)));
    }
    rebuildNavigation();
    setView(qBound(0, root["mode"].toInt(), 2));
    inspectorWidth_ = qBound(263, root["inspectorWidth"].toInt(300), 2000);
    setInspectorVisible(root["inspector"].toBool(true));
    inspectorTabs_->setCurrentIndex(qBound(0, root["inspectorTab"].toInt(), 2));
    const auto workspaceSizes = sizes(root["workspaceSizes"].toArray());
    if (workspaceSizes.size() == 3)
        workspaceSplit_->setSizes(workspaceSizes);
    const auto collapsed = root["collapsed"].toArray();
    for (QTreeWidgetItemIterator it(tree_); *it; ++it)
        if (!(*it)->parent())
            (*it)->setExpanded(!collapsed.contains((*it)->data(0, Qt::UserRole + 1).toUuid().toString()));
    updateInspector();
    if (root["section"].toInt() == 1)
        setLibrarySection(1);
    else if (pages_->currentIndex() == 0 && activeEditor())
        activeEditor()->setFocus();
    normalizeWriterPanes();
    layoutTimer_.start();
}
} // namespace folimere
