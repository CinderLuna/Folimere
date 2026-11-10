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
void styleDocumentTabScrolling(QTabBar *tabs);
} // namespace folimere

#endif // FOLIMERE_DESKTOP_UIICONS_H
