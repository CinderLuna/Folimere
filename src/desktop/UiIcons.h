// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_UIICONS_H
#define FOLIMERE_DESKTOP_UIICONS_H
#include <QColor>
#include <QIcon>
class QTabBar;
namespace folimere
{
// Official Fluent SVG assets, recolored from semantic UI tokens at use sites.
QIcon uiIcon(const QString &name, const QColor &color);
QIcon uiColorIcon(const QString &name, const QColor &foreground, const QColor &selected);
QIcon brandIcon(const QColor &color);
void styleDocumentTabScrolling(QTabBar *tabs);
} // namespace folimere

#endif // FOLIMERE_DESKTOP_UIICONS_H
