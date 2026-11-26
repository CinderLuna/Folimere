// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/WriterPane.h"
#include "desktop/EditorZoom.h"
#include "desktop/ManuscriptEditor.h"
#include "desktop/Theme.h"
#include "desktop/UiIcons.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QTabBar>
#include <QTextEdit>
#include <QVBoxLayout>

namespace folimere
{
namespace
{
constexpr auto tabMimeType = "application/x-folimere-document-tab";
class DocumentTabMimeData final : public QMimeData
{
    Q_OBJECT
  public:
    QPointer<WriterPane> source;
    QPointer<QWidget> page;
    QUuid scene;
};
} // namespace
WriterPane::WriterPane(QWidget *parent) : QTabWidget(parent)
{
    setTabsClosable(true);
    setMovable(true);
    tabBar()->setObjectName("documentTabs");
    styleDocumentTabScrolling(tabBar());
    setDocumentMode(true);
    setMinimumWidth(280);
    setAcceptDrops(true);
    tabBar()->setAcceptDrops(true);
    tabBar()->installEventFilter(this);
    tabBar()->setToolTip(
        "Drag tabs to reorder; drag into an editor edge to split, or into another pane to move.");
    dropIndicator_ = new QLabel(this);
    dropIndicator_->setObjectName("documentDropIndicator");
    dropIndicator_->setAlignment(Qt::AlignCenter);
    dropIndicator_->setAttribute(Qt::WA_TransparentForMouseEvents);
    dropIndicator_->hide();
    connect(this, &QTabWidget::tabCloseRequested, this, &WriterPane::closeTab);
    connect(this, &QTabWidget::currentChanged, this,
            [this]
            {
                if (auto *editor = currentEditor())
                {
                    editor->setFocus();
                }
                emit activated(currentScene());
                emit formatChanged();
            });
}
void WriterPane::closeTab(int index)
{
    auto *page = widget(index);
    if (!page)
        return;
    removeTab(index);
    if (page->property("persistentView").toBool())
    {
        page->hide();
        page->setParent(window());
    }
    else
        delete page;
}
void WriterPane::openScene(const QUuid &id, const QString &title, QTextDocument *document)
{
    if (id.isNull() || !document)
        return;
    for (int i = 0; i < count(); ++i)
        if (widget(i)->property("sceneId").toUuid() == id)
        {
            setCurrentIndex(i);
            if (auto *editor = currentEditor())
                editor->setFocus();
            emit activated(id);
            return;
        }
    auto *page = new QWidget(this);
    page->setProperty("sceneId", id);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(22, 16, 22, 0);
    auto *breadcrumb = new QLabel;
    breadcrumb->setObjectName("sceneBreadcrumb");
    breadcrumb->setTextFormat(Qt::PlainText);
    layout->addWidget(breadcrumb);
    auto *heading = new QLabel(title);
    heading->setObjectName("heading");
    heading->setTextFormat(Qt::PlainText);
    heading->setWordWrap(true);
    layout->addWidget(heading);
    auto *editor = new ManuscriptEditor(page);
    layout->addWidget(editor, 1);
    editor->setObjectName("manuscriptEditor");
    editor->setAccessibleName("Manuscript: " + title);
    editor->setProperty("sceneId", id);
    editor->setFont(QFont("Georgia", 14));
    editor->setDocument(document);
    editor->setViewZoom(document->property("folimereEditorZoom").isValid()
                            ? document->property("folimereEditorZoom").toInt()
                            : 100);
    applyEditorZoom(document,
                    document->property("folimereEditorZoom").isValid()
                        ? document->property("folimereEditorZoom").toInt()
                        : 100,
                    editor->logicalDpiX(), editor->logicalDpiY());
    editor->setLineWrapMode(QTextEdit::FixedPixelWidth);

    editor->setFrameShape(QFrame::NoFrame);
    editor->setPlaceholderText("Begin your story…");
    bindEditor(editor);
    setCurrentIndex(addTab(page, title));
    editor->setFocus();
    emit activated(id);
}
void WriterPane::renameScene(const QUuid &id, const QString &title)
{
    if (id.isNull())
        return;
    for (int i = 0; i < count(); ++i)
        if (widget(i)->property("sceneId").toUuid() == id)
        {
            setTabText(i, title);
            widget(i)->setAccessibleName("Manuscript: " + title);
            if (auto *heading = widget(i)->findChild<QLabel *>("heading"))
                heading->setText(title);
            if (auto *editor = editorAt(i))
                editor->setAccessibleName("Manuscript: " + title);
        }
}
void WriterPane::removeScene(const QUuid &id)
{
    if (id.isNull())
        return;
    for (int i = count() - 1; i >= 0; --i)
        if (widget(i)->property("sceneId").toUuid() == id)
        {
            auto *page = widget(i);
            removeTab(i);
            delete page;
        }
}
QUuid WriterPane::currentScene() const
{
    return currentWidget() ? currentWidget()->property("sceneId").toUuid() : QUuid{};
}
QTextEdit *WriterPane::currentEditor() const
{
    return editorAt(currentIndex());
}
QTextEdit *WriterPane::editorAt(int index) const
{
    return widget(index) && !widget(index)->property("sceneId").toUuid().isNull()
               ? widget(index)->findChild<QTextEdit *>()
               : nullptr;
}
void WriterPane::updateSceneDetails(const QUuid &id, const QString &title, const QString &breadcrumb)
{
    if (id.isNull())
        return;
    renameScene(id, title);
    for (int i = 0; i < count(); ++i)
        if (widget(i)->property("sceneId").toUuid() == id)
            if (auto *label = widget(i)->findChild<QLabel *>("sceneBreadcrumb"))
                label->setText(breadcrumb);
}
void WriterPane::bindEditor(QTextEdit *editor)
{
    if (auto *manuscript = qobject_cast<ManuscriptEditor *>(editor))
        connect(manuscript, &ManuscriptEditor::zoomRequested, this, &WriterPane::zoomRequested);
    editor->installEventFilter(this);
    editor->viewport()->installEventFilter(this);
    editor->parentWidget()->setAcceptDrops(true);
    editor->parentWidget()->installEventFilter(this);
    connect(editor, &QTextEdit::currentCharFormatChanged, this, [this] { emit formatChanged(); });
    connect(editor, &QTextEdit::cursorPositionChanged, this, [this] { emit formatChanged(); });
    connect(editor, &QTextEdit::undoAvailable, this, [this] { emit formatChanged(); });
    connect(editor, &QTextEdit::redoAvailable, this, [this] { emit formatChanged(); });
}
QMimeData *WriterPane::mimeDataForTab(int index) const
{
    auto *page = widget(index);
    if (!page)
        return nullptr;
    auto *data = new DocumentTabMimeData;
    data->source = const_cast<WriterPane *>(this);
    data->page = page;
    data->scene = page->property("sceneId").toUuid();
    data->setData(tabMimeType, data->scene.toRfc4122());
    return data;
}
void WriterPane::adoptTab(WriterPane *source, QWidget *page)
{
    if (!source || !page || source->window() != window())
        return;
    const int index = source->indexOf(page);
    if (index < 0)
        return;
    if (source == this)
    {
        setCurrentWidget(page);
        return;
    }
    const auto id = page->property("sceneId").toUuid();
    for (int target = 0; target < count(); ++target)
        if (!id.isNull() && widget(target)->property("sceneId").toUuid() == id)
        {
            source->removeTab(index);
            page->deleteLater();
            setCurrentIndex(target);
            currentEditor()->setFocus();
            emit activated(id);
            return;
        }
    const auto title = source->tabText(index), tooltip = source->tabToolTip(index);
    auto *editor = source->editorAt(index);
    if (editor)
    {
        editor->removeEventFilter(source);
        editor->viewport()->removeEventFilter(source);
        disconnect(editor, nullptr, source, nullptr);
    }
    page->removeEventFilter(source);
    source->removeTab(index);
    page->setParent(this);
    if (editor)
        bindEditor(editor);
    const int target = addTab(page, title);
    setTabToolTip(target, tooltip);
    setCurrentIndex(target);
    if (editor)
        editor->setFocus();
    emit activated(id);
    emit layoutChanged();
}
WriterPane::DockPosition WriterPane::dropPosition(QPoint point) const
{
    // A tab-strip drop always moves a tab into that pane, rather than splitting.
    if (point.y() <= tabBar()->geometry().bottom())
        return IntoPane;
    const int horizontal = qBound(36, width() / 5, 100);
    const int vertical = qBound(36, height() / 5, 100);
    if (point.x() < horizontal)
        return SplitLeft;
    if (point.x() >= width() - horizontal)
        return SplitRight;
    if (point.y() < tabBar()->height() + vertical)
        return SplitAbove;
    if (point.y() >= height() - vertical)
        return SplitBelow;
    return IntoPane;
}
void WriterPane::showDropIndicator(DockPosition position)
{
    QRect area = rect().adjusted(8, tabBar()->height() + 4, -8, -8);
    QString text = "Move tab into this pane";
    switch (position)
    {
    case SplitLeft:
        area.setWidth(area.width() / 2);
        text = "Split left";
        break;
    case SplitRight:
        area.setLeft(area.center().x());
        text = "Split right";
        break;
    case SplitAbove:
        area.setHeight(area.height() / 2);
        text = "Split above";
        break;
    case SplitBelow:
        area.setTop(area.center().y());
        text = "Split below";
        break;
    case IntoPane:
        break;
    }
    const auto colors = ThemeManager::instance().colors();
    QColor background = colors.selection;
    background.setAlpha(210);
    dropIndicator_->setStyleSheet(
        QString("QLabel { background:%1; color:%2; border:2px solid %3; font-size:18px; }")
            .arg(background.name(QColor::HexArgb), colors.selectedText.name(), colors.accent.name()));
    dropIndicator_->setText(text);
    dropIndicator_->setGeometry(area);
    dropIndicator_->show();
    dropIndicator_->raise();
}
bool WriterPane::handleTabDrag(QEvent *event, QWidget *receiver)
{
    if (!dropIndicator_)
        return false;
    if (event->type() == QEvent::DragLeave)
    {
        dropIndicator_->hide();
        return false;
    }
    if (event->type() != QEvent::DragEnter && event->type() != QEvent::DragMove &&
        event->type() != QEvent::Drop)
        return false;
    auto *drop = static_cast<QDropEvent *>(event);
    if (!drop->mimeData()->hasFormat(tabMimeType))
        return false;
    const auto *data = qobject_cast<const DocumentTabMimeData *>(drop->mimeData());
    if (!data || !data->source || !data->page || data->source->window() != window() ||
        data->source->indexOf(data->page) < 0 || data->scene != data->page->property("sceneId").toUuid())
    {
        dropIndicator_->hide();
        drop->ignore();
        return true;
    }
    const QPoint point = receiver->mapTo(this, drop->position().toPoint());
    if (!rect().contains(point) || !drop->possibleActions().testFlag(Qt::MoveAction))
    {
        dropIndicator_->hide();
        drop->ignore();
        return true;
    }
    const auto position = dropPosition(point);
    drop->setDropAction(Qt::MoveAction);
    drop->accept();
    if (event->type() == QEvent::Drop)
    {
        dropIndicator_->hide();
        emit tabDockRequested(data->source, data->page, position);
    }
    else
        showDropIndicator(position);
    return true;
}
bool WriterPane::event(QEvent *event)
{
    if (handleTabDrag(event, this))
        return true;
    return QTabWidget::event(event);
}
void WriterPane::tabInserted(int index)
{
    QTabWidget::tabInserted(index);
    emit tabsChanged();
}
void WriterPane::tabRemoved(int index)
{
    QTabWidget::tabRemoved(index);
    emit tabsChanged();
}
bool WriterPane::eventFilter(QObject *object, QEvent *event)
{
    if (auto *receiver = qobject_cast<QWidget *>(object))
        if (handleTabDrag(event, receiver))
            return true;
    if (object == tabBar())
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton &&
                !qobject_cast<QAbstractButton *>(tabBar()->childAt(mouse->position().toPoint())))
            {
                pressedPage_ = widget(tabBar()->tabAt(mouse->position().toPoint()));
                dragStart_ = mouse->position().toPoint();
            }
        }
        else if (event->type() == QEvent::MouseButtonRelease)
            pressedPage_.clear();
        else if (event->type() == QEvent::MouseMove && pressedPage_)
        {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const auto point = mouse->position().toPoint();
            if (mouse->buttons().testFlag(Qt::LeftButton) &&
                (point - dragStart_).manhattanLength() >= QApplication::startDragDistance() &&
                !tabBar()->rect().adjusted(-12, -12, 12, 12).contains(point))
            {
                auto *data = mimeDataForTab(indexOf(pressedPage_));
                const auto pixmap = tabBar()->grab(tabBar()->tabRect(indexOf(pressedPage_)));
                pressedPage_.clear();
                QMouseEvent release(QEvent::MouseButtonRelease, mouse->position(), mouse->globalPosition(),
                                    Qt::LeftButton, Qt::NoButton, mouse->modifiers());
                QApplication::sendEvent(tabBar(), &release);
                if (!data)
                    return true;
                auto *drag = new QDrag(this);
                drag->setMimeData(data);
                drag->setPixmap(pixmap);
                QPointer<WriterPane> guard(this);
                QPointer<QDrag> dragGuard(drag);
                drag->exec(Qt::MoveAction);
                if (dragGuard)
                    dragGuard->deleteLater();
                if (guard)
                    dropIndicator_->hide();
                return true;
            }
        }
    }
    if (event->type() == QEvent::Resize)
        emit layoutChanged();
    if (event->type() == QEvent::FocusIn)
    {
        emit activated(object->property("sceneId").toUuid());
        emit layoutChanged();
    }
    return QTabWidget::eventFilter(object, event);
}
void WriterPane::resizeEvent(QResizeEvent *event)
{
    QTabWidget::resizeEvent(event);
    emit layoutChanged();
}
} // namespace folimere

#include "WriterPane.moc"
