#ifndef FOLIMERE_DESKTOP_THEME_H
#define FOLIMERE_DESKTOP_THEME_H
#include <QColor>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPalette>
#include <QString>
namespace folimere
{
enum class ColorTheme
{
    Olive,
    Forest,
    Parchment,
    Slate,
    Aubergine,
    Rosewood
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
    ThemeColors colors() const
    {
        return themeColors(theme_, dark_);
    }
    bool setPreferences(ColorTheme theme, Appearance appearance);
    void reload();
  signals:
    void changed();

  private:
    explicit ThemeManager(QObject *parent);
    void refresh();
    ColorTheme theme_ = ColorTheme::Slate;
    Appearance appearance_ = Appearance::System;
    bool dark_ = false, refreshing_ = false;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_THEME_H
