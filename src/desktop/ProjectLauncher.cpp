// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/ProjectLauncher.h"
#include "application/ProjectLibrary.h"
#include "desktop/Theme.h"
#include "desktop/UiIcons.h"
#include "storage/RecoveryStore.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QStackedWidget>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTabBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

static void initializeLauncherArt()
{
    Q_INIT_RESOURCE(launcher_art);
}

namespace folimere
{
namespace
{
constexpr int PathRole = Qt::UserRole;
constexpr int ExistsRole = Qt::UserRole + 1;
constexpr int FolderRole = Qt::UserRole + 2;

class Banner final : public QWidget
{
    Q_OBJECT
  public:
    explicit Banner(QWidget *parent) : QWidget(parent)
    {
        setFixedHeight(180);
    }

  protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QIcon art(":/brand/startup-banner.svg");
        const auto size = QSize(1600, 360).scaled(this->size(), Qt::KeepAspectRatioByExpanding);
        const auto image = art.pixmap(size, devicePixelRatioF());
        const QRect target((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(),
                           size.height());
        painter.drawPixmap(target, image);
    }
};
class ProjectRowDelegate final : public QStyledItemDelegate
{
    Q_OBJECT
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        if (index.column() != 0 || index.data(PathRole).toString().isEmpty())
        {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem background(option);
        initStyleOption(&background, index);
        background.text.clear();
        background.icon = QIcon();
        const auto *style = option.widget ? option.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &background, painter, option.widget);
        painter->save();
        const auto colors = ThemeManager::instance().colors();
        const bool selectedRow = option.state.testFlag(QStyle::State_Selected);
        const auto area = option.rect.adjusted(8, 6, -12, -6);
        const auto icon = brandIcon(selectedRow ? colors.selectedText : colors.accent);
        icon.paint(painter, QRect(area.left(), area.center().y() - 10, 20, 20));
        const auto text = area.adjusted(30, 0, 0, 0);
        painter->setFont(option.font);
        painter->setPen(selectedRow ? colors.selectedText : colors.text);
        const int line = option.fontMetrics.height();
        painter->drawText(
            QRect(text.left(), text.top(), text.width(), line), Qt::AlignLeft | Qt::AlignVCenter,
            option.fontMetrics.elidedText(index.data().toString(), Qt::ElideRight, text.width()));
        painter->setPen(selectedRow ? colors.selectedText
                                    : (index.data(ExistsRole).toBool() ? colors.muted : colors.accent));
        const auto folder = index.data(FolderRole).toString();
        painter->drawText(QRect(text.left(), text.bottom() - line + 1, text.width(), line),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          option.fontMetrics.elidedText(folder, Qt::ElideMiddle, text.width()));
        painter->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const auto project = index.siblingAtColumn(0);
        const int height = project.data(PathRole).toString().isEmpty() ? option.fontMetrics.height() + 12
                                                                       : option.fontMetrics.height() * 2 + 16;
        if (index.column() == 1)
        {
            auto size = QStyledItemDelegate::sizeHint(option, index);
            size.setWidth(qMax(size.width(), option.fontMetrics.horizontalAdvance(index.data().toString())) +
                          24);
            size.setHeight(height);
            return size;
        }
        return QSize(100, height);
    }
};
} // namespace

