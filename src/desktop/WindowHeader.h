// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_WINDOWHEADER_H
#define FOLIMERE_DESKTOP_WINDOWHEADER_H
#include <QLabel>
#include <QWidget>
class QHBoxLayout;
class QToolButton;
namespace folimere
{
class ProjectNameLabel final : public QLabel
{
    Q_OBJECT
  public:
    explicit ProjectNameLabel(QWidget *parent = nullptr);
    QString displayText() const;

  protected:
    void paintEvent(QPaintEvent *event) override;
};
// Only unused header space initiates window movement; child controls retain their input.
class WindowHeader : public QWidget
{
    Q_OBJECT
  public:
    explicit WindowHeader(QWidget *parent = nullptr);
    static bool supportsExpandedTitleBar();
    QHBoxLayout *row() const
    {
        return row_;
    }
    void updateCaptionSpace();
    void installCaptionControls();
    QToolButton *maximizeButton() const
    {
        return maximize_;
    }
    void requestMaximizeRestore();
    void showSystemMenu(bool atCursor = true);

  protected:
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

  private:
    QHBoxLayout *row_;
    QWidget *controls_ = nullptr;
    QToolButton *maximize_ = nullptr;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_WINDOWHEADER_H
