// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Manuscript.h"
#include "desktop/FormattingToolbar.h"
#include "desktop/MainWindow.h"
#include "desktop/PathsView.h"
#include "desktop/ProofingController.h"
#include "desktop/Theme.h"
#include "desktop/UiIcons.h"
#include "desktop/WindowHeader.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLockFile>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSizeGrip>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTextBlockFormat>
#include <QTextDocument>
#include <QTextEdit>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QWindow>
#include <functional>

namespace
{
class ResizeGripPainter final : public QObject
{
    Q_OBJECT
  public:
    using QObject::QObject;

  protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() != QEvent::Paint)
            return QObject::eventFilter(object, event);
        auto *grip = qobject_cast<QSizeGrip *>(object);
        if (!grip)
            return false;
        QPainter painter(grip);
        const auto colors = folimere::ThemeManager::instance().colors();
        painter.fillRect(grip->rect(), colors.chrome);
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors.muted);
        // Logical coordinates keep the six dots sharp at the current device DPI.
        const bool rtl = grip->layoutDirection() == Qt::RightToLeft;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column <= row; ++column)
            {
                const int x = rtl ? 3 + column * 4 : grip->width() - 5 - column * 4;
                painter.drawRect(x, grip->height() - 13 + row * 4, 2, 2);
            }
        return true;
    }
};
class ChapterTree final : public QTreeWidget
{
    Q_OBJECT
  protected:
    void drawBranches(QPainter *painter, const QRect &rect, const QModelIndex &index) const override
    {
        const auto colors = folimere::ThemeManager::instance().colors();
        // Qt paints a square selection in the branch gutter independently of the item.
        // Keep scene indentation quiet and give chapter disclosure targets their own radius.
        painter->fillRect(rect, colors.panel);
        if (index.parent().isValid())
            return;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const bool selected = selectionModel()->isSelected(index);
        if (selected || (underMouse() && indexAt(viewport()->mapFromGlobal(QCursor::pos())) == index))
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(selected ? colors.selection : colors.chrome);
            painter->drawRoundedRect(rect.adjusted(2, 2, -2, -2), 3, 3);
        }
        painter->setPen(
            QPen(selected ? colors.accent : colors.muted, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const bool rtl = layoutDirection() == Qt::RightToLeft;
        const QPointF center(rtl ? rect.left() + indentation() / 2.0 : rect.right() - indentation() / 2.0,
                             rect.center().y());
        QPolygonF arrow;
        if (isExpanded(index))
            arrow << center + QPointF(-4, -2) << center + QPointF(0, 2) << center + QPointF(4, -2);
        else
            arrow << center + QPointF(rtl ? 2 : -2, -4) << center + QPointF(rtl ? -2 : 2, 0)
                  << center + QPointF(rtl ? 2 : -2, 4);
        painter->drawPolyline(arrow);
        painter->restore();
    }
    bool isChapter(QPoint point) const
    {
        auto *item = itemAt(point);
        return item && !item->parent() && !item->data(0, Qt::UserRole + 1).toUuid().isNull();
    }
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && isChapter(event->position().toPoint()))
        {
            auto *item = itemAt(event->position().toPoint());
            setCurrentItem(item);
            item->setExpanded(!item->isExpanded());
            event->accept();
            return;
        }
        QTreeWidget::mousePressEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && isChapter(event->position().toPoint()))
        {
            event->accept();
            return;
        }
        QTreeWidget::mouseReleaseEvent(event);
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && isChapter(event->position().toPoint()))
        {
            event->accept();
            return;
        }
        QTreeWidget::mouseDoubleClickEvent(event);
    }
};
class ProjectSearchEdit final : public QLineEdit
{
    Q_OBJECT
  public:
    ProjectSearchEdit()
    {
        shortcut_ = new QLabel("Ctrl+K", this);
        shortcut_->setObjectName("searchShortcut");
        shortcut_->setAttribute(Qt::WA_TransparentForMouseEvents);
        shortcut_->setAccessibleName("Search shortcut Ctrl+K");
        positionShortcut();
    }

  protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLineEdit::resizeEvent(event);
        positionShortcut();
    }
    void changeEvent(QEvent *event) override
    {
        QLineEdit::changeEvent(event);
        if (shortcut_ && (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange))
            positionShortcut();
    }

  private:
    void positionShortcut()
    {
        shortcut_->adjustSize();
        const int clearSpace = style()->pixelMetric(QStyle::PM_SmallIconSize) + 8;
        shortcut_->move(width() - shortcut_->width() - clearSpace - 10, (height() - shortcut_->height()) / 2);
        setTextMargins(0, 0, shortcut_->width() + 14, 0);
    }
    QLabel *shortcut_ = nullptr;
};
QPushButton *button(const QString &text, QLayout *layout, const std::function<void()> &action)
{
    auto *b = new QPushButton(text);
    layout->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, b, action);
    return b;
}

} // namespace
namespace folimere
{
MainWindow::MainWindow()
{
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    extendedHeader_ = WindowHeader::supportsExpandedTitleBar();
    if (extendedHeader_)
    {
        auto flags = windowFlags() | Qt::ExpandedClientAreaHint | Qt::NoTitleBarBackgroundHint |
                     Qt::CustomizeWindowHint | Qt::WindowSystemMenuHint;
        flags &= ~(Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        flags.setFlag(Qt::WindowTitleHint, false);
        setWindowFlags(flags);
        // The header handles native caption clearance explicitly; do not inset
        // the whole application below the old title-bar safe area as well.
        setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
    }
#endif
    resize(1440, 1024);
    setMinimumSize(960, 650);
    setupUi();
    setupMenus();
    qApp->installEventFilter(this);
    layoutTimer_.setSingleShot(true);
    layoutTimer_.setInterval(0);
    connect(&layoutTimer_, &QTimer::timeout, this, &MainWindow::updateWritingWidths);
    for (auto *pane : {leftWriter_, rightWriter_})
        connect(pane, &WriterPane::layoutChanged, this, [this] { layoutTimer_.start(); });
    autosave_.setSingleShot(true);
    recoveryTimer_.setSingleShot(true);
    recoveryTimer_.setInterval(750);
    connect(&recoveryTimer_, &QTimer::timeout, this, [this] { writeRecovery(); });
    autosave_.setInterval(1500);
    connect(&autosave_, &QTimer::timeout, this,
            [this]
            {
                if (dirty_ && !filePath_.isEmpty() && !legacy_)
                    save();
            });
    counts_.setSingleShot(true);
    counts_.setInterval(250);
    connect(&counts_, &QTimer::timeout, this,
            [this]
            {
                updateCounts();
                if (pages_->currentIndex() == 1)
                    refreshViews();
            });
    loadProject(Project::blank());
    setupSearch();
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, &MainWindow::applyTheme);
    applyTheme();
}
MainWindow::~MainWindow()
{
    loading_ = true;
    disconnect(qApp, &QApplication::focusChanged, this, nullptr);
    delete proofing_;
    proofing_ = nullptr;
}

void MainWindow::setupUi()
{
    setStyleSheet(ThemeManager::instance().colors().stylesheet());
    auto *root = new QWidget(this);
    auto *vertical = new QVBoxLayout(root);
    vertical->setContentsMargins(0, 0, 0, 0);
    vertical->setSpacing(0);
    header_ = new WindowHeader;
    auto *top = header_->row();
    auto *brandIcon = new QLabel;
    brandIcon->setObjectName("brandIcon");
    brandIcon->setFixedSize(24, 24);
    brandIcon->setAlignment(Qt::AlignCenter);
    brandIcon->setPixmap(folimere::brandIcon(ThemeManager::instance().colors().accent).pixmap(20, 20));
    brandIcon->setAttribute(Qt::WA_TransparentForMouseEvents);
    top->addWidget(brandIcon);
    appMenu_ = new QMenuBar(header_);
    appMenu_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    top->addWidget(appMenu_, 0, Qt::AlignVCenter);
    auto *menuSeparator = new QFrame;
    menuSeparator->setObjectName("titleMenuSeparator");
    menuSeparator->setFixedSize(1, 22);
    menuSeparator->setAttribute(Qt::WA_TransparentForMouseEvents);
    top->addSpacing(8);
    top->addWidget(menuSeparator, 0, Qt::AlignVCenter);
    top->addSpacing(8);
    projectTitle_ = new ProjectNameLabel;
    top->addWidget(projectTitle_, 1);
    top->addSpacing(20);
    search_ = new ProjectSearchEdit;
    search_->setObjectName("projectSearch");
    search_->setPlaceholderText("Search project…");
    search_->setAccessibleName("Search all project scenes, writing, synopsis and notes");
    search_->setToolTip("Project search · Ctrl+K · Type at least two characters");
    search_->setMinimumWidth(210);
    search_->setMaximumWidth(320);
    search_->setClearButtonEnabled(true);
    top->addWidget(search_, 1);
    if (extendedHeader_)
        header_->installCaptionControls();
    if (extendedHeader_)
        setMenuWidget(header_);
    else
        vertical->addWidget(header_);
    formatting_ = new FormattingToolbar;
    connect(formatting_, &FormattingToolbar::inspectorToggleRequested, this,
            [this] { setInspectorVisible(!inspectorExpanded_, true); });
    boldAction_ = formatting_->boldAction();
    italicAction_ = formatting_->italicAction();
    undoAction_ = formatting_->undoAction();
    redoAction_ = formatting_->redoAction();
    views_ = new QTabBar;
    views_->setObjectName("workspaceTabs");
    views_->setExpanding(true);
    views_->addTab("Write");
    views_->addTab("Outline");
    views_->addTab("Paths");
    views_->addTab("Characters");
    views_->setAccessibleName("Workspace mode");
    views_->setUsesScrollButtons(false);
    views_->setElideMode(Qt::ElideNone);
    pathChoice_ = new QComboBox;
    pathChoice_->setObjectName("pathChoice");
    pathChoice_->setAccessibleName("Active reading path");
    pathChoice_->setToolTip("Choose the manuscript reading path");
    pathChoice_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *split = new QSplitter;
    workspaceSplit_ = split;
    split->setObjectName("workspaceSplit");
    split->setChildrenCollapsible(false);
    vertical->addWidget(split, 1);
    auto *navigation = new QWidget;
    navigation->setObjectName("manuscriptNavigation");
    auto *navigationLayout = new QVBoxLayout(navigation);
    navigationLayout->setContentsMargins(12, 18, 12, 12);
    navigationLayout->addWidget(views_);
    navigatorPages_ = new QStackedWidget;
    navigatorPages_->setObjectName("navigatorPages");
    navigationLayout->addWidget(navigatorPages_, 1);
    auto *manuscriptNav = new QWidget;
    manuscriptNav->setObjectName("manuscriptNavigatorPage");
    auto *nav = new QVBoxLayout(manuscriptNav);
    nav->setContentsMargins(0, 0, 0, 0);
    navigatorPages_->addWidget(manuscriptNav);
    nav->addSpacing(12);
    nav->addWidget(pathChoice_);
    nav->addSpacing(16);
    tree_ = new ChapterTree;
    tree_->setIndentation(28);
    tree_->setObjectName("sceneTree");
    tree_->setHeaderHidden(true);
    tree_->setMouseTracking(true);
    tree_->setTextElideMode(Qt::ElideRight);
    tree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    tree_->header()->setSectionResizeMode(QHeaderView::Stretch);
    tree_->setAccessibleName("Chapters and scenes");
    nav->addWidget(tree_, 1);
    auto *navButtons = new QHBoxLayout;
    button("Add scene", navButtons, [this] { addScene(); });
    button("Chapter", navButtons, [this] { addChapter(); });
    nav->addLayout(navButtons);
    navigation->setMinimumWidth(286);
    split->addWidget(navigation);
    pages_ = new QStackedWidget;
    auto *editorColumn = new QWidget;
    editorColumn->setObjectName("editorColumn");
    editorColumn->setMinimumWidth(320);
    auto *editorLayout = new QVBoxLayout(editorColumn);
    editorLayout->setContentsMargins(0, 0, 0, 0);
    editorLayout->setSpacing(0);
    editorLayout->addWidget(formatting_);
    editorLayout->addWidget(pages_, 1);
    split->addWidget(editorColumn);

    auto *writing = new QWidget;
    auto *write = new QVBoxLayout(writing);
    write->setContentsMargins(0, 0, 0, 0);
    writingSplit_ = new QSplitter;
    writingSplit_->setObjectName("writingSplit");
    leftWriter_ = new WriterPane;
    leftWriter_->setObjectName("leftWriter");
    rightWriter_ = new WriterPane;
    rightWriter_->setObjectName("rightWriter");
    writingSplit_->addWidget(leftWriter_);
    writingSplit_->addWidget(rightWriter_);
    rightWriter_->hide();
    activeWriter_ = leftWriter_;
    write->addWidget(writingSplit_, 1);
    pages_->addWidget(writing);
    for (auto *pane : {leftWriter_, rightWriter_})
    {
        connect(pane, &WriterPane::zoomRequested, this,
                [this](int steps) { setEditorZoom(editorZoom_ + steps * 10); });
        connect(pane, &WriterPane::tabDockRequested, this,
                [this, pane](WriterPane *source, QWidget *page, int position)
                { dockDocumentTab(source, page, pane, position); });
        connect(pane, &WriterPane::tabsChanged, this,
                [this]
                {
                    if (!loading_)
                        QTimer::singleShot(0, this, &MainWindow::normalizeWriterPanes);
                });
        connect(pane, &WriterPane::formatChanged, this, &MainWindow::updateFormattingActions);
        connect(pane, &WriterPane::activated, this,
                [this, pane](QUuid id)
                {
                    activeWriter_ = pane;
                    if (!loading_)
                        selectScene(id);
                });
    }

    auto *outlinePage = new QWidget;
    auto *out = new QVBoxLayout(outlinePage);
    out->setContentsMargins(24, 18, 24, 12);
    auto *outHeader = new QHBoxLayout;
    auto *outTitle = new QLabel("Outline");
    outTitle->setObjectName("heading");
    outHeader->addWidget(outTitle);
    outHeader->addStretch();
    button("Add scene", outHeader, [this] { addScene(); })->setObjectName("primary");
    out->addLayout(outHeader);
    auto *scope = new QLabel("Reordering changes only the selected reading path.");
    scope->setObjectName("muted");
    out->addWidget(scope);
    outline_ = new QTreeWidget;
    outline_->setObjectName("outline");
    outline_->setHeaderLabels({"Scene", "Synopsis", "Status", "Words"});
    outline_->setSelectionMode(QAbstractItemView::SingleSelection);
    outline_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    outline_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    outline_->setColumnWidth(2, 85);
    outline_->setColumnWidth(3, 65);
    outline_->setWordWrap(true);
    out->addWidget(outline_, 1);
    auto *outButtons = new QHBoxLayout;
    button("Move up", outButtons, [this] { moveScene(-1); });
    button("Move down", outButtons, [this] { moveScene(1); });
    button("Open in Write", outButtons,
           [this]
           {
               setView(0);
               selectScene(selected_, true);
           });
    outButtons->addStretch();
    out->addLayout(outButtons);
    pages_->addWidget(outlinePage);

    auto *pathsPage = new QWidget;
    auto *paths = new QVBoxLayout(pathsPage);
    paths->setContentsMargins(24, 18, 24, 12);
    auto *pathsHeader = new QHBoxLayout;
    auto *pathsTitle = new QLabel("Paths");
    pathsTitle->setObjectName("heading");
    pathsHeader->addWidget(pathsTitle);
    pathsHeader->addStretch();
    button("Create alternate path", pathsHeader, [this] { alternatePath(); })->setObjectName("primary");
    paths->addLayout(pathsHeader);
    auto *explain =
        new QLabel("Selected route highlighted · Other connections dashed · Shared scenes appear once");
    explain->setObjectName("muted");
    explain->setWordWrap(true);
    paths->addWidget(explain);
    graph_ = new PathsView;
    paths->addWidget(graph_, 1);
    auto *zoom = new QHBoxLayout;
    button("Rename path", zoom, [this] { renamePath(); });
    zoom->addStretch();
    button("Zoom out", zoom, [this] { graph_->scale(0.8, 0.8); });
    button("Zoom in", zoom, [this] { graph_->scale(1.25, 1.25); });
    button("Fit", zoom, [this] { graph_->fit(); });
    paths->addLayout(zoom);
    pages_->addWidget(pathsPage);

    inspectorShell_ = new QWidget;
    inspectorShell_->setObjectName("inspectorShell");
    auto *shell = new QHBoxLayout(inspectorShell_);
    shell->setContentsMargins(0, 0, 0, 0);
    shell->setSpacing(0);
    auto *edge = new QVBoxLayout;
    edge->setContentsMargins(0, 0, 0, 0);
    edge->addStretch();
    inspectorCollapse_ = new QPushButton;
    inspectorCollapse_->setObjectName("collapseInspector");
    inspectorCollapse_->setFixedSize(18, 88);
    inspectorCollapse_->setIconSize(QSize(12, 12));
    inspectorCollapse_->setAccessibleName("Collapse inspector");
    inspectorCollapse_->setToolTip("Collapse inspector");
    edge->addWidget(inspectorCollapse_);
    edge->addStretch();
    shell->addLayout(edge);
    inspector_ = new QWidget;
    inspector_->setObjectName("sceneInspector");
    shell->addWidget(inspector_, 1);
    connect(inspectorCollapse_, &QPushButton::clicked, this,
            [this] { setInspectorVisible(!inspectorExpanded_, true); });
    inspector_->setMinimumWidth(245);
    auto *inspectorLayout = new QVBoxLayout(inspector_);
    inspectorLayout->setContentsMargins(0, 0, 0, 0);
    inspectorTabs_ = new QTabBar;
    inspectorTabs_->setObjectName("inspectorTabs");
    inspectorTabs_->addTab("Scene");
    inspectorTabs_->addTab("Notes");
    inspectorLayout->addWidget(inspectorTabs_);
    auto *inspectorPages = new QStackedWidget;
    inspectorLayout->addWidget(inspectorPages, 1);
    auto *sceneDetails = new QWidget;
    sceneDetails->setObjectName("sceneDetails");
    sceneDetails->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *sceneScroll = new QScrollArea;
    sceneScroll->setObjectName("sceneInspectorScroll");
    sceneScroll->setWidgetResizable(true);
    sceneScroll->setFrameShape(QFrame::NoFrame);
    sceneScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sceneScroll->setWidget(sceneDetails);
    inspectorPages->addWidget(sceneScroll);
    connect(inspectorTabs_, &QTabBar::currentChanged, inspectorPages, &QStackedWidget::setCurrentIndex);
    auto *ins = new QVBoxLayout(sceneDetails);
    ins->setContentsMargins(20, 20, 20, 18);

    auto *titleLabel = new QLabel("Title (required)");
    ins->addWidget(titleLabel);
    title_ = new QLineEdit;
    title_->setObjectName("sceneTitle");
    title_->setAccessibleName("Scene title");
    titleLabel->setBuddy(title_);
    ins->addWidget(title_);
    ins->addSpacing(12);
    auto *synopsisLabel = new QLabel("Synopsis");
    ins->addWidget(synopsisLabel);
    synopsis_ = new QPlainTextEdit;
    synopsis_->setObjectName("sceneSynopsis");
    synopsis_->setAccessibleName("Scene synopsis");
    synopsisLabel->setBuddy(synopsis_);
    synopsis_->setMaximumHeight(145);
    ins->addWidget(synopsis_);
    auto *form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    draftStatus_ = new QComboBox;
    draftStatus_->addItems({"Planned", "Draft", "Revised"});
    draftStatus_->setAccessibleName("Scene status");
    form->addRow("Status", draftStatus_);
    chapterChoice_ = new QComboBox;
    chapterChoice_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    chapterChoice_->setMinimumContentsLength(8);
    chapterChoice_->setAccessibleName("Chapter in selected path");
    form->addRow("Chapter", chapterChoice_);
    positionLabel_ = new QLabel;
    sceneWordCount_ = new QLabel;
    form->addRow("Position in chapter", positionLabel_);
    form->addRow("Word count", sceneWordCount_);
    ins->addLayout(form);
    membership_ = new QLabel;
    membership_->setTextFormat(Qt::PlainText);
    membership_->setWordWrap(true);
    membership_->setObjectName("muted");
    ins->addWidget(membership_);
    ins->addSpacing(12);
    ins->addWidget(new QLabel("Characters in this scene"));
    sceneCast_ = new QListWidget;
    sceneCast_->setObjectName("sceneCast");
    sceneCast_->setAccessibleName("Scene cast; check to link, activate to open profile");
    sceneCast_->setMinimumHeight(80);
    sceneCast_->setMaximumHeight(150);
    ins->addWidget(sceneCast_);
    ins->addSpacing(12);
    ins->addWidget(new QLabel("Scene notes"));
    notes_ = new QPlainTextEdit;
    notes_->setObjectName("sceneNotes");
    notes_->setAccessibleName("Private scene notes");
    notes_->setMinimumHeight(120);
    notes_->setMaximumHeight(180);
    auto *sceneNotesLayout = new QVBoxLayout;
    sceneNotesLayout->setContentsMargins(0, 0, 0, 0);
    sceneNotesLayout->addWidget(notes_);
    ins->addLayout(sceneNotesLayout);
    ins->addStretch(1);
    auto *notesPage = new QWidget;
    auto *notesLayout = new QVBoxLayout(notesPage);
    notesLayout->setContentsMargins(20, 20, 20, 18);
    notesLayout->addWidget(new QLabel("Private scene notes"));
    notesPage->setObjectName("inspectorNotes");
    connect(inspectorTabs_, &QTabBar::currentChanged, this,
            [this, sceneNotesLayout, notesLayout](int index)
            {
                if (index == 1)
                {
                    notes_->setMaximumHeight(QWIDGETSIZE_MAX);
                    notesLayout->addWidget(notes_, 1);
                    notes_->setFocus();
                }
                else
                {
                    notes_->setMaximumHeight(180);
                    sceneNotesLayout->addWidget(notes_);
                }
                notes_->show();
            });
    inspectorPages->addWidget(notesPage);
    split->addWidget(inspectorShell_);
    split->setSizes({310, 800, 330});
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 2);
    split->setStretchFactor(2, 1);
    setCentralWidget(root);
    status_ = new QLabel;
    status_->setObjectName("saveStatus");
    status_->setWordWrap(false);
    status_->setTextFormat(Qt::PlainText);
    status_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->setSizeGripEnabled(true);
    if (auto *grip = statusBar()->findChild<QSizeGrip *>())
    {
        grip->setObjectName("statusResizeGrip");
        grip->installEventFilter(new ResizeGripPainter(grip));
    }
    statusBar()->addWidget(status_, 1);
    status_->setAccessibleName("Project save status");
    saveActionButton_ = new QPushButton("Save project…");
    saveActionButton_->setObjectName("statusSaveAction");
    saveActionButton_->setAutoDefault(false);
    statusBar()->addPermanentWidget(saveActionButton_);
    connect(saveActionButton_, &QPushButton::clicked, this, [this] { save(true); });
    saveDetailsButton_ = new QPushButton("Details…");
    saveDetailsButton_->setObjectName("saveFailureDetails");
    saveDetailsButton_->setAutoDefault(false);
    saveDetailsButton_->hide();
    statusBar()->addPermanentWidget(saveDetailsButton_);
    connect(saveDetailsButton_, &QPushButton::clicked, this,
            [this]
            {
                fileProblem("Save failed",
                            "Your writing is still in memory. Choose Save As to save a separate copy.",
                            lastSaveError_);
            });
    countLabel_ = new QLabel;
    countLabel_->setTextFormat(Qt::PlainText);
    statusBar()->addPermanentWidget(countLabel_);
    connect(views_, &QTabBar::currentChanged, this, &MainWindow::setView);
    connect(views_, &QTabBar::tabBarClicked, this,
            [this](int index)
            {
                if (index == 3 && views_->currentIndex() == 3)
                    setLibrarySection(1);
            });
    connect(pathChoice_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int index)
            {
                if (loading_ || index < 0)
                    return;
                pathId_ = pathChoice_->itemData(index).toUuid();
                const auto *p = project_.path(pathId_);
                if (!p)
                    return;
                bool found = false;
                for (const auto &o : p->scenes)
                    if (o.scene == selected_)
                        found = true;
                if (!found)
                    selected_ = p->scenes.isEmpty() ? QUuid{} : p->scenes.first().scene;
                // Tabs may still contain scenes outside this route; keep them as explicit references.
                rebuildNavigation();
                updateInspector();
                refreshViews();
                updateCounts();
                if (!selected_.isNull() && pages_->currentIndex() == 0)
                    selectScene(selected_, true);
            });
    connect(tree_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem *item, QTreeWidgetItem *)
            {
                if (item && !loading_)
                {
                    const auto id = item->data(0, Qt::UserRole).toUuid();
                    if (!id.isNull())
                        selectScene(id, pages_->currentIndex() == 0);
                }
            });
    connect(tree_, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem *item, int)
            {
                const auto id = item->data(0, Qt::UserRole).toUuid();
                if (!id.isNull())
                    selectScene(id, pages_->currentIndex() == 0);
            });
    connect(tree_, &QTreeWidget::itemActivated, this,
            [this](QTreeWidgetItem *item, int)
            {
                const auto id = item->data(0, Qt::UserRole).toUuid();
                if (id.isNull())
                    item->setExpanded(!item->isExpanded());
                else
                {
                    setView(0);
                    selectScene(id, true);
                    if (activeEditor())
                        activeEditor()->setFocus();
                }
            });
    connect(title_, &QLineEdit::editingFinished, this,
            [this]
            {
                if (title_->text().trimmed().isEmpty())
                {
                    title_->setToolTip(
                        "Enter a scene title. The previous title is kept until a valid title is entered.");
                    title_->setAccessibleDescription(title_->toolTip());
                    statusBar()->showMessage(
                        "Scene title cannot be blank. Enter a title; the previous title is still saved.",
                        8000);
                }
            });
    connect(outline_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem *item, QTreeWidgetItem *)
            {
                if (item && !loading_)
                {
                    const auto id = item->data(0, Qt::UserRole).toUuid();
                    if (!id.isNull())
                        selectScene(id);
                }
            });
    connect(outline_, &QTreeWidget::itemActivated, this,
            [this](QTreeWidgetItem *item, int)
            {
                const auto id = item->data(0, Qt::UserRole).toUuid();
                if (!id.isNull())
                {
                    setView(0);
                    selectScene(id, true);
                    if (activeEditor())
                        activeEditor()->setFocus();
                }
            });
    connect(graph_, &PathsView::sceneSelected, this, [this](QUuid id) { selectScene(id); });
    connect(graph_, &PathsView::sceneOpened, this,
            [this](QUuid id)
            {
                setView(0);
                selectScene(id, true);
            });
    connect(title_, &QLineEdit::textEdited, this,
            [this](const QString &text)
            {
                if (loading_)
                    return;
                auto *s = project_.scene(selected_);
                if (!s || text.trimmed().isEmpty())
                    return;
                title_->setToolTip({});
                title_->setAccessibleDescription({});
                s->title = text;
                leftWriter_->renameScene(s->id, text);
                rightWriter_->renameScene(s->id, text);

                changed();
                rebuildNavigation();
                refreshViews();
            });
    connect(synopsis_, &QPlainTextEdit::textChanged, this,
            [this]
            {
                if (!loading_)
                    if (auto *s = project_.scene(selected_))
                    {
                        s->synopsis = synopsis_->toPlainText();
                        counts_.start();
                        changed();
                    }
            });
    connect(notes_, &QPlainTextEdit::textChanged, this,
            [this]
            {
                if (!loading_)
                    if (auto *s = project_.scene(selected_))
                    {
                        s->notes = notes_->toPlainText();
                        changed();
                    }
            });
    connect(draftStatus_, &QComboBox::currentTextChanged, this,
            [this](const QString &text)
            {
                if (!loading_)
                    if (auto *s = project_.scene(selected_))
                    {
                        s->status = text;
                        changed();
                        refreshViews();
                    }
            });
    connect(chapterChoice_, qOverload<int>(&QComboBox::activated), this, [this] { assignChapter(); });
    setupCharacters();
    proofing_ = new ProofingController(this, inspectorPages);
}

} // namespace folimere

#include "MainWindowUi.moc"