ProjectLauncher::ProjectLauncher(QWidget *parent) : QDialog(parent)
{
    setObjectName("projectLauncher");
    setWindowTitle("Folimere — Projects");
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    initializeLauncherArt();
    resize(800, 650);
    setMinimumSize(640, 590);
    applyTheme();
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, &ProjectLauncher::applyTheme);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 16);
    layout->setSpacing(12);
    auto *banner = new Banner(this);
    auto *branding = new QHBoxLayout(banner);
    branding->setContentsMargins(30, 0, 30, 0);
    auto *mark = new QLabel;
    mark->setObjectName("launcherBannerMark");
    mark->setPixmap(brandIcon(QColor("#F5F1E8")).pixmap(40, 40));
    branding->addWidget(mark);
    auto *title = new QLabel("Folimere");
    title->setStyleSheet("font-size:32px; font-weight:600; color:#f5f1e8;");
    branding->addWidget(title);
    branding->addStretch();
    layout->addWidget(banner);
    auto *body = new QWidget;
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(28, 0, 28, 0);
    bodyLayout->setSpacing(12);
    layout->addWidget(body, 1);
    auto *tabs = new QTabBar;
    tabs->setObjectName("launcherTabs");
    tabs->addTab("Recent projects");
    tabs->addTab("Get started");
    tabs->setExpanding(false);
    bodyLayout->addWidget(tabs);
    auto *actions = new QHBoxLayout;
    auto *create = new QPushButton("New project…");
    create->setObjectName("launcherNew");
    create->setAutoDefault(true);
    auto *browseButton = new QPushButton("Open project…");
    browseButton->setObjectName("launcherBrowse");
    browseButton->setAutoDefault(true);
    actions->addWidget(create);
    actions->addWidget(browseButton);
    actions->addStretch();

    connect(create, &QPushButton::clicked, this, &ProjectLauncher::createProject);
    connect(browseButton, &QPushButton::clicked, this, [this] { browse(); });
    recovery_ = new QPushButton;
    recovery_->setObjectName("launcherRecovery");
    recovery_->setAutoDefault(true);
    bodyLayout->addWidget(recovery_);
    connect(recovery_, &QPushButton::clicked, this,
            [this]
            {
                request_ = Request::Recovery;
                accept();
            });
    projects_ = new QTreeWidget;
    projects_->setObjectName("launcherProjects");
    projects_->setAccessibleName("Existing and recent projects");
    projects_->setColumnCount(2);
    projects_->setHeaderLabels({"Project", "Modified"});
    projects_->setHeaderHidden(true);
    projects_->setRootIsDecorated(true);
    projects_->setIndentation(18);
    projects_->setSelectionBehavior(QAbstractItemView::SelectRows);
    projects_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    projects_->setTextElideMode(Qt::ElideMiddle);
    projects_->setItemDelegate(new ProjectRowDelegate(projects_));
    projects_->header()->setStretchLastSection(false);
    projects_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    projects_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    pages_ = new QStackedWidget;
    pages_->setObjectName("launcherPages");
    pages_->addWidget(projects_);
    auto *empty = new QWidget;
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setContentsMargins(0, 10, 0, 10);
    emptyLayout->addStretch();
    auto *book = new QLabel;
    book->setObjectName("launcherEmptyMark");
    book->setPixmap(brandIcon(ThemeManager::instance().colors().accent).pixmap(56, 56));
    book->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(book);
    auto *headline = new QLabel("A first line. A thousand possibilities.");
    headline->setObjectName("launcherEmptyTitle");
    headline->setWordWrap(true);
    headline->setAlignment(Qt::AlignCenter);
    headline->setStyleSheet("font-size:24px; font-weight:600;");
    emptyLayout->addWidget(headline);
    auto *hint = new QLabel("Create a project, or open a story already in progress.");
    hint->setWordWrap(true);
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("font-size:14px;");
    emptyLayout->addWidget(hint);
    emptyLayout->addStretch();
    pages_->addWidget(empty);
    bodyLayout->addWidget(pages_, 1);
    actions->insertStretch(0);
    connect(tabs, &QTabBar::currentChanged, this,
            [this](int tab)
            {
                pages_->setCurrentIndex(tab == 1 || projects_->topLevelItemCount() == 0 ? 1 : 0);
                open_->setVisible(tab == 0 && projects_->topLevelItemCount() > 0);
                findChild<QToolButton *>("launcherManage")
                    ->setVisible(tab == 0 && projects_->topLevelItemCount() > 0);
            });
    auto *row = new QHBoxLayout;
    open_ = new QPushButton("Open");
    open_->setObjectName("launcherOpen");
    open_->setDefault(true);
    locate_ = new QPushButton("Locate…");
    locate_->setObjectName("launcherLocate");
    locate_->setAutoDefault(true);
    auto *forget = new QPushButton("Remove from list");
    forget->setObjectName("launcherForget");
    forget->setAutoDefault(true);
    forget->setEnabled(false);
    forget->setToolTip("Remove this entry; the project file stays on disk.");
    row->addWidget(open_);
    auto *manage = new QToolButton;
    manage->setObjectName("launcherManage");
    manage->setText("•••");
    manage->setAccessibleName("Selected project options");
    manage->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(manage);
    auto *locateAction = menu->addAction("Locate missing project…", locate_, &QPushButton::click);
    auto *forgetAction = menu->addAction("Remove from list", forget, &QPushButton::click);
    connect(menu, &QMenu::aboutToShow, this,
            [this, locateAction, forgetAction, forget]
            {
                locateAction->setEnabled(locate_->isEnabled());
                forgetAction->setEnabled(forget->isEnabled());
            });
    manage->setMenu(menu);
    locate_->setParent(this);
    forget->setParent(this);
    locate_->hide();
    forget->hide();
    row->addWidget(manage);
    row->addStretch();
    bodyLayout->addLayout(row);
    connect(open_, &QPushButton::clicked, this, &ProjectLauncher::openSelected);
    connect(locate_, &QPushButton::clicked, this, [this] { browse(true); });
    connect(projects_, &QTreeWidget::itemActivated, this, [this] { openSelected(); });
    connect(projects_, &QTreeWidget::currentItemChanged, this,
            [this, forget]
            {
                const auto *item = projects_->currentItem();
                open_->setEnabled(item && !item->data(0, PathRole).toString().isEmpty() &&
                                  item->data(0, ExistsRole).toBool());
                locate_->setEnabled(item && !item->data(0, PathRole).toString().isEmpty() &&
                                    !item->data(0, ExistsRole).toBool());
                forget->setEnabled(item && !item->data(0, PathRole).toString().isEmpty());
            });
    connect(forget, &QPushButton::clicked, this,
            [this]
            {
                if (!projects_->currentItem())
                    return;
                const bool saved =
                    ProjectLibrary::forget(projects_->currentItem()->data(0, PathRole).toString());
                refresh();
                message_->setText(saved ? "Removed from this list. The file was kept on disk."
                                        : "The list preference could not be saved.");
            });
    folder_ = new QLabel;
    folder_->setTextFormat(Qt::PlainText);
    folder_->setWordWrap(true);
    folder_->setStyleSheet("font-size:11px;");
    auto *footer = new QHBoxLayout;
    auto *choose = new QPushButton("Change…");
    choose->setObjectName("launcherFolder");
    choose->setAutoDefault(true);
    auto *tutorial = new QPushButton("Try the tutorial");
    tutorial->setObjectName("launcherTutorial");
    tutorial->setAutoDefault(true);
    auto *reload = new QPushButton("Refresh");
    reload->setObjectName("launcherRefresh");
    reload->setAutoDefault(true);
    footer->setContentsMargins(28, 0, 28, 0);
    footer->addWidget(tutorial);
    footer->addWidget(folder_, 1);
    footer->addWidget(choose);
    footer->addWidget(reload);
    actions->setContentsMargins(28, 0, 28, 0);
    layout->addLayout(actions);
    layout->addLayout(footer);
    connect(reload, &QPushButton::clicked, this, &ProjectLauncher::refresh);
    connect(choose, &QPushButton::clicked, this,
            [this]
            {
                const auto path = QFileDialog::getExistingDirectory(this, "Choose projects folder",
                                                                    ProjectLibrary::folder());
                if (path.isEmpty())
                    return;
                const bool saved = ProjectLibrary::setFolder(path);
                refresh();
                if (!saved)
                    message_->setText("Folder selected, but the preference could not be saved.");
            });
    connect(tutorial, &QPushButton::clicked, this,
            [this]
            {
                request_ = Request::Tutorial;
                accept();
            });
    message_ = new QLabel;
    message_->setObjectName("launcherMessage");
    message_->setTextFormat(Qt::PlainText);
    message_->setWordWrap(true);
    bodyLayout->addWidget(message_);
    refresh();
    if (projects_->topLevelItemCount())
        projects_->setFocus();
    else
        create->setFocus();
}
void ProjectLauncher::applyTheme()
{
    const auto colors = ThemeManager::instance().colors();
    setPalette(colors.palette());
    if (auto *emptyMark = findChild<QLabel *>("launcherEmptyMark"))
        emptyMark->setPixmap(brandIcon(colors.accent).pixmap(56, 56));
    const QString focusBorder = colors.highContrast ? "2px solid $accent; outline:2px solid $accent;" : "1px solid $accent;";
    const QString primaryStyle = colors.highContrast
                                     ? "background:$selection; color:$selectedText; border:2px solid $accent;"
                                     : "background:$accent; color:$background; border:1px solid $accent;";
    const QString tabStyle =
        colors.highContrast
            ? "QDialog#projectLauncher QTabBar::tab { background:$chrome; color:$text; padding:12px 18px; border:1px solid $border; }"
              "QDialog#projectLauncher QTabBar::tab:selected { background:$selection; color:$selectedText; border:2px solid $accent; }"
            : "QDialog#projectLauncher QTabBar::tab { background:transparent; color:$muted; padding:12px 18px; border:0; border-bottom:3px solid transparent; }"
              "QDialog#projectLauncher QTabBar::tab:selected { color:$text; border-bottom-color:$accent; }";
    QString css = colors.stylesheet() + QStringLiteral(R"(
        QDialog#projectLauncher { background:$background; color:$text; }
        QDialog#projectLauncher QLabel { color:$text; background:transparent; }
        QDialog#projectLauncher QPushButton { background:$panel; color:$text;
            border:1px solid $border; border-radius:3px; padding:8px 14px; }
        QDialog#projectLauncher QPushButton:hover { background:$selection; color:$selectedText; border:1px solid $accent; }
        QDialog#projectLauncher QPushButton:focus { border:%1 }
        QDialog#projectLauncher QPushButton:disabled { color:$muted; border-color:$border; }
        QDialog#projectLauncher QPushButton#launcherNew,
        QDialog#projectLauncher QPushButton#launcherOpen { %2 }
        QDialog#projectLauncher QTreeWidget { background:$panel; color:$text; border:1px solid $border; border-radius:3px; outline:0; }
        QDialog#projectLauncher QTreeWidget::item { border:0; }
        QDialog#projectLauncher QTreeWidget::item:hover { background:$chrome; }
        QDialog#projectLauncher QTreeWidget::item:selected { background:$selection; color:$selectedText; border:1px solid $accent; }
        %3
        QDialog#projectLauncher QToolButton { color:$text; background:transparent; border:%4; padding:8px; }
        QToolButton#launcherManage::menu-indicator { image:none; width:0; height:0; }
    )")
                                            .arg(focusBorder, primaryStyle, tabStyle,
                                                 colors.highContrast ? "1px solid $border" : "0");
    const QList<QPair<QString, QColor>> values{{"selectedText", colors.selectedText},
                                               {"background", colors.background},
                                               {"selection", colors.selection},
                                               {"chrome", colors.chrome},
                                               {"panel", colors.panel},
                                               {"border", colors.border},
                                               {"accent", colors.accent},
                                               {"muted", colors.muted},
                                               {"text", colors.text}};
    for (const auto &val : values)
        css.replace("$" + val.first, val.second.name());
    setStyleSheet(css);
}
void ProjectLauncher::refresh()
{
    const auto checkpoints = RecoveryStore::available(RecoveryStore::directory());
    recovery_->setVisible(!checkpoints.isEmpty());
    recovery_->setText(QString("Recover interrupted session… (%1)").arg(checkpoints.size()));
    const auto selected =
        projects_->currentItem() ? projects_->currentItem()->data(0, PathRole).toString() : QString();
    QSet<QString> collapsed;
    for (int i = 0; i < projects_->topLevelItemCount(); ++i)
        if (!projects_->topLevelItem(i)->isExpanded())
            collapsed.insert(projects_->topLevelItem(i)->text(0));
    projects_->clear();
    auto entries = ProjectLibrary::entries();
    std::stable_sort(entries.begin(), entries.end(),
                     [](const auto &a, const auto &b)
                     {
                         if (a.exists != b.exists)
                             return a.exists;
                         return a.modified > b.modified;
                     });
    const auto today = QDate::currentDate();
    const auto weekStart = today.addDays(1 - today.dayOfWeek());
    QTreeWidgetItem *groups[5] = {};
    const QStringList names{"Today", "This week", "This month", "Older", "Missing files"};
    QTreeWidgetItem *first = nullptr, *restored = nullptr;
    for (const auto &entry : entries)
    {
        const auto date = entry.modified.toLocalTime().date();
        const int bucket = !entry.exists                                                  ? 4
                           : date >= today                                                ? 0
                           : date >= weekStart                                            ? 1
                           : date.year() == today.year() && date.month() == today.month() ? 2
                                                                                          : 3;
        if (!groups[bucket])
        {
            auto *group = new QTreeWidgetItem(projects_, {names[bucket]});
            group->setFlags(Qt::ItemIsEnabled);
            group->setFirstColumnSpanned(true);
            auto font = group->font(0);
            font.setBold(true);
            group->setFont(0, font);
            group->setExpanded(!collapsed.contains(names[bucket]));
            groups[bucket] = group;
        }
        const auto timestamp = entry.exists
                                   ? QLocale().toString(entry.modified.toLocalTime(), QLocale::ShortFormat)
                                   : QString("Missing");
        auto *item = new QTreeWidgetItem(groups[bucket], {entry.name, timestamp});
        item->setData(0, PathRole, entry.path);
        item->setData(0, ExistsRole, entry.exists);
        item->setData(0, FolderRole,
                      entry.exists ? QDir::toNativeSeparators(QFileInfo(entry.path).absolutePath())
                                   : "File moved or unavailable — locate it to continue");
        const auto colors = ThemeManager::instance().colors();
        item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        item->setForeground(1, entry.exists ? colors.muted : colors.accent);
        item->setToolTip(0, QDir::toNativeSeparators(entry.path));
        item->setToolTip(1, entry.exists ? "Modified " + timestamp : "Locate the file or remove this entry");
        item->setData(0, Qt::AccessibleTextRole, entry.name + ". " + entry.path + ". " + timestamp);
        if (!first && groups[bucket]->isExpanded())
            first = item;
        if (entry.path == selected && groups[bucket]->isExpanded())
            restored = item;
    }
    projects_->setCurrentItem(restored ? restored : first);
    if (!first)
    {
        open_->setEnabled(false);
        locate_->setEnabled(false);
    }
    const bool showProjects =
        projects_->topLevelItemCount() && findChild<QTabBar *>("launcherTabs")->currentIndex() == 0;
    pages_->setCurrentIndex(showProjects ? 0 : 1);
    open_->setVisible(showProjects);
    if (auto *manage = findChild<QToolButton *>("launcherManage"))
        manage->setVisible(showProjects);
    folder_->setText("Projects folder: " + QDir::toNativeSeparators(ProjectLibrary::folder()));
    folder_->setToolTip(ProjectLibrary::folder());
    message_->clear();
}
void ProjectLauncher::selectPath(const QString &path)
{
    selectedPath_ = QFileInfo(path).absoluteFilePath();
    request_ = Request::Open;
    accept();
}
void ProjectLauncher::openSelected()
{
    if (!projects_->currentItem() || projects_->currentItem()->data(0, PathRole).toString().isEmpty())
        return;
    if (!projects_->currentItem()->data(0, ExistsRole).toBool())
    {
        browse(true);
        return;
    }
    selectPath(projects_->currentItem()->data(0, PathRole).toString());
}
void ProjectLauncher::browse(bool relocate)
{
    const auto path = QFileDialog::getOpenFileName(this, "Open Folimere project", ProjectLibrary::folder(),
                                                   "Folimere project (*.folimere)");
    if (path.isEmpty())
        return;
    if (relocate && projects_->currentItem())
        relocatedFrom_ = projects_->currentItem()->data(0, PathRole).toString();
    selectPath(path);
}
void ProjectLauncher::createProject()
{
    QDialog dialog(this);
    dialog.setObjectName("launcherCreateDialog");
    dialog.setWindowTitle("New project");
    dialog.resize(580, 240);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *name = new QLineEdit;
    name->setObjectName("newProjectName");
    name->setAccessibleName("Project name");
    name->setPlaceholderText("Name your story");
    auto *file = new QLineEdit;
    file->setObjectName("newProjectFile");
    file->setAccessibleName("Project file location");
    form->addRow("Project name", name);
    form->addRow("Project file", file);
    layout->addLayout(form);
    auto *browseButton = new QPushButton("Choose file location…");
    browseButton->setAutoDefault(false);
    layout->addWidget(browseButton);
    auto *hint = new QLabel("Enter a name. A new project file will be created before the editor opens.");
    hint->setWordWrap(true);
    hint->setTextFormat(Qt::PlainText);
    hint->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(hint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Create project");
    buttons->button(QDialogButtonBox::Save)->setObjectName("createProject");
    buttons->button(QDialogButtonBox::Save)->setDefault(true);
    layout->addWidget(buttons);
    bool customFile = false;
    const auto target = [file]
    {
        auto path = file->text().trimmed();
        if (path.isEmpty())
            return QString();
        if (!path.endsWith(".folimere", Qt::CaseInsensitive))
            path += ".folimere";
        return QFileInfo(path).isAbsolute() ? QDir::cleanPath(path)
                                            : QDir(ProjectLibrary::folder()).absoluteFilePath(path);
    };
    const auto validate = [name, file, hint, buttons, target]
    {
        const bool exists = !file->text().trimmed().isEmpty() && QFileInfo::exists(target());
        buttons->button(QDialogButtonBox::Save)
            ->setEnabled(!name->text().trimmed().isEmpty() && !file->text().trimmed().isEmpty() && !exists);
        hint->setText(
            exists ? "That file exists. Choose a different filename; New project never replaces a file."
                   : "Create saves a new project, then opens its writing workspace.");
    };
    connect(name, &QLineEdit::textChanged, &dialog,
            [&, validate]
            {
                if (!customFile)
                {
                    auto base = name->text().trimmed();
                    base.replace(QRegularExpression(R"([<>:"/\\|?*\x00-\x1F])"), "_");
                    base.remove(QRegularExpression("[ .]+$"));
                    if (QRegularExpression("^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\\.|$)",
                                           QRegularExpression::CaseInsensitiveOption)
                            .match(base)
                            .hasMatch())
                        base.prepend('_');
                    file->setText(base.isEmpty()
                                      ? QString()
                                      : QDir(ProjectLibrary::folder()).filePath(base + ".folimere"));
                }
                validate();
            });
    connect(file, &QLineEdit::textEdited, &dialog,
            [&](const QString &)
            {
                customFile = true;
                validate();
            });
    connect(file, &QLineEdit::textChanged, &dialog, validate);
    connect(browseButton, &QPushButton::clicked, &dialog,
            [&]
            {
                const auto path = QFileDialog::getSaveFileName(&dialog, "Choose new project file", target(),
                                                               "Folimere project (*.folimere)", nullptr,
                                                               QFileDialog::DontConfirmOverwrite);
                if (!path.isEmpty())
                {
                    customFile = true;
                    file->setText(path);
                }
            });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog,
            [&]
            {
                QString error;
                if (!ProjectLibrary::create(name->text(), target(), error))
                {
                    hint->setText(error);
                    return;
                }
                selectedPath_ = target();
                dialog.accept();
            });
    validate();
    name->setFocus();
    if (dialog.exec() == QDialog::Accepted)
        selectPath(selectedPath_);
}
} // namespace folimere

#include "ProjectLauncher.moc"
