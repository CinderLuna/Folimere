// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_WRITERPANE_H
#define FOLIMERE_DESKTOP_WRITERPANE_H
#include <QPointer>
#include <QTabWidget>
#include <QUuid>

class QTextDocument;
class QTextEdit;
class QMimeData;
class QLabel;
namespace folimere
{
class WriterPane : public QTabWidget
{
    Q_OBJECT
  public:
    explicit WriterPane(QWidget *parent = nullptr);
    void closeTab(int index);
    enum DockPosition
    {
        IntoPane,
        SplitLeft,
        SplitRight,
        SplitAbove,
        SplitBelow
    };
    Q_ENUM(DockPosition)
    // In-process tab-view transfer only; the session still owns its document.
    QMimeData *mimeDataForTab(int index) const;
    void adoptTab(WriterPane *source, QWidget *page);
    void openScene(const QUuid &id, const QString &title, QTextDocument *document);
    void renameScene(const QUuid &id, const QString &title);
    void removeScene(const QUuid &id);
    QUuid currentScene() const;
    QTextEdit *currentEditor() const;
    QTextEdit *editorAt(int index) const;
    void updateSceneDetails(const QUuid &id, const QString &title, const QString &breadcrumb);
  signals:
    void activated(QUuid id);
    void layoutChanged();
    void formatChanged();
    void tabDockRequested(WriterPane *source, QWidget *page, int position);
    void tabsChanged();
    void zoomRequested(int steps);

  protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;
    void tabInserted(int index) override;
    void tabRemoved(int index) override;

  private:
    void bindEditor(QTextEdit *editor);
    bool handleTabDrag(QEvent *event, QWidget *receiver);
    DockPosition dropPosition(QPoint point) const;
    void showDropIndicator(DockPosition position);
    QPointer<QWidget> pressedPage_;
    QPoint dragStart_;
    QLabel *dropIndicator_ = nullptr;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_WRITERPANE_H
