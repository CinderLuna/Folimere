// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/Theme.h"
#include <QApplication>
#include <QEvent>
#include <QScopedValueRollback>
#include <QSettings>
#include <QStyleHints>
#if defined(Q_OS_WIN)
#include <windows.h>
#endif

namespace folimere
{
QList<QPair<QString, ColorTheme>> availableThemes()
{
    return {{"Olive", ColorTheme::Olive},
            {"Forest", ColorTheme::Forest},
            {"Parchment", ColorTheme::Parchment},
            {"Slate", ColorTheme::Slate},
            {"Aubergine", ColorTheme::Aubergine},
            {"Rosewood", ColorTheme::Rosewood},
            {"High Contrast", ColorTheme::HighContrast}};
}
ThemeColors themeColors(ColorTheme theme, bool dark)
{
    ThemeColors c;
    c.background = dark ? "#242526" : "#FCFBF8";
    c.panel = dark ? "#202122" : "#F3F1EB";
    c.chrome = dark ? "#1B1C1D" : "#F4F2ED";
    c.text = dark ? "#E5E4DE" : "#202822";
    c.muted = dark ? "#B0B0A7" : "#60645B";
    c.border = dark ? "#444642" : "#C9CCC2";
    c.accent = theme == ColorTheme::Olive ? (dark ? "#B4BF84" : "#52652C") : (dark ? "#9DC4AD" : "#174D40");
    c.selection =
        theme == ColorTheme::Olive ? (dark ? "#3D4630" : "#E0E6CC") : (dark ? "#304A3B" : "#DFE7DE");
    c.selectedText = dark ? QColor("#F1F1E8") : c.accent;
    // Each palette defines the writing surface as well as the accent.
    switch (theme)
    {
    case ColorTheme::Parchment:
        c = dark ? ThemeColors{"#29251F", "#24211C", "#1E1B17", "#EDE3D1", "#BEB09A",
                               "#514A3E", "#D6B775", "#4B402C", "#F7ECD8"}
                 : ThemeColors{"#FBF4E6", "#F1E8D7", "#EDE2CE", "#332B20", "#71604A",
                               "#CDBE9F", "#76551D", "#E8D9B7", "#503B16"};
        break;
    case ColorTheme::Slate:
        c = dark ? ThemeColors{"#222830", "#1E232B", "#191E25", "#E0E7EF", "#ACB9C9",
                               "#435060", "#9BBDE8", "#30435D", "#EDF4FF"}
                 : ThemeColors{"#F8FAFD", "#EDF1F7", "#E5EBF3", "#222E40", "#54657B",
                               "#BFCCDD", "#315D91", "#D9E5F5", "#25496F"};
        break;
    case ColorTheme::Aubergine:
        c = dark ? ThemeColors{"#2B242E", "#251F28", "#201A23", "#ECE1EE", "#C0ADC4",
                               "#55435D", "#CEABDF", "#4A3555", "#F6EAFB"}
                 : ThemeColors{"#FCF9FD", "#F1EBF5", "#EAE1F0", "#34243E", "#715D7C",
                               "#D2BFD9", "#78508E", "#E9DAF0", "#5C356F"};
        break;
    case ColorTheme::Rosewood:
        c = dark ? ThemeColors{"#2D2525", "#271F20", "#211A1B", "#EFE2DF", "#C5AFAC",
                               "#5B4445", "#DCA7AA", "#513638", "#FBECE8"}
                 : ThemeColors{"#FCF8F5", "#F3EBE7", "#EEE2DE", "#3D292B", "#795F61",
                               "#D5BFBB", "#914F58", "#EEDADD", "#703C44"};
        break;
    case ColorTheme::HighContrast:
        c.highContrast = true;
        c.background = dark ? QColor("#000000") : QColor("#FFFFFF");
        c.panel = dark ? QColor("#000000") : QColor("#FFFFFF");
        c.chrome = dark ? QColor("#000000") : QColor("#FFFFFF");
        c.text = dark ? QColor("#FFFFFF") : QColor("#000000");
        c.muted = dark ? QColor("#00FF00") : QColor("#595959");
        c.border = dark ? QColor("#FFFFFF") : QColor("#000000");
        c.accent = dark ? QColor("#1AEBFF") : QColor("#0000EE");
        c.selection = dark ? QColor("#1AEBFF") : QColor("#000080");
        c.selectedText = dark ? QColor("#000000") : QColor("#FFFFFF");
        break;
    case ColorTheme::Olive:
    case ColorTheme::Forest:
        break;
    }
    return c;
}
QPalette ThemeColors::palette() const
{
    QPalette p;
    p.setColor(QPalette::Window, panel);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, background);
    p.setColor(QPalette::AlternateBase, panel);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, panel);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::Highlight, selection);
    p.setColor(QPalette::HighlightedText, selectedText);
    p.setColor(QPalette::PlaceholderText, muted);
    p.setColor(QPalette::Link, accent);
    p.setColor(QPalette::ToolTipBase, panel);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Disabled, QPalette::Text, muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    return p;
}
QString ThemeColors::stylesheet() const
{
    QString css = R"(
      QMainWindow,QWidget { background:$background; color:$text; font-family:'Segoe UI'; font-size:14px; }
      QWidget#commandSpacer { background:transparent; }
      QMenuBar,QMenu,QStatusBar,QWidget#applicationHeader { background:$chrome; }
      QMenuBar::item { padding:6px 10px; background:transparent; }
      QFrame#titleMenuSeparator { background:$border; border:0; }
      QMenuBar::item:selected,QMenu::item:selected { background:$selection; color:$selectedText; }
      QStatusBar { padding:3px 8px; } QStatusBar::item { border:0; }
      QStatusBar QWidget { background:transparent; }
      QStatusBar QPushButton { background:transparent; border:1px solid transparent; }
      QStatusBar QPushButton:hover { background:$selection; }
      QStatusBar QPushButton:focus { border:1px solid $accent; }
      QWidget#editorZoomControls QToolButton { padding:1px 5px; min-width:18px; }
      QWidget#formattingToolbar { background:transparent; border:0; padding:0; spacing:0; }
      QWidget#formattingBody { background:transparent; border:0; }
      QToolBar#formattingTopRow,QToolBar#formattingBottomRow { background:$chrome; border:1px solid $border; border-radius:3px; padding:2px; spacing:3px; }
      QToolBar#formattingTopRow QToolButton,QToolBar#formattingBottomRow QToolButton { padding:3px; min-width:24px; min-height:24px; }
      QToolBar#formattingTopRow QComboBox,QToolBar#formattingTopRow QSpinBox { padding:4px 6px; }
      QWidget#manuscriptNavigation,QWidget#inspectorShell,QWidget#sceneInspector,QWidget#sceneDetails,QWidget#inspectorNotes,QWidget#proofingPanel,QScrollArea#proofingScroll { background:$panel; }
      QStackedWidget#navigatorPages,QWidget#manuscriptNavigatorPage,QWidget#characterNavigatorPage { background:$panel; }
      QWidget#sceneInspector QLabel,QWidget#manuscriptNavigation QLabel { background:transparent; }
      QToolButton#formattingOverflow { padding:3px; border:0; }
      QToolButton#formattingOverflow::menu-indicator { image:none; width:0; }
      QPlainTextEdit#sceneSynopsis,QPlainTextEdit#sceneNotes { border:1px solid $border; border-radius:3px; padding:6px; background:$background; }
      QPushButton#collapseInspector { background:$selection; border:0; border-left:1px solid $border; padding:0; border-radius:0; }
      QPushButton#collapseInspector:hover { background:$selection; }
      QComboBox#pathChoice { background:$panel; padding:8px; }
      QTabBar#workspaceTabs::tab { padding:10px 8px; background:transparent; border-radius:3px; margin-right:2px; }
      QTabBar#workspaceTabs::tab:selected { background:$selection; color:$selectedText; border-bottom:2px solid $accent; }
      QToolButton { background:transparent; padding:5px 10px; border:1px solid transparent; border-radius:3px; }
      QToolButton:hover,QPushButton:hover { background:$selection; }
      QToolButton:checked { background:$selection; border:1px solid $accent; color:$selectedText; }
      QToolButton:focus,QPushButton:focus { border:1px solid $accent; }
      QToolButton:disabled,QMenu::item:disabled { color:$muted; }
      QSplitter::handle { background:$border; width:1px; height:1px; }
      QTreeWidget { border:0; background:$panel; outline:0; }
      QTreeWidget:focus,QListWidget:focus { border:1px solid $accent; }
      QListWidget { background:$background; border:1px solid $border; outline:0; }
      QListWidget::item { padding:6px; }
      QListWidget::item:selected { background:$selection; color:$selectedText; }
      QListWidget#characterList { background:$panel; border:0; }
      QPlainTextEdit#characterDescription,QPlainTextEdit#characterMotivation,QPlainTextEdit#characterNotes { border:1px solid $border; border-radius:3px; padding:6px; }
      QTreeWidget::item { padding:10px 6px; }
      QTreeWidget::item:selected { background:$selection; color:$selectedText; }
      QTreeWidget#sceneTree { border:1px solid transparent; }
      QTreeWidget#sceneTree:focus { border:1px solid transparent; }
      QTreeWidget#sceneTree::item { padding:0 8px; margin:2px 3px; border:1px solid transparent; border-left:3px solid transparent; border-radius:3px; }
      QTreeWidget#sceneTree::item:hover { background:$chrome; }
      QTreeWidget#sceneTree::item:selected { background:$selection; color:$selectedText; border-left:3px solid $accent; }
      QTreeWidget#sceneTree::item:focus { border-top-color:$accent; border-right-color:$accent; border-bottom-color:$accent; }
      QTreeWidget#outline { background:$background; }
      QHeaderView::section { background:$chrome; padding:10px; border:0; border-bottom:1px solid $border; }
      QLineEdit,QPlainTextEdit,QComboBox { background:$background; color:$text; border:1px solid $border; border-radius:3px; padding:6px; selection-background-color:$selection; selection-color:$selectedText; }
      QLineEdit:focus,QPlainTextEdit:focus,QComboBox:focus { border:1px solid $accent; }
      QTextEdit { background:$background; color:$text; selection-background-color:$selection; selection-color:$selectedText; border:0; }
      QTextEdit#manuscriptEditor { font-family:Georgia; font-size:15pt; }
      QPushButton { background:$panel; color:$text; border:1px solid $border; padding:7px 12px; border-radius:3px; }
      QStatusBar QPushButton { padding:1px 6px; margin:0; }
      QPushButton#primary { background:$selection; color:$selectedText; border:1px solid $accent; }
      QTabBar::tab { padding:12px 18px; background:$chrome; border-radius:3px; margin-right:2px; border-bottom:2px solid transparent; }
      QTabBar::tab:selected { color:$accent; background:$background; border-bottom:2px solid $accent; }
      QTabBar#documentTabs::tab { padding:5px 12px; }

      QLabel#sceneBreadcrumb { color:$muted; font-size:13px; }
      QTabWidget::pane { border:0; }
      QLabel#heading { font-family:Georgia; font-size:32px; padding:8px 0; }
      QLabel#muted { color:$muted; font-size:13px; }
      QLabel#inspectorHeading { color:$accent; font-weight:600; padding-bottom:12px; border-bottom:1px solid $border; }
      QLabel#brandIcon { background:transparent; }
      QLabel#searchShortcut { background:transparent; color:$muted; font-size:12px; }
      QLabel#projectName { font-size:14px; color:$muted; background:transparent; }
      QLineEdit#projectSearch { background:$panel; padding:6px 10px; }
      QAbstractItemView#searchResults { background:$panel; color:$text; border:1px solid $border; selection-background-color:$selection; selection-color:$selectedText; }
      QToolTip { background:$panel; color:$text; border:1px solid $border; }
    )";
    if (highContrast)
    {
        css += R"(
          QToolButton { border:1px solid $border; background:$panel; color:$text; }
          QToolButton:hover { background:$selection; color:$selectedText; border:1px solid $accent; }
          QToolButton:focus,QPushButton:focus { border:2px solid $accent; outline:2px solid $accent; }
          QLineEdit:focus,QPlainTextEdit:focus,QComboBox:focus,QTextEdit:focus { border:2px solid $accent; }
          QTreeWidget,QListWidget { border:1px solid $border; }
          QTreeWidget::item:selected,QListWidget::item:selected { background:$selection; color:$selectedText; border:1px solid $accent; }
          QTreeWidget::item:focus,QListWidget::item:focus { border:2px solid $accent; }
          QTabBar::tab { border:1px solid $border; }
          QTabBar::tab:selected { background:$selection; color:$selectedText; border:2px solid $accent; }
          QSplitter::handle { background:$border; width:2px; height:2px; }
          QTextEdit#manuscriptEditor { border:1px solid $border; }
          QStatusBar QPushButton { border:1px solid $border; }
          QStatusBar QPushButton:focus { border:2px solid $accent; }
          QFrame#titleMenuSeparator { background:$border; width:2px; }
        )";
    }
    const QList<QPair<QString, QColor>> values{{"selectedText", selectedText},
                                               {"background", background},
                                               {"selection", selection},
                                               {"chrome", chrome},
                                               {"panel", panel},
                                               {"border", border},
                                               {"accent", accent},
                                               {"muted", muted},
                                               {"text", text}};
    for (const auto &value : values)
        css.replace("$" + value.first, value.second.name());
    return css;
}
ThemeManager &ThemeManager::instance()
{
    static auto *manager = new ThemeManager(qApp);
    return *manager;
}
bool ThemeManager::isSystemHighContrast()
{
#if defined(Q_OS_WIN)
    HIGHCONTRASTW hc{};
    hc.cbSize = sizeof(HIGHCONTRASTW);
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(HIGHCONTRASTW), &hc, 0))
        return (hc.dwFlags & HCF_HIGHCONTRASTON) != 0;
