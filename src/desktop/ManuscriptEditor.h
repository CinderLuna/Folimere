// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_MANUSCRIPTEDITOR_H
#define FOLIMERE_DESKTOP_MANUSCRIPTEDITOR_H
#include <QTextEdit>

namespace folimere
{
// Native editing/selection, with a small paint-only refinement of its endpoints.
class ManuscriptEditor final : public QTextEdit
{
    Q_OBJECT
  public:
    explicit ManuscriptEditor(QWidget *parent = nullptr);
    void setViewZoom(int percent);
    bool isComposing() const
    {
        return composing_;
    }
  signals:
    void zoomRequested(int steps);
    void compositionChanged(bool composing);

  protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;

  private:
    int wheelRemainder_ = 0;
    bool composing_ = false;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_MANUSCRIPTEDITOR_H
