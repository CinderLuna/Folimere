// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Editing.h"
#include "application/Manuscript.h"
#include "application/ProjectLibrary.h"
#include "desktop/MainWindow.h"
#include "storage/FileLimits.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStatusBar>
#include <QStringDecoder>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <utility>

namespace folimere
{
QUuid MainWindow::selectedChapter() const
{
    if (tree_->currentItem())
    {
        const auto id = tree_->currentItem()->data(0, Qt::UserRole + 1).toUuid();
        if (!id.isNull())
            return id;
    }
    return chapterChoice_->currentData().toUuid();
}
void MainWindow::manageChapters()
{
    syncDocuments();
    Project candidate = project_;
    QDialog dialog(this);
    dialog.setObjectName("manageChaptersDialog");
    dialog.setWindowTitle("Manage chapters");
    dialog.resize(560, 500);
    auto *layout = new QVBoxLayout(&dialog);
    auto *explain = new QLabel("Changes apply only after Apply. Moving chapters orders chapter groups in ALL "
                               "reading paths, preserving scene order inside each chapter. Removing a "
                               "chapter moves its scenes to another chapter; prose is kept.");
    explain->setWordWrap(true);
    layout->addWidget(explain);
    auto *list = new QListWidget;
    list->setObjectName("chapterManagerList");
    layout->addWidget(list);
    const auto refresh = [&](QUuid selected)
    {
        list->clear();
        for (const auto &chapter : std::as_const(candidate.chapters))
        {
            auto *item = new QListWidgetItem(chapter.title, list);
            item->setData(Qt::UserRole, chapter.id);
            if (chapter.id == selected)
                list->setCurrentItem(item);
        }
        if (!list->currentItem())
            list->setCurrentRow(0);
    };
    refresh(selectedChapter());
    auto *actions = new QHBoxLayout;
    const auto button = [&](const QString &label, const QString &name, const std::function<void()> &run)
    {
        auto *control = new QPushButton(label);
        control->setObjectName(name);
        actions->addWidget(control);
        connect(control, &QPushButton::clicked, &dialog, run);
    };
    button("Add", "chapterAdd",
           [&]
           {
               bool ok = false;
               const auto title = requestTitle(&dialog, "Add chapter", "Title", {}, &ok);
               if (!ok || title.trimmed().isEmpty())
                   return;
               Chapter chapter;
               chapter.title = title.trimmed();
               candidate.chapters << chapter;
               refresh(chapter.id);
           });
    button("Rename", "chapterRename",
           [&]
           {
               if (!list->currentItem())
                   return;
               const auto id = list->currentItem()->data(Qt::UserRole).toUuid();
               bool ok = false;
               const auto title =
                   requestTitle(&dialog, "Rename chapter", "Title", candidate.chapterTitle(id), &ok);
               if (!ok || title.trimmed().isEmpty())
                   return;
               for (auto &chapter : candidate.chapters)
                   if (chapter.id == id)
                       chapter.title = title.trimmed();
               refresh(id);
           });
    for (int delta : {-1, 1})
        button(delta < 0 ? "Up" : "Down", delta < 0 ? "chapterUp" : "chapterDown",
               [&, delta]
               {
                   if (!list->currentItem())
                       return;
                   const auto id = list->currentItem()->data(Qt::UserRole).toUuid();
                   QString error;
                   if (!candidate.moveChapter(id, delta, error))
                       QMessageBox::information(&dialog, "Cannot move chapter", error);
                   refresh(id);
               });
    button("Remove…", "chapterRemove",
           [&]
           {
               if (!list->currentItem())
                   return;
               const auto id = list->currentItem()->data(Qt::UserRole).toUuid();
               QStringList labels;
               QVector<QUuid> destinations;
               for (const auto &chapter : std::as_const(candidate.chapters))
                   if (chapter.id != id)
                   {
                       labels << chapter.title + " · " + chapter.id.toString(QUuid::WithoutBraces).left(8);
                       destinations << chapter.id;
                   }
               if (labels.isEmpty())
               {
                   QMessageBox::information(&dialog, "Keep a chapter",
                                            "The project needs at least one chapter.");
                   return;
               }
               bool ok = false;
               const auto chosen = QInputDialog::getItem(
                   &dialog, "Remove chapter", "Move its scenes in every path to:", labels, 0, false, &ok);
               if (!ok)
                   return;
               QString error;
               const auto destination = destinations[labels.indexOf(chosen)];
               if (!candidate.removeChapter(id, destination, error))
                   QMessageBox::warning(&dialog, "Cannot remove chapter", error);
               refresh(destination);
           });
    layout->addLayout(actions);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!candidate.validate(error))
    {
        QMessageBox::warning(this, "Invalid chapters", error);
        return;
    }
    project_ = candidate;
    changed();
    rebuildNavigation();
    updateInspector();
    refreshViews();
    updateCounts();
}
void MainWindow::readManuscript()
{
    const auto *path = project_.path(pathId_);
    if (!path)
        return;
    QDialog dialog(this);
    dialog.setObjectName("manuscriptReaderDialog");
    dialog.setWindowTitle("Read manuscript — " + path->title);
    dialog.resize(850, 780);
    auto *layout = new QVBoxLayout(&dialog);
    auto *reader = new QTextEdit;
    reader->setObjectName("manuscriptReader");
    reader->setReadOnly(true);
    auto cursor = reader->textCursor();
    QUuid previous;
    for (const auto &occurrence : path->scenes)
    {
        if (previous != occurrence.chapter)
        {
            cursor.insertHtml("<h1>" + project_.chapterTitle(occurrence.chapter).toHtmlEscaped() + "</h1>");
            cursor.insertBlock();
            previous = occurrence.chapter;
        }
        cursor.insertHtml("<h2>" + project_.scene(occurrence.scene)->title.toHtmlEscaped() + "</h2>");
        cursor.insertBlock();
        cursor.insertFragment(QTextDocumentFragment(document(occurrence.scene)));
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
void MainWindow::replaceText()
{
    QDialog dialog(this);
    dialog.setObjectName("replaceDialog");
    dialog.setWindowTitle("Find and replace");
    dialog.resize(680, 500);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *find = new QLineEdit;
    find->setObjectName("replaceFind");
    auto *replacement = new QLineEdit;
    replacement->setObjectName("replaceWith");
    auto *scope = new QComboBox;
    scope->setObjectName("replaceScope");
    scope->addItems({"Selected scene", "Selected reading path", "Entire project"});
    auto *sensitive = new QCheckBox("Case sensitive");
    sensitive->setObjectName("replaceCase");
    auto *whole = new QCheckBox("Whole words");
    whole->setObjectName("replaceWhole");
    form->addRow("Find (literal)", find);
    form->addRow("Replace with", replacement);
    form->addRow("Scope", scope);
    layout->addLayout(form);
    layout->addWidget(sensitive);
    layout->addWidget(whole);
    auto *results = new QListWidget;
    results->setObjectName("replacePreview");
    layout->addWidget(results);
    auto *hint = new QLabel("Preview before applying. Only prose is changed, once per unique scene. Undo is "
                            "one step per affected scene; metadata and character profiles are excluded.");
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto *preview = buttons->addButton("Preview matches", QDialogButtonBox::ActionRole);
    preview->setObjectName("replacePreviewButton");
    auto *single = buttons->addButton("Replace selected match", QDialogButtonBox::ActionRole);
    auto *all = buttons->addButton("Replace all", QDialogButtonBox::ActionRole);
    all->setObjectName("replaceAll");
    single->setObjectName("replaceOne");
    layout->addWidget(buttons);
    struct Match
    {
        QUuid scene;
        TextMatch range;
    };
    QVector<Match> matches;
    const auto invalidate = [&]
    {
        matches.clear();
        results->clear();
        all->setEnabled(false);
        single->setEnabled(false);
    };
    invalidate();
    connect(find, &QLineEdit::textChanged, &dialog, invalidate);
    connect(replacement, &QLineEdit::textChanged, &dialog, invalidate);
    connect(scope, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, invalidate);
    connect(sensitive, &QCheckBox::toggled, &dialog, invalidate);
    connect(whole, &QCheckBox::toggled, &dialog, invalidate);
    connect(preview, &QPushButton::clicked, &dialog,
            [&]
            {
                invalidate();
                QVector<QUuid> ids;
                if (scope->currentIndex() == 0 && project_.scene(selected_))
                    ids << selected_;
                if (scope->currentIndex() == 1)
                    if (const auto *path = project_.path(pathId_))
                        for (const auto &o : path->scenes)
                            ids << o.scene;
                if (scope->currentIndex() == 2)
                    for (const auto &scene : std::as_const(project_.scenes))
                        ids << scene.id;
                QTextDocument::FindFlags flags;
                if (sensitive->isChecked())
                    flags |= QTextDocument::FindCaseSensitively;
                if (whole->isChecked())
                    flags |= QTextDocument::FindWholeWords;
                for (const auto &id : ids)
                    for (const auto &range : findMatches(*document(id), find->text(), flags))
                    {
                        matches << Match{id, range};
                        results->addItem(project_.scene(id)->title + " · " +
                                         document(id)
                                             ->toPlainText()
                                             .mid(qMax(0, range.start - 20), range.end - range.start + 40)
                                             .simplified());
                    }
                hint->setText(
                    QString("%1 matches. Replacement is literal; undo is one step per affected scene.")
                        .arg(matches.size()));
                all->setEnabled(!matches.isEmpty());
                single->setEnabled(!matches.isEmpty());
                if (!matches.isEmpty())
                    results->setCurrentRow(0);
            });
    const auto apply = [&](bool one)
    {
        if (matches.isEmpty())
            return;
        QVector<Match> chosen = one ? QVector<Match>{matches[qMax(0, results->currentRow())]} : matches;
        QHash<QUuid, QVector<TextMatch>> grouped;
        for (const auto &match : chosen)
            grouped[match.scene] << match.range;
        for (auto it = grouped.cbegin(); it != grouped.cend(); ++it)
        {
            QTextCursor cursor(document(it.key()));
            cursor.beginEditBlock();
            for (int i = it.value().size() - 1; i >= 0; --i)
            {
                cursor.setPosition(it.value()[i].start);
                cursor.setPosition(it.value()[i].end, QTextCursor::KeepAnchor);
                cursor.insertText(replacement->text());
            }
            cursor.endEditBlock();
        }
        dialog.accept();
    };
    connect(all, &QPushButton::clicked, &dialog, [&] { apply(false); });
    connect(single, &QPushButton::clicked, &dialog, [&] { apply(true); });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}
void MainWindow::importText()
{
    const auto source = QFileDialog::getOpenFileName(this, "Import UTF-8 plain text", {},
                                                     "Plain text (*.txt);;All files (*)");
    if (source.isEmpty())
        return;
    QFile file(source);
    if (!file.open(QIODevice::ReadOnly))
    {
        fileProblem("Import failed",
                    "The source could not be read. Your project and source file are unchanged. Check the "
                    "file and try again.",
                    file.errorString());
        return;
    }
    QByteArray bytes;
    QString readError;
    if (!readBoundedFile(file, maximumImportBytes, bytes, readError))
    {
        fileProblem("Import failed",
                    "Reading the source failed. Your project and source file are unchanged. Check the file "
                    "and try again.",
                    readError);
        return;
    }
    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString text = decoder(bytes);
    if (decoder.hasError())
    {
        QMessageBox::warning(this, "Import failed",
                             "The source is not valid UTF-8. Original file was not changed.");
        return;
    }
    QDialog dialog(this);
    dialog.setObjectName("importPreviewDialog");
    dialog.setWindowTitle("Import preview");
    dialog.resize(700, 600);
    auto *layout = new QVBoxLayout(&dialog);
    auto *explain = new QLabel("Append after the selected scene in the selected reading path. The source "
                               "file is preserved; imported scenes have independent identities.");
    explain->setWordWrap(true);
    layout->addWidget(explain);
    auto *title = new QLineEdit(QFileInfo(source).completeBaseName());
    title->setObjectName("importTitle");
    layout->addWidget(title);
    auto *split = new QComboBox;
    split->setObjectName("importSplit");
    split->addItems({"One scene", "Split at lines containing ***"});
    layout->addWidget(split);
    auto *list = new QListWidget;
    list->setObjectName("importScenes");
    layout->addWidget(list);
    auto *preview = new QPlainTextEdit;
    preview->setReadOnly(true);
    preview->setObjectName("importPreview");
    layout->addWidget(preview, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    const auto refresh = [&]
    {
        const auto sections = importSections(text, split->currentIndex() == 1);
        list->clear();
        for (int i = 0; i < sections.size(); ++i)
            list->addItem(title->text() + (sections.size() == 1 ? QString() : QString(" · %1").arg(i + 1)));
        preview->setPlainText(sections.join("\n\n---------- NEXT SCENE ----------\n\n"));
        buttons->button(QDialogButtonBox::Ok)
            ->setEnabled(!sections.isEmpty() && !title->text().trimmed().isEmpty());
    };
    connect(split, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, refresh);
    connect(title, &QLineEdit::textChanged, &dialog, refresh);
    refresh();
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;
    syncDocuments();
    QString error;
    const auto ids =
        importPlainText(project_, pathId_, selected_, title->text(), text, split->currentIndex() == 1, error);
    if (ids.isEmpty())
    {
        QMessageBox::warning(this, "Import failed", error);
        return;
    }
    changed();
    rebuildNavigation();
    refreshViews();
    setView(0);
    selectScene(ids.first(), true);
}
void MainWindow::exportPath()
{
    const auto *path = project_.path(pathId_);
    if (!path)
        return;
    syncDocuments();
    QDialog dialog(this);
    dialog.setObjectName("exportPreviewDialog");
    dialog.setWindowTitle("Export preview — " + path->title);
    dialog.resize(800, 700);
    auto *layout = new QVBoxLayout(&dialog);
    auto *info = new QLabel("Selected route: " + path->title +
                            "\nOnly this route's prose and titles are included. Synopsis, private notes, "
                            "character profiles and unused/other-route scenes are excluded.");
    info->setObjectName("exportScope");
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    layout->addWidget(info);
    auto *format = new QComboBox;
    format->setObjectName("exportFormat");
    format->addItems({"Plain text", "Markdown"});
    layout->addWidget(format);
    auto *order = new QListWidget;
    order->setObjectName("exportSceneOrder");
    order->setMaximumHeight(150);
    layout->addWidget(order);
    int warnings = 0;
    for (const auto &o : path->scenes)
    {
        const auto *scene = project_.scene(o.scene);
        QTextDocument document;
        document.setHtml(scene->html);
        const bool incomplete = document.toPlainText().trimmed().isEmpty() || scene->status == "Planned";
        order->addItem(project_.chapterTitle(o.chapter) + " / " + scene->title +
                       (incomplete ? " — planned or empty" : QString()));
        warnings += incomplete;
    }
    auto *warning = new QLabel(QString("%1 scene(s); %2 planned/empty scene(s). Review before export. Rich "
                                       "formatting is limited by plain-text/Qt Markdown conversion.")
                                   .arg(path->scenes.size())
                                   .arg(warnings));
    warning->setWordWrap(true);
    layout->addWidget(warning);
    auto *preview = new QPlainTextEdit;
    preview->setReadOnly(true);
    preview->setObjectName("exportPreview");
    layout->addWidget(preview, 1);
    const auto refresh = [&]
    { preview->setPlainText(renderManuscript(project_, pathId_, format->currentIndex() == 1)); };
    connect(format, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, refresh);
    refresh();
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Export…");
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const bool markdown = format->currentIndex() == 1;
    auto target = QFileDialog::getSaveFileName(this, "Export selected path", {},
                                               markdown ? "Markdown (*.md)" : "Plain text (*.txt)");
    if (target.isEmpty())
        return;
    if (QFileInfo(target).suffix().isEmpty())
        target += markdown ? ".md" : ".txt";
    const auto absolute = ProjectLibrary::resolvedPath(target);
    if ((!filePath_.isEmpty() && (ProjectLibrary::samePath(absolute, filePath_) ||
                                  ProjectLibrary::samePath(absolute, filePath_ + ".bak") ||
                                  ProjectLibrary::samePath(absolute, filePath_ + ".lock"))) ||
        target.endsWith(".folimere", Qt::CaseInsensitive) ||
        absolute.endsWith(".folimere", Qt::CaseInsensitive))
    {
        QMessageBox::warning(this, "Export", "Choose an output separate from the project, backup and lock.");
        return;
    }
    QSaveFile output(target);
    output.setDirectWriteFallback(false);
    const auto bytes = preview->toPlainText().toUtf8();
    if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit())
        fileProblem("Export failed",
                    "The export could not be saved. Your project is unchanged. Choose a writable destination "
                    "and export again.",
                    target + "\n" + output.errorString());
    else
        statusBar()->showMessage("Exported " + path->title + " to " + target +
                                     ". Private notes and other routes were excluded.",
                                 10000);
}
} // namespace folimere
