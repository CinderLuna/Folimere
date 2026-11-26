// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/CharacterEditor.h"
#include "desktop/FormattingToolbar.h"
#include "desktop/MainWindow.h"
#include "desktop/UiIcons.h"
#include "desktop/WriterPane.h"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <utility>

namespace folimere
{
void MainWindow::setupCharacters()
{
    auto *navigation = new QWidget;
    navigation->setObjectName("characterNavigatorPage");
    auto *layout = new QVBoxLayout(navigation);
    layout->setContentsMargins(0, 0, 0, 0);
    characterFilter_ = new QLineEdit;
    characterFilter_->setObjectName("characterFilter");
    characterFilter_->setPlaceholderText("Find name, alias, role or group…");
    characterFilter_->setAccessibleName("Filter characters");
    characterFilter_->setClearButtonEnabled(true);
    layout->addWidget(characterFilter_);
    characterList_ = new QListWidget;
    characterList_->setObjectName("characterList");
    characterList_->setAccessibleName("Characters; select to open profile");
    characterList_->setWordWrap(true);
    layout->addWidget(characterList_, 1);
    auto *add = new QPushButton("Add character");
    add->setObjectName("addCharacter");
    layout->addWidget(add);
    navigatorPages_->addWidget(navigation);
    auto *workspace = characterWorkspace_ = new QWidget(this);
    workspace->setObjectName("charactersPanel");
    workspace->setProperty("persistentView", true);
    workspace->setProperty("viewId", "characters");
    auto *profiles = new QVBoxLayout(workspace);
    profiles->setContentsMargins(0, 0, 0, 0);
    characterEmpty_ = new QLabel("Characters\n\nKeep your cast, motivations and scene appearances "
                                 "together.\nChoose a character on the left, or add your first character.");
    characterEmpty_->setObjectName("characterEmpty");
    characterEmpty_->setAlignment(Qt::AlignCenter);
    characterEmpty_->setWordWrap(true);
    profiles->addWidget(characterEmpty_, 1);
    characterTabs_ = new QTabWidget;
    characterTabs_->setObjectName("characterTabs");
    characterTabs_->setDocumentMode(true);
    characterTabs_->setMovable(true);
    characterTabs_->setTabsClosable(true);
    characterTabs_->tabBar()->setObjectName("documentTabs");
    styleDocumentTabScrolling(characterTabs_->tabBar());
    profiles->addWidget(characterTabs_, 1);
    characterTabs_->hide();
    workspace->hide();
    connect(characterFilter_, &QLineEdit::textChanged, this, [this] { refreshCharacters(false); });
    connect(add, &QPushButton::clicked, this, &MainWindow::addCharacter);
    connect(characterList_, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem *item)
            {
                if (item && !loading_)
                    openCharacter(item->data(Qt::UserRole).toUuid());
            });
    connect(characterList_, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) { openCharacter(item->data(Qt::UserRole).toUuid()); });
    connect(characterTabs_, &QTabWidget::tabCloseRequested, this,
            [this](int index)
            {
                auto *page = characterTabs_->widget(index);
                characterTabs_->removeTab(index);
                page->deleteLater();
                characterTabs_->setVisible(characterTabs_->count() != 0);
                characterEmpty_->setVisible(characterTabs_->count() == 0);
            });
    connect(sceneCast_, &QListWidget::itemChanged, this,
            [this](QListWidgetItem *item)
            {
                if (loading_)
                    return;
                auto *scene = project_.scene(selected_);
                const auto id = item->data(Qt::UserRole).toUuid();
                if (!scene || !project_.character(id))
                    return;
                scene->characters.removeAll(id);
                if (item->checkState() == Qt::Checked)
                    scene->characters << id;
                changed();
                refreshCharacters();
            });
    connect(sceneCast_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem *item) { openCharacter(item->data(Qt::UserRole).toUuid()); });
}
void MainWindow::setLibrarySection(int index)
{
    if (loading_)
        return;
    const QSignalBlocker block(views_);
    navigatorPages_->setCurrentIndex(index);
    if (index == 1)
    {
        views_->setCurrentIndex(3);
        pages_->setCurrentIndex(0);
        formatting_->show();
        inspectorShell_->show();
        WriterPane *host = activeWriter_;
        for (auto *pane : {leftWriter_, rightWriter_})
            if (pane->indexOf(characterWorkspace_) >= 0)
                host = pane;
        activeWriter_ = host;
        if (host->indexOf(characterWorkspace_) < 0)
            host->addTab(characterWorkspace_, "Characters");
        host->setCurrentWidget(characterWorkspace_);
        characterWorkspace_->show();
        updateFormattingActions();
        if (!loading_)
            refreshCharacters();
    }
    else
    {
        formatting_->show();
        inspectorShell_->show();
        setView(manuscriptMode_);
    }
}
void MainWindow::refreshSceneCast()
{
    const QSignalBlocker block(sceneCast_);
    sceneCast_->clear();
    const auto *scene = project_.scene(selected_);
    for (const auto &character : std::as_const(project_.characters))
    {
        auto *item = new QListWidgetItem(character.name, sceneCast_);
        item->setData(Qt::UserRole, character.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(scene && scene->characters.contains(character.id) ? Qt::Checked : Qt::Unchecked);
        item->setToolTip("Check to link to this scene. Double-click or press Enter to open profile.");
    }
    if (project_.characters.isEmpty())
    {
        auto *item = new QListWidgetItem("Add your cast in the Characters section.", sceneCast_);
        item->setFlags(Qt::NoItemFlags);
    }
}
void MainWindow::refreshCharacters(bool updateAppearances)
{
    const QSignalBlocker block(characterList_);
    const auto selected =
        characterList_->currentItem() ? characterList_->currentItem()->data(Qt::UserRole).toUuid() : QUuid{};
    characterList_->clear();
    const auto query = characterFilter_->text().trimmed();
    for (const auto &character : std::as_const(project_.characters))
    {
        const auto searchable =
            character.name + "\n" + character.aliases + "\n" + character.role + "\n" + character.group;
        if (!query.isEmpty() && !searchable.contains(query, Qt::CaseInsensitive))
            continue;
        QStringList detail;
        if (!character.role.isEmpty())
            detail << character.role;
        if (!character.group.isEmpty())
            detail << character.group;
        auto *item = new QListWidgetItem(
            character.name + (detail.isEmpty() ? QString() : "\n" + detail.join(" · ")), characterList_);
        item->setData(Qt::UserRole, character.id);
        item->setSizeHint(QSize(160, 60));
        if (selected == character.id)
            characterList_->setCurrentItem(item);
    }
    if (!characterList_->count())
    {
        auto *empty = new QListWidgetItem(
            query.isEmpty() ? "No characters yet. Use Add character to start your cast."
                            : "No matching characters. Clear the filter or try another name.",
            characterList_);
        empty->setFlags(Qt::NoItemFlags);
    }
    for (int i = 0; i < characterTabs_->count(); ++i)
        if (auto *editor = qobject_cast<CharacterEditor *>(characterTabs_->widget(i)))
        {
            if (const auto *character = project_.character(editor->characterId()))
                characterTabs_->setTabText(i, character->name);
            if (updateAppearances)
                editor->updateAppearances(project_);
        }
}
void MainWindow::openCharacter(QUuid id)
{
    const auto *character = project_.character(id);
    if (!character)
        return;
    setLibrarySection(1);
    for (int i = 0; i < characterTabs_->count(); ++i)
        if (auto *editor = qobject_cast<CharacterEditor *>(characterTabs_->widget(i)))
            if (editor->characterId() == id)
            {
                characterTabs_->setCurrentIndex(i);
                return;
            }
    auto *editor = new CharacterEditor(*character);
    editor->updateAppearances(project_);
    characterTabs_->setCurrentIndex(characterTabs_->addTab(editor, character->name));
    characterEmpty_->hide();
    characterTabs_->show();
    connect(editor, &CharacterEditor::edited, this,
            [this](const Character &value)
            {
                if (auto *character = project_.character(value.id))
                {
                    *character = value;
                    changed();
                    refreshCharacters(false);
                    refreshSceneCast();
                }
            });
    connect(editor, &CharacterEditor::scenesChosen, this,
            [this, id](const QVector<QUuid> &scenes)
            {
                if (!project_.character(id))
                    return;
                for (auto &scene : project_.scenes)
                {
                    scene.characters.removeAll(id);
                    if (scenes.contains(scene.id))
                        scene.characters << id;
                }
                changed();
                refreshCharacters();
                refreshSceneCast();
            });
    connect(editor, &CharacterEditor::sceneOpened, this,
            [this](QUuid scene)
            {
                setView(0);
                selectScene(scene, true);
            });
    connect(editor, &CharacterEditor::deleteRequested, this, [this, id] { deleteCharacter(id); });
}
void MainWindow::addCharacter()
{
    Character character;
    project_.characters << character;
    characterFilter_->clear();
    changed();
    refreshCharacters();
    refreshSceneCast();
    openCharacter(character.id);
    auto *name = characterTabs_->currentWidget()->findChild<QLineEdit *>("characterName");
    name->setFocus();
    name->selectAll();
}
void MainWindow::deleteCharacter(QUuid id)
{
    const auto *character = project_.character(id);
    if (!character)
        return;
    int appearances = 0;
    for (const auto &scene : std::as_const(project_.scenes))
        appearances += scene.characters.contains(id);
    QMessageBox confirmation(QMessageBox::Warning, "Delete character",
                             QString("Delete “%1” and remove their links from %2 scene(s)? Scene text "
                                     "remains unchanged. This cannot be undone.")
                                 .arg(character->name)
                                 .arg(appearances),
                             QMessageBox::Yes | QMessageBox::Cancel, this);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.setTextFormat(Qt::PlainText);
    confirmation.button(QMessageBox::Yes)->setText("Delete character");
    if (confirmation.exec() != QMessageBox::Yes)
        return;
    project_.removeCharacter(id);
    for (int i = characterTabs_->count() - 1; i >= 0; --i)
        if (auto *editor = qobject_cast<CharacterEditor *>(characterTabs_->widget(i)))
            if (editor->characterId() == id)
            {
                characterTabs_->removeTab(i);
                editor->deleteLater();
            }
    characterTabs_->setVisible(characterTabs_->count() != 0);
    characterEmpty_->setVisible(characterTabs_->count() == 0);
    changed();
    refreshCharacters();
    refreshSceneCast();
}
} // namespace folimere
