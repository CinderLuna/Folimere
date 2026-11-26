// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_PATHSVIEW_H
#define FOLIMERE_DESKTOP_PATHSVIEW_H
#include "story/Project.h"
#include <QGraphicsView>

namespace folimere
{
class PathsView : public QGraphicsView
{
    Q_OBJECT
  public:
    explicit PathsView(QWidget *parent = nullptr);
    void rebuild(const Project &project, const QUuid &pathId, const QUuid &selected);
    void fit();
    void highlightScene(const QUuid &id);
  signals:
    void sceneSelected(QUuid id);
    void sceneOpened(QUuid id);

  protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_PATHSVIEW_H
