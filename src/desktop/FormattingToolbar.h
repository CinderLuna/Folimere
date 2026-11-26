// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_FORMATTINGTOOLBAR_H
#define FOLIMERE_DESKTOP_FORMATTINGTOOLBAR_H
#include <QHash>
#include <QPointer>
#include <QTextCharFormat>
#include <QWidget>
#include <functional>
class QToolBar;
class QComboBox;
class QFontComboBox;
class QSpinBox;
class QTextEdit;
namespace folimere
{
class FormattingToolbar : public QWidget
{
    Q_OBJECT
  public:
    explicit FormattingToolbar(QWidget *parent = nullptr);
    void setEditor(QTextEdit *editor);
    void setInspectorExpanded(bool expanded);
  signals:
    void inspectorToggleRequested();

  public:
    QAction *boldAction() const
    {
        return bold_;
    }
    QAction *italicAction() const
    {
        return italic_;
    }
    QAction *undoAction() const
    {
        return undo_;
    }
    QAction *redoAction() const
    {
        return redo_;
    }

  private:
    QAction *command(QToolBar *row, const QString &name, const QString &label, const QString &icon,
                     const std::function<void()> &run, bool checkable = false);
    void setParagraphStyle(int level);
    void mergeFormat(const QTextCharFormat &format);
    void changeList(bool numbered);
    void indent(int delta);
    void clearFormatting();
    void insertSymbol(const QString &text);
    void wrapQuotes(const QString &open, const QString &close);
    void refreshIcons();
    QPointer<QTextEdit> editor_;
    QList<QAction *> paragraphStyles_;
    QFontComboBox *family_;
    QSpinBox *size_;
    QAction *bold_, *italic_, *underline_, *strike_, *undo_, *redo_, *bullets_, *numbers_;
    QList<QAction *> alignments_;
    QList<QAction *> spacing_;
    QHash<QAction *, QString> icons_;
    QAction *textColorAction_ = nullptr, *highlightAction_ = nullptr;
    QColor textColor_, highlightColor_{"#F2DA70"};
    QAction *inspectorToggle_ = nullptr;
    bool inspectorExpanded_ = true;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_FORMATTINGTOOLBAR_H
