// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_CHARACTEREDITOR_H
#define FOLIMERE_DESKTOP_CHARACTEREDITOR_H
#include "story/Project.h"
#include <QWidget>
class QLineEdit;
class QPlainTextEdit;
class QListWidget;
class QComboBox;
namespace folimere
{
class CharacterEditor : public QWidget
{
    Q_OBJECT
  public:
    explicit CharacterEditor(const Character &character, QWidget *parent = nullptr);
    QUuid characterId() const
    {
        return value_.id;
    }
    void updateAppearances(const Project &project);
  signals:
    void edited(const folimere::Character &character);
    void scenesChosen(const QVector<QUuid> &scenes);
    void sceneOpened(QUuid scene);
    void deleteRequested();

  private:
    void rebuildAppearances();
    Character value_;
    struct AppearanceEntry
    {
        QUuid id;
        QString title, routes;
        bool linked;
    };
    QVector<AppearanceEntry> sceneEntries_;
    QVector<ReadingPath> readingPaths_;
    QListWidget *appearances_;
    QComboBox *route_;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_CHARACTEREDITOR_H
