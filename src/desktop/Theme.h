// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_THEME_H
#define FOLIMERE_DESKTOP_THEME_H
#include <QColor>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPalette>
#include <QString>
#include <optional>
namespace folimere
{
enum class ColorTheme
{
    Olive,
    Forest,
    Parchment,
    Slate,
    Aubergine,
    Rosewood,
    HighContrast
};
enum class Appearance
{
    System,
    Light,
    Dark
};
struct ThemeColors
{
    QColor background, panel, chrome, text, muted, border, accent, selection, selectedText;
    bool highContrast = false;
    QPalette palette() const;
    QString stylesheet() const;
};
ThemeColors themeColors(ColorTheme theme, bool dark);
QList<QPair<QString, ColorTheme>> availableThemes();
class ThemeManager : public QObject
{
    Q_OBJECT
  public:
    static ThemeManager &instance();
    ColorTheme theme() const
    {
        return theme_;
    }
    Appearance appearance() const
    {
        return appearance_;
    }
    bool isDark() const
    {
        return dark_;
    }
    bool isHighContrast() const;
    static bool isSystemHighContrast();
    void setHighContrastOverride(std::optional<bool> enabled);
    ThemeColors colors() const;
    bool setPreferences(ColorTheme theme, Appearance appearance);
    void reload();
    void refresh();
  signals:
    void changed();

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

  private:
    explicit ThemeManager(QObject *parent);
    ColorTheme theme_ = ColorTheme::Slate;
    Appearance appearance_ = Appearance::System;
    std::optional<bool> forcedHighContrast_;
    bool dark_ = false, refreshing_ = false;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_THEME_H
