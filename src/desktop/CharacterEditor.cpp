// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/CharacterEditor.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <utility>

namespace folimere
{
CharacterEditor::CharacterEditor(const Character &character, QWidget *parent)
    : QWidget(parent), value_(character)
{
    setObjectName("characterProfile");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *body = new QWidget;
    body->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *formLayout = new QVBoxLayout(body);
    formLayout->setContentsMargins(28, 24, 28, 24);
    auto *heading = new QLabel("Character profile");
    heading->setObjectName("heading");
    formLayout->addWidget(heading);
    auto *hint = new QLabel("Project-wide details · Scene appearances are shared across reading paths.");
    hint->setWordWrap(true);
    hint->setObjectName("muted");
    formLayout->addWidget(hint);
    auto *form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    const auto line = [&](const QString &label, const QString &name, QString Character::*field)
    {
        auto *edit = new QLineEdit(value_.*field);
        edit->setObjectName(name);
        edit->setAccessibleName(label);
        form->addRow(label, edit);
        connect(
            edit, &QLineEdit::textEdited, this,
            [this, field, edit](const QString &text)
            {
                if (field == &Character::name && text.trimmed().isEmpty())
                {
                    edit->setToolTip(
                        "Enter a character name. The previous name is kept until a valid name is entered.");
                    return;
                }
                edit->setToolTip({});
                value_.*field = text;
                emit edited(value_);
            });
        if (field == &Character::name)
            connect(edit, &QLineEdit::editingFinished, this,
                    [this, edit]
                    {
                        if (edit->text().trimmed().isEmpty())
                            edit->setPlaceholderText("Name required — previous name kept");
                    });
    };
    line("Name (required)", "characterName", &Character::name);
    line("Aliases", "characterAliases", &Character::aliases);
    line("Pronouns", "characterPronouns", &Character::pronouns);
    line("Role", "characterRole", &Character::role);
    line("Group", "characterGroup", &Character::group);
    formLayout->addLayout(form);
    const auto prose = [&](const QString &label, const QString &name, QString Character::*field)
    {
        auto *caption = new QLabel(label);
        auto *edit = new QPlainTextEdit(value_.*field);
        edit->setObjectName(name);
        edit->setAccessibleName(label);
        edit->setMinimumHeight(90);
        edit->setMaximumHeight(160);
        caption->setBuddy(edit);
        formLayout->addWidget(caption);
        formLayout->addWidget(edit);
        connect(edit, &QPlainTextEdit::textChanged, this,
                [this, edit, field]
                {
                    value_.*field = edit->toPlainText();
                    emit edited(value_);
                });
    };
    prose("Description", "characterDescription", &Character::description);
    prose("Motivation", "characterMotivation", &Character::motivation);
    prose("Private notes", "characterNotes", &Character::notes);
    formLayout->addSpacing(12);
    formLayout->addWidget(new QLabel("Scene appearances"));
    route_ = new QComboBox;
    route_->setObjectName("characterAppearanceRoute");
    route_->setAccessibleName("Filter character appearances by reading path");
    route_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    route_->setMinimumContentsLength(16);
    formLayout->addWidget(route_);
    appearances_ = new QListWidget;
    appearances_->setObjectName("characterAppearances");
    appearances_->setAccessibleName("Character scene appearances; activate to open scene");
    appearances_->setMinimumHeight(150);
    formLayout->addWidget(appearances_);
    connect(route_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { rebuildAppearances(); });
    connect(appearances_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem *item)
            {
                const auto id = item->data(Qt::UserRole).toUuid();
                if (!id.isNull())
                    emit sceneOpened(id);
            });
    auto *link = new QPushButton("Link scenes…");
    link->setObjectName("linkCharacterScenes");
    formLayout->addWidget(link);
    connect(link, &QPushButton::clicked, this,
            [this]
            {
                QDialog dialog(this);
                dialog.setWindowTitle("Scene appearances — " + value_.name);
                dialog.resize(480, 480);
                auto *layout = new QVBoxLayout(&dialog);
                auto *list = new QListWidget;
                list->setObjectName("characterSceneChoices");
                for (const auto &scene : std::as_const(sceneEntries_))
                {
                    auto *item = new QListWidgetItem(scene.title, list);
                    item->setToolTip(scene.routes);
                    item->setData(Qt::UserRole, scene.id);
                    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
                    item->setCheckState(scene.linked ? Qt::Checked : Qt::Unchecked);
                }
                layout->addWidget(list);
                auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
                layout->addWidget(buttons);
                if (dialog.exec() != QDialog::Accepted)
                    return;
                QVector<QUuid> scenes;
                for (int i = 0; i < list->count(); ++i)
                    if (list->item(i)->checkState() == Qt::Checked)
                        scenes << list->item(i)->data(Qt::UserRole).toUuid();
                emit scenesChosen(scenes);
            });
    auto *remove = new QPushButton("Delete character…");
    remove->setObjectName("deleteCharacter");
    formLayout->addWidget(remove);
    connect(remove, &QPushButton::clicked, this, &CharacterEditor::deleteRequested);
    formLayout->addStretch();
    scroll->setWidget(body);
    layout->addWidget(scroll);
}
void CharacterEditor::updateAppearances(const Project &project)
{
    sceneEntries_.clear();
    readingPaths_ = project.paths;
    QHash<QUuid, QStringList> memberships;
    for (const auto &path : project.paths)
        for (const auto &occurrence : path.scenes)
            memberships[occurrence.scene] << path.title;
    for (const auto &scene : project.scenes)
    {
        const auto paths = memberships.value(scene.id);
        sceneEntries_ << AppearanceEntry{
            scene.id, scene.title, paths.isEmpty() ? QString("Not in a reading path") : paths.join(" · "),
            scene.characters.contains(value_.id)};
    }
    const auto current = route_->currentData().toUuid();
    const QSignalBlocker block(route_);
    route_->clear();
    route_->addItem("All reading paths", QUuid{});
    for (const auto &path : project.paths)
        route_->addItem(path.title, path.id);
    route_->setCurrentIndex(qMax(0, route_->findData(current)));
    rebuildAppearances();
}
void CharacterEditor::rebuildAppearances()
{
    appearances_->clear();
    QVector<QUuid> order;
    QHash<QUuid, int> index;
    for (int i = 0; i < sceneEntries_.size(); ++i)
        index.insert(sceneEntries_[i].id, i);
    const auto routeId = route_->currentData().toUuid();
    if (!routeId.isNull())
    {
        for (const auto &path : std::as_const(readingPaths_))
            if (path.id == routeId)
                for (const auto &occurrence : path.scenes)
                    order << occurrence.scene;
    }
    else
        for (const auto &scene : std::as_const(sceneEntries_))
            order << scene.id;
    for (const auto &id : order)
    {
        const int position = index.value(id, -1);
        if (position < 0 || !sceneEntries_[position].linked)
            continue;
        const auto &scene = sceneEntries_[position];
        auto *item = new QListWidgetItem(scene.title + "\n" + scene.routes, appearances_);
        item->setData(Qt::UserRole, id);
        item->setToolTip(item->text());
    }
    if (!appearances_->count())
    {
        auto *empty = new QListWidgetItem(
            "No linked scenes in this view. Use Link scenes… to add appearances.", appearances_);
        empty->setFlags(Qt::NoItemFlags);
    }
}
} // namespace folimere
