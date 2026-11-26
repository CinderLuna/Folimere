// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/FormattingToolbar.h"
#include "desktop/MainWindow.h"
#include "desktop/PathsView.h"
#include "desktop/Theme.h"
#include "desktop/UiIcons.h"
#include "desktop/WriterPane.h"
#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QComboBox>
#include <QCompleter>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextEdit>
#include <QToolButton>

namespace folimere
{
void MainWindow::setupEditorZoom(QMenu *view)
{
    auto *menu = view->addMenu("Editor zoom");
    zoomIn_ = menu->addAction("Zoom in");
    zoomIn_->setObjectName("editorZoomIn");
    zoomIn_->setShortcuts({QKeySequence("Ctrl++"), QKeySequence("Ctrl+=")});
    zoomOut_ = menu->addAction("Zoom out");
    zoomOut_->setObjectName("editorZoomOut");
    zoomOut_->setShortcut(QKeySequence("Ctrl+-"));
    auto *reset = menu->addAction("Reset zoom to 100%");
    reset->setObjectName("editorZoomReset");
    reset->setShortcut(QKeySequence("Ctrl+0"));
    auto *controls = new QWidget;
    controls->setObjectName("editorZoomControls");
    auto *layout = new QHBoxLayout(controls);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    const auto button = [controls, layout](const QString &name, const QString &text, const QString &tip)
    {
        auto *button = new QToolButton(controls);
        button->setObjectName(name);
        button->setText(text);
        button->setToolTip(tip);
        button->setAccessibleName(tip);
        layout->addWidget(button);
        return button;
    };
    auto *out = button("editorZoomOutButton", "−", "Zoom out · Ctrl+Minus");
    zoomReset_ = button("editorZoomResetButton", "100%", "Reset editor zoom · Ctrl+0");
    zoomReset_->setFixedWidth(qMax(58, zoomReset_->fontMetrics().horizontalAdvance("200%") + 20));
    auto *in = button("editorZoomInButton", "+", "Zoom in · Ctrl+Plus or Ctrl+mouse wheel");
    connect(out, &QToolButton::clicked, zoomOut_, &QAction::trigger);
    connect(in, &QToolButton::clicked, zoomIn_, &QAction::trigger);
    connect(zoomReset_, &QToolButton::clicked, reset, &QAction::trigger);
    connect(zoomIn_, &QAction::changed, in, [this, in] { in->setEnabled(zoomIn_->isEnabled()); });
    connect(zoomOut_, &QAction::changed, out, [this, out] { out->setEnabled(zoomOut_->isEnabled()); });
    connect(zoomIn_, &QAction::triggered, this, [this] { setEditorZoom(editorZoom_ + 10); });
    connect(zoomOut_, &QAction::triggered, this, [this] { setEditorZoom(editorZoom_ - 10); });
    connect(reset, &QAction::triggered, this, [this] { setEditorZoom(100); });
    statusBar()->addPermanentWidget(controls);
    editorZoom_ = qBound(50, QSettings().value("ui/editorZoom", 100).toInt(), 200);
    setEditorZoom(editorZoom_);
}
void MainWindow::setEditorZoom(int percent)
{
    percent = qBound(50, percent, 200);
    const bool changed = percent != editorZoom_;
    struct Anchor
    {
        QTextEdit *editor;
        QTextCursor cursor;
        int top;
    };
    QList<Anchor> anchors;
    if (changed)
        for (auto *pane : {leftWriter_, rightWriter_})
            if (auto *editor = pane->currentEditor(); editor && editor->isVisible())
            {
                auto cursor = editor->cursorForPosition(QPoint(0, 0));
                anchors.append({editor, cursor, editor->cursorRect(cursor).top()});
            }
    editorZoom_ = percent;
    if (zoomReset_)
    {
        zoomReset_->setText(QString::number(percent) + "%");
        zoomReset_->setAccessibleName(QString("Editor zoom %1 percent; reset to 100 percent").arg(percent));
        zoomIn_->setEnabled(percent < 200);
        zoomOut_->setEnabled(percent > 50);
    }
    updateWritingWidths();
    for (const auto &anchor : anchors)
    {
        auto *scroll = anchor.editor->verticalScrollBar();
        scroll->setValue(scroll->value() + anchor.editor->cursorRect(anchor.cursor).top() - anchor.top);
    }
    if (changed)
    {
        QSettings settings;
        settings.setValue("ui/editorZoom", percent);
        settings.sync();
        if (settings.status() != QSettings::NoError)
            statusBar()->showMessage("Zoom applied; its preference could not be saved.", 6000);
    }
    layoutTimer_.start();
}
void MainWindow::setupAppearanceMenus(QMenu *view)
{
    auto *themes = view->addMenu("Theme");
    auto *themeGroup = new QActionGroup(themes);
    for (const auto &entry : availableThemes())
    {
        auto *action = themes->addAction(entry.first);
        action->setObjectName("theme" + entry.first);
        action->setCheckable(true);
        themeGroup->addAction(action);
        connect(action, &QAction::triggered, this,
                [this, theme = entry.second]
                {
                    auto &manager = ThemeManager::instance();
                    if (!manager.setPreferences(theme, manager.appearance()))
                        status_->setText("Theme applied for this session; preferences could not be saved.");
                });
    }
    auto *appearance = view->addMenu("Appearance");
    auto *appearanceGroup = new QActionGroup(appearance);
    for (const auto &entry : QList<QPair<QString, Appearance>>{
             {"Follow system", Appearance::System}, {"Light", Appearance::Light}, {"Dark", Appearance::Dark}})
    {
        auto *action = appearance->addAction(entry.first);
        action->setObjectName(entry.second == Appearance::System ? "appearanceSystem"
                                                                 : "appearance" + entry.first);
        action->setCheckable(true);
        appearanceGroup->addAction(action);
        connect(action, &QAction::triggered, this,
                [this, choice = entry.second]
                {
                    auto &manager = ThemeManager::instance();
                    if (!manager.setPreferences(manager.theme(), choice))
                        status_->setText(
                            "Appearance applied for this session; preferences could not be saved.");
                });
    }
}
void MainWindow::applyTheme()
{
    auto &manager = ThemeManager::instance();
    const auto colors = manager.colors();
    setPalette(colors.palette());
    setStyleSheet(colors.stylesheet());
    if (zoomReset_)
    {
        zoomReset_->ensurePolished();
        zoomReset_->setFixedWidth(qMax(58, zoomReset_->fontMetrics().horizontalAdvance("200%") + 20));
    }
    if (auto *brand = findChild<QLabel *>("brandIcon"))
        brand->setPixmap(folimere::brandIcon(colors.accent).pixmap(20, 20));
    inspectorCollapse_->setIcon(
        uiIcon(!inspectorExpanded_ ? "chevron_left" : "chevron_right", colors.accent));
    formatting_->setInspectorExpanded(inspectorExpanded_);
    for (int index = 0; index < pathChoice_->count(); ++index)
        pathChoice_->setItemIcon(index, uiIcon("branch", colors.text));
    if (searchCompleter_)
    {
        searchCompleter_->popup()->setPalette(colors.palette());
        searchCompleter_->popup()->setStyleSheet(colors.stylesheet());
    }
    for (const auto &name : {"appearanceSystem", "appearanceLight", "appearanceDark"})
    {
        auto *action = findChild<QAction *>(name);
        if (!action)
            continue;
        const QString key = name;
        action->setChecked((key == "appearanceSystem" && manager.appearance() == Appearance::System) ||
                           (key == "appearanceLight" && manager.appearance() == Appearance::Light) ||
                           (key == "appearanceDark" && manager.appearance() == Appearance::Dark));
    }
    if (pages_->currentIndex() == 2)
        refreshViews();
    for (const auto &entry : availableThemes())
        if (auto *action = findChild<QAction *>("theme" + entry.first))
            action->setChecked(manager.theme() == entry.second);
}
} // namespace folimere