#endif
    return false;
}
bool ThemeManager::isHighContrast() const
{
    if (forcedHighContrast_.has_value())
        return *forcedHighContrast_;
    if (theme_ == ColorTheme::HighContrast)
        return true;
    if (appearance_ == Appearance::System && isSystemHighContrast())
        return true;
    return false;
}
void ThemeManager::setHighContrastOverride(std::optional<bool> enabled)
{
    forcedHighContrast_ = enabled;
    refresh();
}
bool ThemeManager::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::ThemeChange)
    {
        if (!refreshing_)
            refresh();
    }
    return QObject::eventFilter(watched, event);
}
ThemeColors ThemeManager::colors() const
{
    if (isHighContrast())
    {
#if defined(Q_OS_WIN)
        if (isSystemHighContrast() && !forcedHighContrast_.value_or(false))
        {
            auto fromRef = [](COLORREF cr)
            { return QColor(GetRValue(cr), GetGValue(cr), GetBValue(cr)); };
            ThemeColors c;
            c.highContrast = true;
            c.background = fromRef(GetSysColor(COLOR_WINDOW));
            c.panel = fromRef(GetSysColor(COLOR_WINDOW));
            c.chrome = fromRef(GetSysColor(COLOR_BTNFACE));
            c.text = fromRef(GetSysColor(COLOR_WINDOWTEXT));
            c.border = fromRef(GetSysColor(COLOR_WINDOWTEXT));
            c.accent = fromRef(GetSysColor(COLOR_HOTLIGHT));
            if (!c.accent.isValid() || c.accent == c.background)
                c.accent = fromRef(GetSysColor(COLOR_HIGHLIGHT));
            c.selection = fromRef(GetSysColor(COLOR_HIGHLIGHT));
            c.selectedText = fromRef(GetSysColor(COLOR_HIGHLIGHTTEXT));
            c.muted = fromRef(GetSysColor(COLOR_GRAYTEXT));
            return c;
        }
#endif
        return themeColors(ColorTheme::HighContrast, dark_);
    }
    return themeColors(theme_, dark_);
}
ThemeManager::ThemeManager(QObject *parent) : QObject(parent)
{
    if (parent)
        parent->installEventFilter(this);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            [this]
            {
                if ((appearance_ == Appearance::System || isHighContrast()) && !refreshing_)
                    refresh();
            });
    reload();
}
void ThemeManager::reload()
{
    QSettings settings;
    theme_ = ColorTheme::Slate;
    const auto savedTheme = settings.value("ui/theme", "slate").toString();
    for (const auto &entry : availableThemes())
        if (entry.first.toLower() == savedTheme)
            theme_ = entry.second;
    const auto appearance = settings.value("ui/appearance", "system").toString();
    appearance_ = appearance == "dark"    ? Appearance::Dark
                  : appearance == "light" ? Appearance::Light
                                          : Appearance::System;
    refresh();
}
bool ThemeManager::setPreferences(ColorTheme theme, Appearance appearance)
{
    theme_ = theme;
    appearance_ = appearance;
    QSettings settings;
    for (const auto &entry : availableThemes())
        if (entry.second == theme)
            settings.setValue("ui/theme", entry.first.toLower());
    settings.setValue("ui/appearance", appearance == Appearance::Dark    ? "dark"
                                       : appearance == Appearance::Light ? "light"
                                                                         : "system");
    settings.sync();
    refresh();
    return settings.status() == QSettings::NoError;
}
void ThemeManager::refresh()
{
    if (refreshing_)
        return;
    const QScopedValueRollback<bool> guard(refreshing_, true);
    auto *hints = QGuiApplication::styleHints();
    if (appearance_ == Appearance::System)
        hints->unsetColorScheme();
    else
        hints->setColorScheme(appearance_ == Appearance::Dark ? Qt::ColorScheme::Dark
                                                              : Qt::ColorScheme::Light);
    if (isHighContrast())
    {
#if defined(Q_OS_WIN)
        if (isSystemHighContrast() && !forcedHighContrast_.value_or(false))
        {
            const auto bg = QColor(GetRValue(GetSysColor(COLOR_WINDOW)),
                                   GetGValue(GetSysColor(COLOR_WINDOW)),
                                   GetBValue(GetSysColor(COLOR_WINDOW)));
            dark_ = bg.lightnessF() < 0.5;
        }
        else
#endif
        {
            dark_ = appearance_ == Appearance::Dark ||
                    (appearance_ == Appearance::System && hints->colorScheme() == Qt::ColorScheme::Dark);
        }
    }
    else
    {
        dark_ = appearance_ == Appearance::Dark ||
                (appearance_ == Appearance::System && hints->colorScheme() == Qt::ColorScheme::Dark);
    }
    QApplication::setPalette(colors().palette());
    emit changed();
}
} // namespace folimere
