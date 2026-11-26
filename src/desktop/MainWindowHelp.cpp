// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/MainWindow.h"
#include "desktop/TutorialCoach.h"
#include "storage/ProjectStore.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLockFile>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QShortcut>
#include <QStandardPaths>
#include <QStatusBar>
#include <QSysInfo>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace folimere
{
QString MainWindow::requestTitle(QWidget *parent, const QString &caption, const QString &label,
                                 const QString &initial, bool *accepted, qreal widthScale)
{
    QDialog dialog(parent);
    dialog.setObjectName("requiredTitleDialog");
    dialog.setWindowTitle(caption);
    auto *layout = new QVBoxLayout(&dialog);
    auto *field = new QLineEdit(initial);
    field->setObjectName("requiredTitle");
    field->setAccessibleName(label);
    auto *name = new QLabel(label);
    name->setBuddy(field);
    layout->addWidget(name);
    layout->addWidget(field);
    auto *hint = new QLabel("Enter a " + label.toLower() + " to continue.");
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    const auto validate = [field, buttons]
    { buttons->button(QDialogButtonBox::Ok)->setEnabled(!field->text().trimmed().isEmpty()); };
    connect(field, &QLineEdit::textChanged, &dialog, validate);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    validate();
    field->selectAll();
    field->setFocus();
    if (widthScale != 1.0)
    {
        dialog.ensurePolished();
        dialog.adjustSize();
        dialog.resize(qRound(dialog.width() * widthScale), dialog.height());
    }
    *accepted = dialog.exec() == QDialog::Accepted;
    return field->text().trimmed();
}
void MainWindow::newProject()
{
    if (!mayDiscard())
        return;
    loadProject(Project::blank());
    setInspectorVisible(true);
    title_->setFocus();
    title_->selectAll();
    statusBar()->showMessage("Name your first scene, then start writing. Choose Save project when ready.",
                             10000);
}
void MainWindow::setupHelp(QMenu *help)
{
    help->addAction("Getting started…", QKeySequence::HelpContents, this, [this] { showHelp("start"); })
        ->setObjectName("gettingStarted");
    help->addAction("Keyboard shortcuts…", this, [this] { showHelp("shortcuts"); })
        ->setObjectName("keyboardShortcuts");
    help->addAction("Saving and recovery…", this, [this] { showHelp("saving"); })
        ->setObjectName("savingHelp");
    help->addSeparator();
    help->addAction("Welcome…", this, [this] { showWelcome(); })->setObjectName("showWelcome");
    help->addAction("Open / resume tutorial…", this, [this] { openTutorial(); })
        ->setObjectName("openTutorial");
    help->addAction("Tutorial checklist", this,
                    [this]
                    {
                        if (tutorialActive_)
                        {
                            if (tutorialCoach_)
                                tutorialCoach_->stop();
                            showTutorialChecklist();
                        }
                        else
                            openTutorial();
                    })
        ->setObjectName("tutorialChecklist");
    help->addAction("Guided tutorial", this,
                    [this]
                    {
                        if (tutorialActive_)
                            showTutorialGuide();
                        else
                            openTutorial();
                    })
        ->setObjectName("guidedTutorial");
    help->addAction("Start a fresh tutorial…", this, [this] { openTutorial(true); })
        ->setObjectName("resetTutorial");
    help->addSeparator();
    help->addAction("About Folimere…", this, [this] { showHelp("about"); })->setObjectName("aboutFolimere");
}
void MainWindow::showHelp(const QString &topic)
{
    const int requested = QStringList{"start", "shortcuts", "saving", "about"}.indexOf(topic);
    if (auto *existing = findChild<QDialog *>("helpDialog"))
    {
        existing->findChild<QTabWidget *>("helpTopics")->setCurrentIndex(qMax(0, requested));
        existing->show();
        existing->raise();
        existing->activateWindow();
        return;
    }
    auto *dialog = new QDialog(this);
    dialog->setObjectName("helpDialog");
    dialog->setWindowTitle("Folimere help");
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->resize(820, 620);
    auto *layout = new QVBoxLayout(dialog);
    auto *tabs = new QTabWidget;
    tabs->setObjectName("helpTopics");
    layout->addWidget(tabs);
    const auto page = [tabs](const QString &title, const QString &html)
    {
        auto *browser = new QTextBrowser;
        browser->setOpenExternalLinks(false);
        browser->setHtml(html);
        browser->setAccessibleName(title);
        tabs->addTab(browser, title);
        return browser;
    };
    page("Getting started", R"(<h2>Your writing workspace</h2>
<p>Use File → New project, name the first scene in the inspector, and write in the center. Save project chooses a local .folimere file. No account or connection is required.</p>
<h3>Organize your story</h3><p>Use Project → Add chapter and Scene → Add scene. The navigator's Left/Right arrows collapse/expand chapters; Up/Down selects items. Outline shows the selected path's order. Alt+Up/Down in the navigator or Outline moves the selected scene within its chapter; invalid route orders are rejected.</p>
<h3>Keep references nearby</h3><p>Choose Characters in the navigator. Add a profile and use Link scenes, or check names in a scene's cast list. Notes and profiles stay out of manuscript exports.</p>
<h3>Explore another route</h3><p>Scene → Create alternate path copies the route and inserts an independent scene. Choose routes in the navigator dropdown. A shared scene has one text: editing it changes every route using it. Remove from selected path keeps its writing; Delete scene removes it from the project and every path. There is no structural undo or trash.</p>
<h3>Work side by side</h3><p>Drag a document tab to an editor edge, or use View → Dock active document. View → Toggle split editor creates a second view. A sole tab split shows the same document twice, with shared text and undo. Closing a tab keeps its scene.</p>
<h3>Finish a session</h3><p>File → Export selected path previews text/Markdown in reading order. Only that route's manuscript is exported. Read Saving and recovery before relying on recovery; keep independent backups.</p>
<p>Help → Open / resume tutorial opens a separate practice project. A guided tour highlights the actual controls with Cinderluna speech bubbles. Back, Next, Try it and Close let you explore at your pace; the task checklist remains optional.</p>)");
    auto *shortcutsPage = new QWidget;
    auto *shortcutsLayout = new QVBoxLayout(shortcutsPage);
    auto *filter = new QLineEdit;
    filter->setObjectName("shortcutFilter");
    filter->setPlaceholderText("Find a command or shortcut…");
    filter->setAccessibleName("Filter keyboard shortcuts");
    filter->setClearButtonEnabled(true);
    shortcutsLayout->addWidget(filter);
    auto *scope = new QLabel(
        "Commands apply to the active project window. Text editing stays with the focused field. "
        "Modal dialogs isolate the background window. Menus remain keyboard-accessible with Alt on Windows.");
    scope->setWordWrap(true);
    shortcutsLayout->addWidget(scope);
    auto *table = new QTreeWidget;
    table->setObjectName("shortcutTable");
    table->setAccessibleName("Command shortcuts");
    table->setHeaderLabels({"Command", "Shortcut"});
    table->setRootIsDecorated(false);
    table->setColumnWidth(0, 430);
    QSet<QAction *> seen;
    for (auto *action : findChildren<QAction *>())
    {
        if (seen.contains(action) || action->shortcuts().isEmpty())
            continue;
        seen.insert(action);
        QStringList keys;
        for (const auto &key : action->shortcuts())
            keys << key.toString(QKeySequence::NativeText);
        auto label = action->text();
        label.remove('&');
        new QTreeWidgetItem(table, {label, keys.join(", ")});
    }
    for (auto *shortcut : findChildren<QShortcut *>())
        if (!shortcut->key().isEmpty())
            new QTreeWidgetItem(table, {shortcut->key() == QKeySequence(Qt::Key_Escape)
                                            ? "Exit fullscreen (outside popups/dialogs)"
                                            : "Window shortcut",
                                        shortcut->key().toString(QKeySequence::NativeText)});
    for (const auto &entry : {qMakePair(QString("Cut (focused text)"), QKeySequence::Cut),
                              qMakePair(QString("Copy (focused text)"), QKeySequence::Copy),
                              qMakePair(QString("Paste (focused text)"), QKeySequence::Paste),
                              qMakePair(QString("Select all (focused text)"), QKeySequence::SelectAll)})
    {
        QStringList keys;
        for (const auto &key : QKeySequence::keyBindings(entry.second))
            keys << key.toString(QKeySequence::NativeText);
        new QTreeWidgetItem(table, {entry.first, keys.join(", ")});
    }
    table->sortItems(0, Qt::AscendingOrder);
    shortcutsLayout->addWidget(table);
    connect(filter, &QLineEdit::textChanged, table,
            [table](const QString &query)
            {
                for (int i = 0; i < table->topLevelItemCount(); ++i)
                {
                    auto *item = table->topLevelItem(i);
                    item->setHidden(
                        !(item->text(0) + " " + item->text(1)).contains(query, Qt::CaseInsensitive));
                }
            });
    tabs->addTab(shortcutsPage, "Keyboard shortcuts");
    page("Saving and recovery", R"(<h2>Know what has been saved</h2>
<p><b>Unsaved project:</b> choose Save project to create a .folimere file. <b>Unsaved changes:</b> edits are still in memory. <b>Saving:</b> a write is in progress. <b>Saved locally:</b> the project write completed. <b>Save failed:</b> keep the app open; use Save As to save a separate copy, or Details to inspect the reason and retry Save after fixing it.</p>
<h3>Autosave</h3><p>After the first save, Folimere attempts autosave after about 1.5 seconds without an edit. A successful save replaces the previous-save .bak copy. One backup is not a revision history. Save failures retain dirty in-memory writing.</p>
<h3>Unsaved checkpoints</h3><p>Folimere separately attempts a recovery checkpoint after about 750 milliseconds without an edit, including never-saved projects. Continuous typing postpones it. Newer keystrokes may be lost; a checkpoint is not a per-keystroke journal or a power-loss guarantee. A successful save retains the latest completed checkpoint for this session; normal accepted close or a project switch clears it. The checkpoint may already match a saved project. This also lets startup offer recovery after an interruption following autosave.</p>
<h3>Recover separately</h3><p>After an interruption, review available checkpoints at startup or File → Recover unsaved edits. Open a recovered copy, inspect it, then Save As to a new destination. The original file is not automatically replaced. If the newest checkpoint is unreadable, a validated previous checkpoint may be offered. The source checkpoint remains until you explicitly delete it.</p>
<p>File → Open recovery copy opens a .bak as unsaved work. Save As preserves it separately. Do not delete lock files to bypass another open session. External changes, unsupported formats and malformed files are protected; inspect the error and save your current writing elsewhere.</p>
<p><b>Keep independent backups</b> outside the working folder. Structural scene/character deletion has no undo or trash. Discard intentionally drops unsaved changes.</p>)");
    QFile license(":/help/LICENSE");
    license.open(QIODevice::ReadOnly);
    QFile iconReadme(":/help/README.md");
    iconReadme.open(QIODevice::ReadOnly);
    page("About",
         QString("<h2>Folimere %1</h2><p>Cinderluna · Novel-first storywriting</p>"
                 "<p>Qt runtime %2 · Qt build %3<br>%4<br>Platform plugin: %5</p>"
                 "<p>Windows / Qt 6.9.3 / MinGW is the exercised desktop configuration. Other kits "
                 "use conventional title bars; other operating systems remain unqualified.</p>"
                 "<p>Folimere is licensed under GNU Lesser General Public License version 3 or, at your "
                 "option, any later version (LGPL-3.0-or-later). It comes without warranty. See the "
                 "License tab for the full terms.</p>"
                 "<p>Your original manuscripts and exports remain yours. Third-party components retain "
                 "their own licenses. This public beta build has not completed full release qualification.</p>"
                 "<h3>Fluent UI System Icons notice</h3><pre>%6\n%7</pre>")
             .arg(QString(FOLIMERE_VERSION), QString(qVersion()), QString(QT_VERSION_STR),
                  QSysInfo::buildAbi().toHtmlEscaped(), QApplication::platformName().toHtmlEscaped(),
                  QString::fromUtf8(license.readAll()).toHtmlEscaped(),
                  QString::fromUtf8(iconReadme.readAll()).toHtmlEscaped()));
    QFile applicationLicense(":/license/COPYING.LESSER");
    QFile gplLicense(":/license/COPYING");
    QFile thirdParty(":/license/THIRD_PARTY_NOTICES.md");
    if (applicationLicense.open(QIODevice::ReadOnly))
    {
        QString licenseHtml = "<h2>GNU Lesser General Public License version 3 or later</h2><pre>" +
                              QString::fromUtf8(applicationLicense.readAll()).toHtmlEscaped() + "</pre>";
        if (gplLicense.open(QIODevice::ReadOnly))
            licenseHtml += "<h3>GNU General Public License version 3 (referenced by LGPL-3.0)</h3><pre>" +
                           QString::fromUtf8(gplLicense.readAll()).toHtmlEscaped() + "</pre>";
        if (thirdParty.open(QIODevice::ReadOnly))
            licenseHtml += "<h3>Third-party notices</h3><pre>" +
                           QString::fromUtf8(thirdParty.readAll()).toHtmlEscaped() + "</pre>";
        page("License", licenseHtml);
    }
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::close);
    layout->addWidget(buttons);
    tabs->setCurrentIndex(qMax(0, requested));
    dialog->show();
}
void MainWindow::showWelcome(bool firstLaunch)
{
    QSettings settings;
    if (firstLaunch && settings.value("onboarding/welcomeSeen", false).toBool())
        return;
    QDialog dialog(this);
    dialog.setObjectName("welcomeDialog");
    dialog.setWindowTitle("Welcome to Folimere");
    dialog.resize(560, 390);
    auto *layout = new QVBoxLayout(&dialog);
    auto *intro = new QLabel(
        "<h2>A place for your story</h2><p>Write scenes, organize chapters and explore alternate paths. "
        "Your projects stay on this computer.</p>");
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto *newButton = new QPushButton("New project");
    newButton->setObjectName("welcomeNew");
    auto *openButton = new QPushButton("Open project…");
    openButton->setObjectName("welcomeOpen");
    auto *tutorial = new QPushButton("Try / resume tutorial");
    tutorial->setObjectName("welcomeTutorial");
    auto *skip = new QPushButton("Continue to workspace");
    skip->setObjectName("welcomeSkip");
    int choice = 0;
    for (auto *button : {newButton, openButton, tutorial, skip})
    {
        button->setAutoDefault(true);
        layout->addWidget(button);
    }
    newButton->setDefault(true);
    connect(newButton, &QPushButton::clicked, &dialog,
            [&]
            {
                choice = 1;
                dialog.accept();
            });
    connect(openButton, &QPushButton::clicked, &dialog,
            [&]
            {
                choice = 2;
                dialog.accept();
            });
    connect(tutorial, &QPushButton::clicked, &dialog,
            [&]
            {
                choice = 3;
                dialog.accept();
            });
    connect(skip, &QPushButton::clicked, &dialog, &QDialog::reject);
    layout->addWidget(new QLabel("You can reopen this screen and the tutorial from Help. Skipping is fine."));
    dialog.exec();
    settings.setValue("onboarding/welcomeSeen", true);
    settings.sync();
    if (settings.status() != QSettings::NoError)
        statusBar()->showMessage("Welcome preference could not be saved; this screen may appear next launch.",
                                 10000);
    if (choice == 1)
        newProject();
    else if (choice == 2)
    {
        const auto path =
            QFileDialog::getOpenFileName(this, "Open project", {}, "Folimere (*.folimere);;All files (*)");
        if (!path.isEmpty())
            openPath(path);
    }
    else if (choice == 3)
        openTutorial();
}
bool MainWindow::openTutorial(bool fresh)
{
    QSettings settings;
    const auto previous = settings.value("tutorial/path").toString();
    if (!fresh && !previous.isEmpty() && QFileInfo::exists(previous))
    {
        Project existing;
        QString error;
        if (!ProjectStore::load(previous, existing, error) ||
            existing.id.toString() != settings.value("tutorial/project").toString())
        {
            fileProblem("Tutorial unavailable",
                        "The saved practice file is unreadable or no longer matches this tutorial. "
                        "Your current project and that file are unchanged. Use Help → Start a fresh "
                        "tutorial, or open the file separately to inspect it.",
                        previous + "\n" + error);
            return false;
        }
        if (!(tutorialActive_ && filePath_ == previous))
            openPath(previous);
        if (filePath_ == previous && project_.id == existing.id)
        {
            tutorialActive_ = true;
            showTutorialGuide();
            return true;
        }
        return false;
    }
    if (fresh && !previous.isEmpty())
    {
        QMessageBox message(
            QMessageBox::Question, "Start a fresh tutorial",
            "Create a new practice project and checklist? The previous tutorial file is kept. "
            "You will be asked about unsaved changes before switching projects.",
            QMessageBox::Yes | QMessageBox::Cancel, this);
        message.setDefaultButton(QMessageBox::Cancel);
        message.button(QMessageBox::Yes)->setText("Create fresh tutorial");
        if (message.exec() != QMessageBox::Yes)
            return false;
    }
    const auto directory =
        settings
            .value("tutorial/directory",
                   QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/tutorials")
            .toString();
    if (!QDir().mkpath(directory))
    {
        fileProblem("Tutorial unavailable",
                    "The practice folder could not be created. Your project is unchanged. "
                    "Check folder permissions, then try again from Help.",
                    directory);
        return false;
    }
    auto practice = Project::sample();
    practice.title = "Folimere tutorial — The Last Train North";
    const auto target = QDir(directory).absoluteFilePath(
        "tutorial-" + practice.id.toString(QUuid::WithoutBraces) + ".folimere");
    QLockFile owner(target + ".lock");
    QString error;
    if (QFileInfo::exists(target) || !owner.tryLock() || !ProjectStore::save(target, practice, {}, error))
    {
        fileProblem("Tutorial unavailable",
                    "The practice project could not be created. Your current project is unchanged. "
                    "Check the destination and try again from Help.",
                    target + "\n" + error);
        return false;
    }
    owner.unlock();
    openPath(target); // Uses the normal unsaved-edit guard and project loading path.
    if (filePath_ != target)
    {
        QFile::remove(target); // Only this newly generated, unopened synthetic file.
        return false;
    }
    settings.setValue("tutorial/path", target);
    settings.setValue("tutorial/project", project_.id.toString());
    settings.sync();
    tutorialActive_ = true;
    showTutorialGuide();
    if (settings.status() != QSettings::NoError)
        statusBar()->showMessage(
            "Tutorial opened, but its resume preference could not be saved. Save a copy to keep it.", 10000);
    return true;
}
void MainWindow::showTutorialChecklist()
{
    if (!tutorialActive_)
        return;
    if (tutorialDock_)
    {
        tutorialDock_->show();
        tutorialDock_->raise();
        return;
    }
    tutorialDock_ = new QDockWidget("Practice project · Tutorial", this);
    tutorialDock_->setObjectName("tutorialDock");
    tutorialDock_->setAllowedAreas(Qt::BottomDockWidgetArea);
    tutorialDock_->setFeatures(QDockWidget::DockWidgetClosable);
    tutorialDock_->setMaximumHeight(280);
    auto *body = new QWidget;
    auto *layout = new QHBoxLayout(body);
    auto *tasks = new QListWidget;
    tasks->setObjectName("tutorialTasks");
    tasks->setAccessibleName("Tutorial tasks; Space marks the selected task complete");
    tasks->setMinimumWidth(210);
    layout->addWidget(tasks, 1);
    auto *right = new QVBoxLayout;
    auto *instructions = new QTextBrowser;
    instructions->setObjectName("tutorialInstructions");
    instructions->setAccessibleName("Selected tutorial task instructions");
    right->addWidget(instructions, 1);
    auto *open = new QPushButton("Open command");
    open->setObjectName("tutorialCommand");
    open->setAutoDefault(false);
    right->addWidget(open);
    layout->addLayout(right, 2);
    tutorialDock_->setWidget(body);
    addDockWidget(Qt::BottomDockWidgetArea, tutorialDock_);
    const QStringList titles{"Write and format",   "Organize chapters",       "Link a character",
                             "Inspect Outline",    "Explore alternate paths", "Export a reading path",
                             "Saving and recovery"};
    const QStringList commands{"focusWriting",  "manageChapters", "showWorkspace3", "showWorkspace1",
                               "alternatePath", "exportPath",     "savingHelp"};
    const QStringList details{
        "Select a scene and write a sentence. Select a word and use Bold or Italic, then Undo. Split the "
        "editor from View to see shared writing. Mark this task with Space when ready.",
        "Use Project → Manage chapters to add or reorder a chapter. Apply commits the staged changes; Cancel "
        "keeps the project unchanged. Use Scene → Add scene for a new scene. Chapter changes apply to every "
        "path.",
        "Choose Characters, add a profile, then use Link scenes to check an appearance and confirm the "
        "selection. Open that "
        "scene and inspect its cast. Private profiles do not appear in exports.",
        "Outline shows the selected route. Select a scene and use Alt+Up/Down to move it within its chapter. "
        "Invalid route orders are rejected. Switch back with View → Write.",
        "Select an anchor scene, then create an alternate path. Switch paths in the navigator dropdown. The "
        "inserted scene is independent; shared scenes keep one text across every path. Remove from path "
        "keeps writing. Delete scene removes it everywhere and has no structural undo.",
        "File → Export selected path opens a preview. Inspect scene order and select text or Markdown. "
        "Export chooses a separate output; Cancel writes nothing. Notes, profiles and other routes are "
        "excluded.",
        "This practice project has its own local file and autosaves. Read the saving guide: autosave and "
        "checkpoints wait for editing pauses, newer keystrokes can be lost, and .bak holds only one previous "
        "save. Save As makes an independent copy. Close this checklist any time; Help → Tutorial checklist "
        "reopens it."};
    const auto key = "tutorial/progress/" + project_.id.toString(QUuid::WithoutBraces);
    const auto completed = QSettings().value(key).toStringList();
    for (int i = 0; i < titles.size(); ++i)
    {
        auto *item = new QListWidgetItem(titles[i], tasks);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(completed.contains(QString::number(i)) ? Qt::Checked : Qt::Unchecked);
    }
    connect(tasks, &QListWidget::currentRowChanged, instructions,
            [instructions, titles, details](int row)
            {
                if (row >= 0)
                    instructions->setHtml(
                        "<h3>" + titles[row] + "</h3><p>" + details[row].toHtmlEscaped() +
                        "</p><p>Checklist progress is self-marked and separate from manuscript content.</p>");
            });
    connect(tasks, &QListWidget::itemChanged, this,
            [this, tasks, key](QListWidgetItem *)
            {
                QStringList checked;
                for (int i = 0; i < tasks->count(); ++i)
                    if (tasks->item(i)->checkState() == Qt::Checked)
                        checked << QString::number(i);
                QSettings settings;
                settings.setValue(key, checked);
                settings.sync();
                if (settings.status() != QSettings::NoError)
                    statusBar()->showMessage("Tutorial progress could not be saved for the next session.",
                                             8000);
                else if (checked.size() == tasks->count())
                    statusBar()->showMessage("Tutorial checklist complete. Keep practicing or create a "
                                             "project from File → New project.",
                                             10000);
            });
    connect(open, &QPushButton::clicked, this,
            [this, tasks, commands]
            {
                if (tasks->currentRow() < 0)
                    return;
                if (auto *action = findChild<QAction *>(commands[tasks->currentRow()]))
                    action->trigger();
            });
    tasks->setCurrentRow(0);
    tutorialDock_->show();
}
} // namespace folimere
