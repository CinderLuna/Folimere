// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/EditorZoom.h"
#include <QAbstractTextDocumentLayout>
#include <QImage>
#include <QObject>
#include <QTextDocument>
#include <QVariant>

namespace folimere
{
namespace
{
class ZoomDevice final : public QObject
{
    Q_OBJECT
  public:
    explicit ZoomDevice(QTextDocument *document)
        : QObject(document), image(1, 1, QImage::Format_ARGB32_Premultiplied)
    {
        setObjectName("folimereEditorZoomDevice");
    }
    QImage image;
};
} // namespace
void applyEditorZoom(QTextDocument *document, int percent, int dpiX, int dpiY)
{
    if (!document)
        return;
    auto *device = document->findChild<ZoomDevice *>("folimereEditorZoomDevice", Qt::FindDirectChildrenOnly);
    if (!device)
        device = new ZoomDevice(document);
    const auto x = qRound(dpiX * qBound(50, percent, 200) / 100.0 / 0.0254);
    const auto y = qRound(dpiY * qBound(50, percent, 200) / 100.0 / 0.0254);
    auto *layout = document->documentLayout();
    if (layout->paintDevice() == &device->image && device->image.dotsPerMeterX() == x &&
        device->image.dotsPerMeterY() == y)
        return;
    device->image.setDotsPerMeterX(x);
    device->image.setDotsPerMeterY(y);
    document->setProperty("folimereEditorZoom", percent);
    layout->setPaintDevice(&device->image);
    document->markContentsDirty(0, document->characterCount());
}
} // namespace folimere

#include "EditorZoom.moc"
