// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_COLORPALETTE_H
#define FOLIMERE_DESKTOP_COLORPALETTE_H
#include <QColor>
#include <QWidget>
class QAction;
class QToolButton;
namespace folimere
{
class ColorPalette : public QWidget
{
    Q_OBJECT
  public:
    explicit ColorPalette(bool highlight, QWidget *parent = nullptr);
    void setColor(const QColor &color);
    void focusSelected();
  signals:
    void colorChosen(QColor color);

  protected:
    bool eventFilter(QObject *object, QEvent *event) override;

  private:
    QList<QToolButton *> swatches_;
    QList<QColor> colors_;
    QColor selected_;
    static constexpr int columns_ = 10;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_COLORPALETTE_H
