// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/CharacterEditor.h"
#include "desktop/FormattingToolbar.h"
#include "desktop/MainWindow.h"
#include "desktop/PathsView.h"
#include "desktop/TutorialCoach.h"
#include "desktop/WriterPane.h"
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>

namespace folimere
{
void MainWindow::showTutorialGuide(int step)
{
    if (!tutorialActive_)
        return;
    showTutorialChecklist(); // Keep the optional task map available from Help.
    tutorialDock_->hide();
    const auto key = "tutorial/guideStep/" + project_.id.toString(QUuid::WithoutBraces);
    if (step < 0)
        step = QSettings().value(key, 0).toInt();
    step = qBound(0, step, 10);
    if (!tutorialCoach_)
    {
        tutorialCoach_ = new TutorialCoach(this);
        connect(tutorialCoach_, &TutorialCoach::nextRequested, this,
                [this]
                {
                    const int current = tutorialCoach_->property("step").toInt();
                    if (current == 10)
                        tutorialCoach_->stop();
                    else
                        showTutorialGuide(current + 1);
                });
        connect(tutorialCoach_, &TutorialCoach::backRequested, this,
                [this] { showTutorialGuide(tutorialCoach_->property("step").toInt() - 1); });
        connect(tutorialCoach_, &TutorialCoach::actionRequested, this,
                [this]
                {
                    const auto name = tutorialCoach_->property("command").toString();
                    if (!name.isEmpty())
                    {
                        if (auto *action = findChild<QAction *>(name))
                            action->trigger();
                    }
                    else if (auto *button = qobject_cast<QAbstractButton *>(tutorialCoach_->target()))
                        button->click();
                });
    }
    QWidget *target = nullptr;
    QRect region;
    QString heading, message, command, action;
    if (step != 4 && step != 5)
        setView(step == 6 ? 1 : step == 7 ? 2 : 0);
    if (step == 0 || step == 1)
    {
        if (!activeEditor() && !project_.scenes.isEmpty())
            selectScene(project_.scenes.first().id, true);
        target = activeEditor() ? activeEditor()->viewport() : static_cast<QWidget *>(tree_);
        heading = "Start with a scene";
        message = "This is your writing space. Add a sentence here; the rest of the tour waits for you. "
                  "The highlighted controls remain clickable. Use Next whenever you are ready.";
        action = "Focus writing";
        command = "focusWriting";
        if (step == 1)
        {
            target = formatting_->findChild<QToolButton *>("formatBoldButton");
            heading = "Shape the words";
            message =
                "Select a word, then click this Bold button. Italic and the other formatting tools live "
                "beside it. Ctrl+Z undoes prose formatting; it does not undo chapter or scene deletion.";
            action.clear();
            command.clear();
        }
    }
    else if (step == 2)
    {
        target = tree_;
        heading = "Give the story a structure";
        message = "Chapters and scenes live here. Arrow keys browse; Enter moves into writing. "
                  "Open chapter management to add, rename or reorder chapters. Cancel leaves it unchanged.";
        action = "Open chapters";
        command = "manageChapters";
    }
    else if (step == 3)
    {
        findChild<QAction *>("focusInspector")->trigger();
        target = title_;
        heading = "Keep scene details nearby";
        message = "This title belongs to the selected scene. Synopsis, status, cast and private notes are "
                  "below it. Ctrl+Shift+I always reveals this title; Ctrl+Shift+E returns to the end of your "
                  "prose.";
    }
    else if (step == 4)
    {
        setLibrarySection(1);
        target = findChild<QPushButton *>("addCharacter");
        heading = "Meet your cast";
        message = "Add a character here, then fill in their profile. Names are required; the other fields "
                  "are optional. Profiles are private reference material and stay out of manuscript exports.";
        action = "Add character";
        command = "addCharacterAction";
    }
    else if (step == 5)
    {
        setLibrarySection(1);
        if (!project_.characters.isEmpty())
        {
            auto *profile = qobject_cast<CharacterEditor *>(characterTabs_->currentWidget());
            if (!profile || !project_.character(profile->characterId()))
                openCharacter(project_.characters.first().id);
            if (auto *current = characterTabs_->currentWidget())
                target = current->findChild<QPushButton *>("linkCharacterScenes");
            for (auto *parent = target ? target->parentWidget() : nullptr; parent;
                 parent = parent->parentWidget())
                if (auto *scroll = qobject_cast<QScrollArea *>(parent))
                    scroll->ensureWidgetVisible(target);
        }
        if (!target)
            target = findChild<QPushButton *>("addCharacter");
        heading = "Connect a character to scenes";
        message = "Link scenes opens an appearance picker. Check a scene and confirm, or Cancel to keep "
                  "the existing links. These are references; your scene text stays yours to write.";
        action = "Try it";
        if (project_.characters.isEmpty())
        {
            heading = "Add a character first";
            message = "Use Add character here, then fill in their name. Their profile has a Link scenes "
                      "button for appearances.";
            action = "Add character";
            command = "addCharacterAction";
        }
    }
    else if (step == 6)
    {
        target = outline_;
        heading = "Look at the manuscript from above";
        message = "Outline puts scene titles, synopses and status together in reading order. "
                  "Select a scene, then Alt+Up/Down moves it within its chapter. Enter opens its prose.";
    }
    else if (step == 7)
    {
        target = graph_->viewport();
        heading = "Explore another possibility";
        message =
            "Paths shows how your reading routes branch and rejoin. Create alternate path adds "
            "a new scene after the selected anchor. Existing shared scenes keep one text across routes.";
        action = "Create alternate";
        command = "alternatePath";
    }
    else if (step == 8)
    {
        target = pathChoice_;
        heading = "Choose which route you are writing";
        message = "Switch reading paths here. Shared scenes stay in sync; an independent alternate scene "
                  "can differ. Removing a scene from a path keeps its writing. Deleting a scene removes it "
                  "everywhere.";
        action = "Choose path";
        command = "focusReadingPath";
    }
    else if (step == 9)
    {
        target = appMenu_;
        if (!appMenu_->actions().isEmpty())
            region = appMenu_->actionGeometry(appMenu_->actions().first());
        heading = "Take this route with you";
        message =
            "File → Export selected path previews scene order and text or Markdown output. "
            "Only the selected manuscript route is exported. Notes and character profiles stay private.";
        action = "Open export";
        command = "exportPath";
    }
    else
    {
        target = status_;
        heading = "Know what is saved";
        message = "Watch this save status. This practice project autosaves after an editing pause. "
                  "Recovery keeps a completed session checkpoint, but recent keystrokes can still be lost. "
                  "Keep independent backups. Finish closes the tour; Help can reopen it.";
        action = "Saving guide";
        command = "savingHelp";
    }
    tutorialCoach_->setProperty("step", step);
    tutorialCoach_->setProperty("command", command);
    QSettings settings;
    settings.setValue(key, step);
    settings.sync();
    if (settings.status() != QSettings::NoError)
        statusBar()->showMessage("Tour step could not be remembered for the next session.", 8000);
    tutorialCoach_->present(target, heading, message, step, 11, action, region);
    if (target)
        QTimer::singleShot(0, target,
                           [guard = QPointer<QWidget>(target)]
                           {
                               if (!guard || !guard->isVisible())
                                   return;
                               for (auto *parent = guard->parentWidget(); parent;
                                    parent = parent->parentWidget())
                                   if (auto *scroll = qobject_cast<QScrollArea *>(parent))
                                       scroll->ensureWidgetVisible(guard);
                           });
}
} // namespace folimere
