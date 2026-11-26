// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Manuscript.h"
#include "application/ProjectLibrary.h"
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
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <functional>

namespace folimere
{
void MainWindow::fileProblem(const QString &title, const QString &summary, const QString &details)
{
    QMessageBox message(QMessageBox::Warning, title, summary, QMessageBox::Ok, this);
    message.setObjectName("fileProblemDialog");
    message.setTextFormat(Qt::PlainText);
    message.setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    message.setDetailedText(details);
    message.exec();
}
void MainWindow::setSaveFailure(const QString &summary, const QString &details)
{
    lastSaveError_ = details;
    status_->setText("Save failed — " + summary + " Writing remains in memory.");
    status_->setToolTip(details);
    saveActionButton_->setText("Save As…");
    saveActionButton_->show();
    saveDetailsButton_->show();
}
void MainWindow::readChapter()
{
    const auto *p = project_.path(pathId_);
    if (!p)
        return;
    const auto chapter = selectedChapter();
    if (chapter.isNull())
    {
        QMessageBox::information(this, "Read chapter", "Choose a scene in the selected reading path first.");
        return;
    }
    QDialog dialog(this);
    dialog.setObjectName("chapterReaderDialog");
    dialog.setWindowTitle("Read chapter — " + project_.chapterTitle(chapter));
    dialog.resize(800, 750);
    auto *layout = new QVBoxLayout(&dialog);
    auto *reader = new QTextEdit;
    reader->setObjectName("chapterReader");
    reader->setReadOnly(true);
    reader->setFont(QFont("Georgia", 14));
    auto cursor = reader->textCursor();
    for (const auto &o : p->scenes)
        if (o.chapter == chapter)
        {
            const auto *s = project_.scene(o.scene);
            cursor.insertHtml("<h2>" + s->title.toHtmlEscaped() + "</h2>");
            cursor.insertFragment(QTextDocumentFragment(document(s->id)));
            cursor.insertBlock();
            cursor.insertBlock();
        }
    reader->moveCursor(QTextCursor::Start);
    layout->addWidget(reader);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}
void MainWindow::findText()
{
    setView(0);
    if (!selected_.isNull())
        selectScene(selected_, true);
    auto *editor = activeEditor();
    if (!editor)
        return;
    bool ok = false;
    const auto text = QInputDialog::getText(this, "Find in active scene", "Text", QLineEdit::Normal, {}, &ok);
    if (!ok || text.isEmpty())
        return;
    if (!editor->find(text))
    {
        editor->moveCursor(QTextCursor::Start);
        if (!editor->find(text))
            QMessageBox::information(this, "Find", "No match in this scene.");
    }
}
bool MainWindow::saveTo(const QString &path)
{
    autosave_.stop();
    syncDocuments();
    const auto target = ProjectLibrary::resolvedPath(path);
    if (target.isEmpty())
    {
        setSaveFailure("choose a destination.", "A project destination is required.");
        return false;
    }
    const bool sameTarget = ProjectLibrary::samePath(target, filePath_);
    if (legacy_ && sameTarget)
    {
        status_->setText("Use Save As to preserve the legacy original.");
        return false;
    }
    std::unique_ptr<QLockFile> newLock;
    status_->setText("Saving…");
    status_->repaint();
    if (!sameTarget)
    {
        newLock = std::make_unique<QLockFile>(target + ".lock");
        if (!newLock->tryLock())
        {
            setSaveFailure("destination unavailable; choose Save As.",
                           target + "\nThe file could not be locked. It may be open in another session, "
                                    "or the folder may be unavailable or read-only. Close the other session "
                                    "and retry Save, or choose a different writable folder with Save As.");
            return false;
        }
    }
    QString error;
    const auto expected = sameTarget ? fileDigest_ : ProjectStore::digest(target);
    if (!ProjectStore::save(target, project_, expected, error))
    {
        setSaveFailure("choose Save As or retry Save.", target + "\n" + error);
        return false;
    }
    if (newLock)
        lock_ = std::move(newLock);
    filePath_ = target;
    fileDigest_ = ProjectStore::digest(target);
    legacy_ = false;
    updateProjectTitle();
    dirty_ = false;
    recoveryTimer_.stop();
    storeWorkspace();
    for (auto *doc : documents_)
        doc->setModified(false);
    status_->setText("Saved locally");
    status_->setToolTip(filePath_);
    lastSaveError_.clear();
    saveActionButton_->hide();
    saveDetailsButton_->hide();
    if (tutorialActive_)
    {
        QSettings settings;
        if (settings.value("tutorial/path").toString() != target)
        {
            settings.setValue("tutorial/path", target);
            settings.setValue("tutorial/project", project_.id.toString());
            settings.sync();
            if (settings.status() != QSettings::NoError)
                statusBar()->showMessage("Project saved; tutorial resume preference could not be updated.",
                                         10000);
        }
    }
    writeRecovery(true);
    if (!ProjectLibrary::record(filePath_))
        statusBar()->showMessage("Project saved; its recent-project entry could not be saved.", 8000);
    return true;
}
bool MainWindow::save(bool choosePath)
{
    if (choosePath || filePath_.isEmpty() || legacy_)
    {
        auto target = QFileDialog::getSaveFileName(this, "Save project", legacy_ ? QString() : filePath_,
                                                   "Folimere project (*.folimere)");
        if (target.isEmpty())
            return false;
        if (!target.endsWith(".folimere", Qt::CaseInsensitive))
            target += ".folimere";
        return saveTo(target);
    }
    return saveTo(filePath_);
}
bool MainWindow::mayDiscard()
{
    if (!dirty_)
        return true;
    const auto result = QMessageBox::warning(
        this, "Unsaved changes",
        "Save changes before continuing?\nSave keeps your writing. Discard drops changes since the last "
        "save. Cancel returns to your current project.",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
    if (result == QMessageBox::Save)
        return save();
    return result == QMessageBox::Discard;
}
bool MainWindow::openPath(const QString &path)
{
    if (!mayDiscard())
        return false;
    const auto target = ProjectLibrary::resolvedPath(path);
    if (target.isEmpty())
        return false;
    std::unique_ptr<QLockFile> newLock;
    if (!ProjectLibrary::samePath(target, filePath_))
    {
        newLock = std::make_unique<QLockFile>(target + ".lock");
        if (!newLock->tryLock())
        {
            fileProblem("Cannot open project",
                        "The project could not be locked. Your current project is unchanged. "
                        "Close another session using this file, or check that its folder is writable, then "
                        "try Open again.",
                        target);
            return false;
        }
    }
    Project loaded;
    bool legacy = false;
    QString error;
    if (!ProjectStore::load(target, loaded, error, &legacy))
    {
        fileProblem(
            "Cannot open project",
            "This file could not be opened. Your current project and the file are unchanged. "
            "Check Details; if a backup exists, use File → Open recovery copy to inspect it separately.",
            target + "\n" + error);
        return false;
    }
    // Release an existing same-path lock only after taking ownership across reset.
    if (!newLock)
        newLock = std::move(lock_);
    loadProject(loaded);
    lock_ = std::move(newLock);
    filePath_ = target;
    fileDigest_ = ProjectStore::digest(target);
    legacy_ = legacy;
    updateProjectTitle();
    restoreWorkspace();
    status_->setText(legacy ? "Legacy scene imported — Save As to preserve the original"
                            : "Opened — " + target);
    saveActionButton_->setVisible(legacy);
    if (legacy)
        saveActionButton_->setText("Save As…");
    QSettings settings;
    tutorialActive_ = settings.value("tutorial/project").toString() == project_.id.toString();
    if (!ProjectLibrary::record(filePath_))
        statusBar()->showMessage("Project opened; its recent-project entry could not be saved.", 8000);
    return true;
}
void MainWindow::recover()
{
    const auto path =
        QFileDialog::getOpenFileName(this, "Open recovery copy", filePath_ + ".bak", "Backup (*.bak)");
    if (path.isEmpty() || !mayDiscard())
        return;
    Project recovered;
    QString error;
    if (!ProjectStore::load(path, recovered, error))
    {
        fileProblem("Recovery failed",
                    "This backup could not be opened. The file and your current project "
                    "are unchanged. Check Details or choose another backup.",
                    path + "\n" + error);
        return;
    }
    loadProject(recovered);
    changed();
    status_->setText("Recovery copy opened — Save As to preserve it separately");
}
void MainWindow::closeEvent(QCloseEvent *event)
{
    if (mayDiscard())
    {
        storeWorkspace();
        clearRecovery();
        event->accept();
    }
    else
        event->ignore();
}
} // namespace folimere
