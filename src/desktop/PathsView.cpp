// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/PathsView.h"
#include "desktop/Theme.h"
#include <QFontMetrics>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QPainter>
#include <QSet>
#include <QSignalBlocker>
#include <cmath>

namespace folimere
{
PathsView::PathsView(QWidget *parent) : QGraphicsView(parent)
{
    setScene(new QGraphicsScene(this));
    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setFrameShape(QFrame::NoFrame);
    setAccessibleName("Story paths graph; use the scene navigator as a keyboard alternative");
    connect(scene(), &QGraphicsScene::selectionChanged, this,
            [this]
            {
                const auto items = scene()->selectedItems();
                if (!items.isEmpty())
                    emit sceneSelected(items.first()->data(0).toUuid());
            });
}
void PathsView::rebuild(const Project &project, const QUuid &pathId, const QUuid &selected)
{
    const QSignalBlocker blocker(scene());
    scene()->clear();
    QHash<QUuid, QSet<QUuid>> edges;
    QHash<QUuid, int> incoming, rank;
    QSet<QString> active;
    auto key = [](QUuid a, QUuid b) { return a.toString() + b.toString(); };
    QVector<QUuid> order;
    const auto *current = project.path(pathId);
    if (current)
        for (const auto &o : current->scenes)
            order << o.scene;
    for (const auto &s : project.scenes)
        if (!order.contains(s.id))
            order << s.id;
    for (const auto &p : project.paths)
        for (int i = 1; i < p.scenes.size(); ++i)
        {
            const auto a = p.scenes[i - 1].scene, b = p.scenes[i].scene;
            if (!edges[a].contains(b))
            {
                edges[a].insert(b);
                incoming[b]++;
            }
            if (p.id == pathId)
                active.insert(key(a, b));
        }
    QVector<QUuid> queue;
    for (const auto &id : order)
        if (!incoming.value(id))
            queue << id;
    for (int i = 0; i < queue.size(); ++i)
        for (const auto &next : edges.value(queue[i]))
        {
            rank[next] = qMax(rank.value(next), rank.value(queue[i]) + 1);
            if (--incoming[next] == 0)
                queue << next;
        }
    QHash<int, QVector<QUuid>> rows;
    for (const auto &id : order)
        rows[rank.value(id)] << id;
    QHash<QUuid, QPointF> positions;
    for (auto row = rows.cbegin(); row != rows.cend(); ++row)
    {
        for (int i = 0; i < row.value().size(); ++i)
            positions[row.value()[i]] = QPointF((i - (row.value().size() - 1) / 2.0) * 300, row.key() * 145);
    }
    const auto colors = ThemeManager::instance().colors();
    setBackgroundBrush(colors.background);
    const QColor green = colors.accent, gray = colors.muted;
    for (auto entry = edges.cbegin(); entry != edges.cend(); ++entry)
        for (const auto &next : entry.value())
        {
            const auto a = positions[entry.key()] + QPointF(120, 82), b = positions[next] + QPointF(120, 0);
            const bool highlighted = active.contains(key(entry.key(), next));
            QPen pen(highlighted ? green : gray, 2);
            if (!highlighted)
                pen.setStyle(Qt::DashLine);
            scene()->addLine(QLineF(a, b), pen);
            QLineF line(a, b);
            const double angle = std::atan2(line.dy(), line.dx());
            QPolygonF arrow;
            arrow << b << b - QPointF(std::cos(angle - 0.5) * 11, std::sin(angle - 0.5) * 11)
                  << b - QPointF(std::cos(angle + 0.5) * 11, std::sin(angle + 0.5) * 11);
            scene()->addPolygon(arrow, QPen(Qt::NoPen), highlighted ? green : gray);
        }
    for (const auto &id : order)
    {
        const auto *s = project.scene(id);
        auto *rect = scene()->addRect(QRectF(positions[id], QSizeF(240, 82)),
                                      QPen(id == selected ? green : colors.border, id == selected ? 2 : 1),
                                      QBrush(id == selected ? colors.selection : colors.background));
        rect->setFlag(QGraphicsItem::ItemIsSelectable);
        rect->setData(0, id);
        rect->setToolTip(s->title);
        auto *text = new QGraphicsTextItem(rect);
        text->setTextWidth(220);
        text->setPos(positions[id] + QPointF(10, 7));
        text->setHtml(
            "<div style='color:" + colors.text.name() + ";font-family:Georgia;font-size:15px'><b>" +
            QFontMetrics(QFont("Georgia", 11)).elidedText(s->title, Qt::ElideRight, 215).toHtmlEscaped() +
            "</b></div><div style='color:" + colors.muted.name() + ";font-size:12px'>" +
            (project.memberships(id).size() > 1 ? "Shared across paths" : s->status) + "</div>");
        text->setAcceptedMouseButtons(Qt::NoButton);
    }
    scene()->setSceneRect(scene()->itemsBoundingRect().adjusted(-30, -30, 30, 30));
}
void PathsView::fit()
{
    if (!scene()->items().isEmpty())
        fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}
void PathsView::highlightScene(const QUuid &id)
{
    const auto colors = ThemeManager::instance().colors();
    const QSignalBlocker blocker(scene());
    for (auto *item : scene()->items())
        if (auto *rect = qgraphicsitem_cast<QGraphicsRectItem *>(item))
        {
            if (rect->data(0).toUuid().isNull())
                continue;
            const bool selected = rect->data(0).toUuid() == id;
            rect->setSelected(selected);
            rect->setPen(QPen(selected ? colors.accent : colors.border, selected ? 2 : 1));
            rect->setBrush(selected ? colors.selection : colors.background);
        }
}
void PathsView::mouseDoubleClickEvent(QMouseEvent *event)
{
    auto *item = itemAt(event->pos());
    while (item && item->parentItem())
        item = item->parentItem();
    if (item && !item->data(0).toUuid().isNull())
        emit sceneOpened(item->data(0).toUuid());
    QGraphicsView::mouseDoubleClickEvent(event);
}
} // namespace folimere
