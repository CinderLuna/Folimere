// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/ManuscriptEditor.h"
#include <QAbstractTextDocumentLayout>
#include <QInputMethodEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTextBlock>
#include <QTextLayout>
#include <QVariant>
#include <QWheelEvent>

namespace folimere
{
namespace
{
class ZoomViewport final : public QWidget
{
    Q_OBJECT
  public:
    using QWidget::QWidget;

  protected:
    int metric(PaintDeviceMetric value) const override
    {
        const int base = QWidget::metric(value);
        if (value == PdmDpiX || value == PdmDpiY || value == PdmPhysicalDpiX || value == PdmPhysicalDpiY)
            return qRound(base * property("editorViewZoom").toInt() / 100.0);
        return base;
    }
};
} // namespace
ManuscriptEditor::ManuscriptEditor(QWidget *parent) : QTextEdit(parent)
{
    auto *surface = new ZoomViewport;
    surface->setProperty("editorViewZoom", 100);
    surface->setBackgroundRole(QPalette::Base);
    surface->setAutoFillBackground(true);
    setViewport(surface);
    // Replacing QTextEdit's viewport also replaces its native text cursor setting.
    surface->setCursor(Qt::IBeamCursor);
    document()->documentLayout()->setPaintDevice(surface);
}
void ManuscriptEditor::setViewZoom(int percent)
{
    viewport()->setProperty("editorViewZoom", qBound(50, percent, 200));
    viewport()->update();
}
void ManuscriptEditor::inputMethodEvent(QInputMethodEvent *event)
{
    const bool composing = !event->preeditString().isEmpty();
    composing_ = composing;
    QTextEdit::inputMethodEvent(event);
    emit compositionChanged(composing);
}
void ManuscriptEditor::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() == Qt::ControlModifier)
    {
        event->accept();
        if (event->angleDelta().y())
        {
            wheelRemainder_ += event->angleDelta().y();
            const int steps = wheelRemainder_ / 120;
            wheelRemainder_ %= 120;
            if (steps)
                emit zoomRequested(steps);
        }
        else if (event->pixelDelta().y())
            emit zoomRequested(event->pixelDelta().y() > 0 ? 1 : -1);
        return;
    }
    wheelRemainder_ = 0;
    QTextEdit::wheelEvent(event);
}
void ManuscriptEditor::paintEvent(QPaintEvent *event)
{
    QTextEdit::paintEvent(event);
    const auto selection = textCursor();
    if (!selection.hasSelection() || selection.hasComplexSelection())
        return;

    QTextCursor begin(document()), end(document());
    begin.setPosition(selection.selectionStart());
    end.setPosition(selection.selectionEnd());
    if (begin.currentFrame() != document()->rootFrame() || end.currentFrame() != document()->rootFrame())
        return;
    const auto first = cursorRect(begin), last = cursorRect(end);
    if (!viewport()->rect().intersects(first) && !viewport()->rect().intersects(last))
        return;

    // Mixed-direction selections can have several disjoint visual runs. Leave
    // their native geometry intact rather than infer a rectangle from cursors.
    for (const auto &block : {begin.block(), end.block()})
    {
        if (block.length() > 4096)
            return;
        for (const auto character : block.text())
            if (character.direction() == QChar::DirR || character.direction() == QChar::DirAL)
                return;
    }

    const auto block = begin.block();
    const auto *layout = block.layout();
    if (!layout)
        return;
    const auto line = layout->lineForTextPosition(begin.positionInBlock());
    if (!line.isValid())
        return;
    const QPointF documentOrigin =
        QPointF(first.topLeft()) -
        (layout->position() + QPointF(line.cursorToX(begin.positionInBlock()), line.y()));

    QPainterPath corners;
    if (begin.block() == end.block() && first.y() == last.y())
    {
        const QRectF area(first.x(), first.y(), last.x() - first.x(), first.height());
        if (area.width() <= 1)
            return;
        const qreal radius = qMin(qreal(3), area.width() / 2);
        QPainterPath square, rounded;
        square.addRect(area);
        rounded.addRoundedRect(area, radius, radius);
        corners = square.subtracted(rounded);
    }
    else
    {
        // Only the start's top corner and end's bottom corner are outer
        // endpoints. Keep line joins, wrap geometry and paragraph fills native.
        auto corner = [&corners](const QRectF &area, bool topLeft)
        {
            QPainterPath square, rounded;
            square.addRect(area);
            rounded.addRoundedRect(area, 3, 3);
            QPainterPath quadrant;
            quadrant.addRect(topLeft ? QRectF(area.left(), area.top(), 3, 3)
                                     : QRectF(area.right() - 3, area.bottom() - 3, 3, 3));
            corners = corners.united(square.subtracted(rounded).intersected(quadrant));
        };
        if (viewport()->rect().intersects(first))
            corner(QRectF(first.x(), first.y(), 6, first.height()), true);
        if (viewport()->rect().intersects(last) && end.positionInBlock() > 0)
            corner(QRectF(last.x() - 6, last.y(), 6, last.height()), false);
    }
    if (corners.isEmpty())
        return;

    // Repaint only the tiny clipped corners without the primary selection.
    // This preserves original glyphs, rich backgrounds and extra selections;
    // neither the cursor nor document formats are temporarily changed.
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setClipRegion(event->region());
    painter.setClipPath(corners, Qt::IntersectClip);
    painter.fillRect(viewport()->rect(), palette().brush(QPalette::Base));
    painter.translate(documentOrigin);
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette = palette();
    context.clip = corners.boundingRect().translated(-documentOrigin);
    for (const auto &extra : extraSelections())
        context.selections.append({extra.cursor, extra.format});
    document()->documentLayout()->draw(&painter, context);
}
} // namespace folimere

#include "ManuscriptEditor.moc"
