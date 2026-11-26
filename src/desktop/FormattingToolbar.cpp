// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/FormattingToolbar.h"
#include "desktop/ColorPalette.h"
#include "desktop/Theme.h"
#include "desktop/UiIcons.h"
#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QColorDialog>
#include <QComboBox>
#include <QFontComboBox>
#include <QFontDialog>
#include <QFontInfo>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextList>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace folimere
{
QAction *FormattingToolbar::command(QToolBar *row, const QString &name, const QString &label,
                                    const QString &icon, const std::function<void()> &run, bool checkable)
{
    auto *action = new QAction(label, this);
    action->setObjectName(name);
    action->setToolTip(label);
    action->setCheckable(checkable);
    action->setAutoRepeat(false);
    row->addAction(action);
    if (!icon.isEmpty())
        icons_[action] = icon;
    connect(action, &QAction::triggered, this,
            [this, run, name]
            {
                if (name == "formatUndo" || name == "formatRedo")
                {
                    const bool undo = name == "formatUndo";
                    if (auto *line = qobject_cast<QLineEdit *>(QApplication::focusWidget()))
                    {
                        undo ? line->undo() : line->redo();
                        return;
                    }
                    if (auto *plain = qobject_cast<QPlainTextEdit *>(QApplication::focusWidget()))
                    {
                        undo ? plain->undo() : plain->redo();
                        return;
                    }
                }
                if (!editor_)
                    return;
                run();
                if (editor_)
                    editor_->setFocus();
                setEditor(editor_);
            });
    if (auto *button = qobject_cast<QToolButton *>(row->widgetForAction(action)))
    {
        button->setAccessibleName(label);
        button->setObjectName(name + "Button");
        button->setFocusPolicy(Qt::NoFocus);
    }
    return action;
}
FormattingToolbar::FormattingToolbar(QWidget *parent) : QWidget(parent)
{
    setObjectName("formattingToolbar");
    setAttribute(Qt::WA_StyledBackground);
    setAccessibleName("Manuscript formatting");
    setMinimumWidth(0);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    auto *body = this;
    auto *layout = new QVBoxLayout(body);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(4);
    auto *top = new QToolBar(body);
    auto *bottom = new QToolBar(body);
    top->setObjectName("formattingTopRow");
    bottom->setObjectName("formattingBottomRow");
    for (auto *row : {top, bottom})
    {
        row->setMovable(false);
        row->setFloatable(false);
        row->setIconSize(QSize(20, 20));
        row->setMinimumWidth(0);
        row->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        if (row == top)
            layout->addWidget(row);
    }

    auto *paragraphGroup = new QActionGroup(this);
    paragraphGroup->setExclusive(true);
    const QStringList names{"Body text", "Heading 1", "Heading 2"};
    const QStringList labels{"Body", "H1", "H2"};
    const QStringList identifiers{"paragraphBody", "paragraphHeading1", "paragraphHeading2"};
    for (int level = 0; level < names.size(); ++level)
    {
        auto *action = command(
            top, identifiers[level], names[level], {}, [this, level] { setParagraphStyle(level); }, true);
        action->setText(labels[level]);
        action->setData(level);
        paragraphGroup->addAction(action);
        paragraphStyles_.append(action);
    }
    top->addSeparator();
    family_ = new QFontComboBox;
    family_->setObjectName("fontFamily");
    family_->setAccessibleName("Font family");
    family_->setFixedWidth(128);
    top->addWidget(family_);
    size_ = new QSpinBox;
    size_->setObjectName("fontSize");
    size_->setAccessibleName("Font size in points");
    size_->setRange(6, 96);
    size_->setFixedWidth(58);
    size_->setKeyboardTracking(false);
    top->addWidget(size_);
    command(top, "fontIncrease", "Increase font size", "font_increase",
            [this] { size_->setValue(size_->value() + 1); });
    command(top, "fontDecrease", "Decrease font size", "font_decrease",
            [this] { size_->setValue(size_->value() - 1); });
    top->addSeparator();
    undo_ = command(top, "formatUndo", "Undo", "arrow_undo", [this] { editor_->undo(); });
    redo_ = command(top, "formatRedo", "Redo", "arrow_redo", [this] { editor_->redo(); });
    undo_->setShortcut(QKeySequence::Undo);
    redo_->setShortcut(QKeySequence::Redo);
    top->addSeparator();
    const auto addSymbolButton = [this, top](const QString &name, const QString &glyph, const QString &label,
                                             const std::function<void()> &run)
    {
        auto *action = command(top, name, label, {}, run);
        action->setText(glyph);
        if (auto *button = qobject_cast<QToolButton *>(top->widgetForAction(action)))
            button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        return action;
    };
    addSymbolButton("insertEmDash", QStringLiteral("—"), "Insert em dash (—)",
                    [this] { insertSymbol(QStringLiteral("\u2014")); });
    addSymbolButton("insertEnDash", QStringLiteral("–"), "Insert en dash (–)",
                    [this] { insertSymbol(QStringLiteral("\u2013")); });
    addSymbolButton("insertEllipsis", QStringLiteral("…"), "Insert ellipsis (…)",
                    [this] { insertSymbol(QStringLiteral("\u2026")); });
    addSymbolButton("insertDoubleQuotes", QStringLiteral("“ ”"),
                    "Wrap selection or insert curly double quotes (“ ”)",
                    [this] { wrapQuotes(QStringLiteral("\u201C"), QStringLiteral("\u201D")); });
    addSymbolButton("insertSingleQuotes", QStringLiteral("‘ ’"),
                    "Wrap selection or insert curly single quotes (‘ ’)",
                    [this] { wrapQuotes(QStringLiteral("\u2018"), QStringLiteral("\u2019")); });
    auto *moreSymbols = addSymbolButton("insertMoreSymbols", QStringLiteral("§"),
                                        "More quotes & typographic symbols", [] {});
    auto *symbolsMenu = new QMenu(this);
    const auto addMenuSymbol = [this, symbolsMenu](const QString &name, const QString &label,
                                                   const std::function<void()> &run)
    {
        auto *action = symbolsMenu->addAction(label);
        action->setObjectName(name);
        connect(action, &QAction::triggered, this,
                [this, run]
                {
                    if (!editor_)
                        return;
                    run();
                    if (editor_)
                        editor_->setFocus();
                    setEditor(editor_);
                });
    };
    addMenuSymbol("insertLeftDoubleQuote", QStringLiteral("Opening double quote (\u201C)"),
                  [this] { insertSymbol(QStringLiteral("\u201C")); });
    addMenuSymbol("insertRightDoubleQuote", QStringLiteral("Closing double quote (\u201D)"),
                  [this] { insertSymbol(QStringLiteral("\u201D")); });
    addMenuSymbol("insertLeftSingleQuote", QStringLiteral("Opening single quote (\u2018)"),
                  [this] { insertSymbol(QStringLiteral("\u2018")); });
    addMenuSymbol("insertRightSingleQuote", QStringLiteral("Closing single quote / apostrophe (\u2019)"),
                  [this] { insertSymbol(QStringLiteral("\u2019")); });
    addMenuSymbol("insertGuillemets", QStringLiteral("Guillemets (\u00AB \u00BB)"),
                  [this] { wrapQuotes(QStringLiteral("\u00AB"), QStringLiteral("\u00BB")); });
    addMenuSymbol("insertSingleGuillemets", QStringLiteral("Single guillemets (\u2039 \u203A)"),
                  [this] { wrapQuotes(QStringLiteral("\u2039"), QStringLiteral("\u203A")); });
    symbolsMenu->addSeparator();
    addMenuSymbol("insertSectionSign", QStringLiteral("Section sign (\u00A7)"),
                  [this] { insertSymbol(QStringLiteral("\u00A7")); });
    addMenuSymbol("insertPilcrow", QStringLiteral("Pilcrow (\u00B6)"),
                  [this] { insertSymbol(QStringLiteral("\u00B6")); });
    addMenuSymbol("insertAsterism", QStringLiteral("Scene break asterism (\u2042)"),
                  [this] { insertSymbol(QStringLiteral("\u2042")); });
    addMenuSymbol("insertNonBreakingSpace", QStringLiteral("Non-breaking space"),
                  [this] { insertSymbol(QStringLiteral("\u00A0")); });
    moreSymbols->setMenu(symbolsMenu);
    if (auto *button = qobject_cast<QToolButton *>(top->widgetForAction(moreSymbols)))
        button->setPopupMode(QToolButton::InstantPopup);
    auto *spacer = new QWidget(top);
    spacer->setObjectName("commandSpacer");
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    top->addWidget(spacer);
    inspectorToggle_ = top->addAction("Collapse inspector");
    inspectorToggle_->setObjectName("toggleRightPanel");
    inspectorToggle_->setAutoRepeat(false);
    if (auto *toggle = top->widgetForAction(inspectorToggle_))
    {
        toggle->setObjectName("toggleRightPanelButton");
        toggle->setFocusPolicy(Qt::NoFocus);
    }
    connect(inspectorToggle_, &QAction::triggered, this, &FormattingToolbar::inspectorToggleRequested);
    setInspectorExpanded(true);
    bold_ = command(
        bottom, "formatBold", "Bold", "text_bold",
        [this]
        {
            QTextCharFormat format;
            format.setFontWeight(bold_->isChecked() ? QFont::Bold : QFont::Normal);
            mergeFormat(format);
        },
        true);
    italic_ = command(
        bottom, "formatItalic", "Italic", "text_italic",
        [this]
        {
            QTextCharFormat format;
            format.setFontItalic(italic_->isChecked());
            mergeFormat(format);
        },
        true);
    underline_ = command(
        bottom, "formatUnderline", "Underline", "text_underline",
        [this]
        {
            QTextCharFormat format;
            format.setFontUnderline(underline_->isChecked());
            mergeFormat(format);
        },
        true);
    strike_ = command(
        bottom, "formatStrike", "Strikethrough", "text_strikethrough",
        [this]
        {
            QTextCharFormat format;
            format.setFontStrikeOut(strike_->isChecked());
            mergeFormat(format);
        },
        true);
    bold_->setShortcut(QKeySequence::Bold);
    italic_->setShortcut(QKeySequence::Italic);
    underline_->setShortcut(QKeySequence::Underline);
    const auto addColors = [this, bottom](bool highlight)
    {
        auto *action = command(bottom, highlight ? "formatHighlight" : "formatColor",
                               highlight ? "Highlight color" : "Text color",
                               highlight ? "highlight" : "text_color", [] {});
        if (highlight)
            highlightAction_ = action;
        else
            textColorAction_ = action;
        auto *menu = new QMenu(this);
        auto *paletteAction = new QWidgetAction(menu);
        auto *palette = new ColorPalette(highlight);
        paletteAction->setDefaultWidget(palette);
        menu->addAction(paletteAction);
        const auto apply = [this, highlight, action, palette, menu](QColor color)
        {
            if (!editor_ || (highlight && !color.isValid()))
                return;
            const QPointer<QTextEdit> target = editor_;
            menu->hide();
            if (!target)
                return;
            // Restoring focus can restore the editor's insertion format. Do that
            // before applying the new color, and retain the original target.
            target->setFocus(Qt::OtherFocusReason);
            if (highlight)
                highlightColor_ = color;
            else
                textColor_ = color;
            palette->setColor(color);
            action->setData(color);
            refreshIcons();
            QTextCharFormat format;
            if (highlight)
                format.setBackground(color);
            else
                format.setForeground(color.isValid() ? QBrush(color) : QBrush(Qt::NoBrush));
            target->mergeCurrentCharFormat(format);
        };
        connect(palette, &ColorPalette::colorChosen, this, apply);
        if (!highlight)
        {
            auto *defaultColor = new QAction("Default (follow theme)", menu);
            defaultColor->setObjectName("textColorDefault");
            menu->insertAction(paletteAction, defaultColor);
            connect(defaultColor, &QAction::triggered, this, [apply] { apply(QColor()); });
        }
        connect(menu, &QMenu::aboutToShow, this,
                [this, highlight, palette, menu, paletteAction]
                {
                    palette->setColor(highlight ? highlightColor_ : textColor_);
                    menu->setActiveAction(paletteAction);
                    QTimer::singleShot(0, palette, &ColorPalette::focusSelected);
                });
        if (highlight)
        {
            auto *none = menu->addAction("No highlight");
            none->setObjectName("highlightNone");
            connect(none, &QAction::triggered, this, [apply] { apply(Qt::transparent); });
        }
        menu->addSeparator();
        auto *more = menu->addAction("More options…");
        more->setObjectName(highlight ? "highlightMoreOptions" : "textColorMoreOptions");
        connect(more, &QAction::triggered, this,
                [this, highlight, apply]
                {
                    QPointer<FormattingToolbar> self(this);
                    const auto initial =
                        highlight
                            ? (highlightColor_.alpha() ? highlightColor_ : QColor("#F2DA70"))
                            : (textColor_.isValid() ? textColor_ : ThemeManager::instance().colors().text);
                    const auto chosen =
                        QColorDialog::getColor(initial, this, highlight ? "Highlight color" : "Text color");
                    if (!self || !chosen.isValid())
                        return;
                    apply(chosen);
                });
        action->setMenu(menu);
        if (auto *button = qobject_cast<QToolButton *>(bottom->widgetForAction(action)))
            button->setPopupMode(QToolButton::InstantPopup);
    };
    addColors(false);
    addColors(true);
    bottom->addSeparator();
    bullets_ = command(
        bottom, "formatBullets", "Bulleted list", "text_bullet_list_ltr", [this] { changeList(false); },
        true);
    numbers_ = command(
        bottom, "formatNumbers", "Numbered list", "text_number_list_ltr", [this] { changeList(true); }, true);
    command(bottom, "formatOutdent", "Decrease indentation", "text_indent_decrease_ltr",
            [this] { indent(-1); });
    command(bottom, "formatIndent", "Increase indentation", "text_indent_increase_ltr",
            [this] { indent(1); });
    bottom->addSeparator();
    auto *alignmentGroup = new QActionGroup(this);
    for (const auto &entry : QList<QPair<QString, Qt::Alignment>>{{"Left", Qt::AlignLeft},
                                                                  {"Center", Qt::AlignHCenter},
                                                                  {"Right", Qt::AlignRight},
                                                                  {"Justify", Qt::AlignJustify}})
    {
        auto *action = command(
            bottom, "formatAlign" + entry.first, "Align " + entry.first.toLower(),
            "text_align_" + entry.first.toLower(),
            [this, alignment = entry.second] { editor_->setAlignment(alignment); }, true);
        action->setData(int(entry.second));
        alignmentGroup->addAction(action);
        alignments_ << action;
    }
    bottom->addSeparator();
    auto *lineSpacing = command(bottom, "formatLineSpacing", "Line spacing", "text_line_spacing", [] {});
    auto *spacingMenu = new QMenu(this);
    auto *spacingGroup = new QActionGroup(this);
    for (const int percent : {100, 115, 145, 150, 200})
    {
        auto *action = spacingMenu->addAction(QString::number(percent / 100.0) + " lines");
        action->setObjectName("lineSpacing" + QString::number(percent));
        action->setCheckable(true);
        action->setData(percent);
        spacingGroup->addAction(action);
        spacing_ << action;
        connect(action, &QAction::triggered, this,
                [this, percent]
                {
                    if (!editor_)
                        return;
                    auto cursor = editor_->textCursor();
                    QTextBlockFormat format;
                    format.setLineHeight(percent, QTextBlockFormat::ProportionalHeight);
                    cursor.mergeBlockFormat(format);
                    editor_->setFocus();
                    setEditor(editor_);
                });
    }
    lineSpacing->setMenu(spacingMenu);
    if (auto *button = qobject_cast<QToolButton *>(bottom->widgetForAction(lineSpacing)))
        button->setPopupMode(QToolButton::InstantPopup);
    command(bottom, "formatClear", "Clear formatting", "text_clear_formatting",
            [this] { clearFormatting(); });
    auto *bottomLayout = new QHBoxLayout;
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(2);
    bottomLayout->addWidget(bottom, 1);
    auto *overflow = new QToolButton(body);
    overflow->setObjectName("formattingOverflow");
    overflow->setAccessibleName("All formatting tools");
    overflow->setToolTip("All formatting tools");
    const auto updateOverflow = [overflow]
    { overflow->setIcon(uiIcon("more_horizontal", ThemeManager::instance().colors().text)); };
    updateOverflow();
    connect(&ThemeManager::instance(), &ThemeManager::changed, overflow, updateOverflow);
    overflow->setFixedSize(26, 30);
    overflow->setPopupMode(QToolButton::InstantPopup);
    auto *more = new QMenu(overflow);
    overflow->setMenu(more);
    auto *chooseFont = more->addAction("Choose font…");
    chooseFont->setObjectName("chooseFont");
    connect(chooseFont, &QAction::triggered, this,
            [this]
            {
                if (!editor_)
                    return;
                QPointer<FormattingToolbar> self(this);
                bool accepted = false;
                const auto font = QFontDialog::getFont(&accepted, editor_->currentFont(), this, "Font");
                if (!self || !accepted || !editor_)
                    return;
                QTextCharFormat format;
                format.setFont(font);
                mergeFormat(format);
                editor_->setFocus();
                setEditor(editor_);
            });
    auto *styles = more->addMenu("Text style");
    styles->addActions(paragraphStyles_);
    for (auto *row : {top, bottom})
    {
        more->addSeparator();
        for (auto *action : row->actions())
            if (!qobject_cast<QWidgetAction *>(action) && !paragraphStyles_.contains(action))
                more->addAction(action);
    }
    bottomLayout->addWidget(overflow);
    layout->addLayout(bottomLayout);
    connect(family_, &QFontComboBox::currentFontChanged, this,
            [this](const QFont &font)
            {
                if (!editor_)
                    return;
                QTextCharFormat format;
                format.setFontFamilies({font.family()});
                mergeFormat(format);
            });
    connect(size_, &QSpinBox::valueChanged, this,
            [this](int size)
            {
                if (!editor_)
                    return;
                QTextCharFormat format;
                format.setFontPointSize(size);
                mergeFormat(format);
            });
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, &FormattingToolbar::refreshIcons);
    refreshIcons();
    setEditor(nullptr);
}
void FormattingToolbar::setParagraphStyle(int level)
{
    if (!editor_)
        return;
    const auto original = editor_->textCursor();
    const auto first = editor_->document()->findBlock(original.selectionStart());
    const auto last = editor_->document()->findBlock(
        original.hasSelection() ? qMax(original.selectionStart(), original.selectionEnd() - 1)
                                : original.position());
    const int start = original.hasSelection() ? original.selectionStart() : first.position();
    const int end = original.hasSelection() ? original.selectionEnd() : last.position() + last.length() - 1;
    const auto styled = [level](QTextCharFormat format)
    {
        format.clearProperty(QTextFormat::FontPixelSize);
        format.clearProperty(QTextFormat::FontSizeAdjustment);
        format.setFontPointSize(level == 1 ? 22 : level == 2 ? 18 : 14);
        return format;
    };
    if (!original.hasSelection())
    {
        editor_->setCurrentCharFormat(styled(editor_->currentCharFormat()));
        editor_->setFocus();
        setEditor(editor_);
        return;
    }
    struct Run
    {
        int position, length;
        QTextCharFormat format;
    };
    QList<Run> runs;
    QList<QTextBlock> blocks;
    for (auto block = first; block.isValid(); block = block.next())
    {
        if (start <= block.position() && end >= block.position() + block.length() - 1)
            blocks.append(block);
        for (auto it = block.begin(); !it.atEnd(); ++it)
        {
            const auto fragment = it.fragment();
            const int from = qMax(start, fragment.position());
            const int to = qMin(end, fragment.position() + fragment.length());
            if (fragment.isValid() && from < to)
                runs.append({from, to - from, styled(fragment.charFormat())});
        }
        if (block == last)
            break;
    }
    auto cursor = original;
    cursor.beginEditBlock();
    QTextBlockFormat format;
    format.setHeadingLevel(level);
    for (const auto &block : blocks)
    {
        QTextCursor paragraph(block);
        paragraph.mergeBlockFormat(format);
        paragraph.setBlockCharFormat(styled(block.charFormat()));
    }
    for (const auto &run : runs)
    {
        QTextCursor text(editor_->document());
        text.setPosition(run.position);
        text.setPosition(run.position + run.length, QTextCursor::KeepAnchor);
        text.setCharFormat(run.format);
    }
    editor_->setTextCursor(original);
    cursor.endEditBlock();
    editor_->setFocus();
    setEditor(editor_);
}

void FormattingToolbar::mergeFormat(const QTextCharFormat &format)
{
    if (!editor_)
        return;
    if (!format.hasProperty(QTextFormat::FontPointSize))
    {
        editor_->mergeCurrentCharFormat(format);
        return;
    }
    // A merged point size does not remove imported pixel/relative size properties.
    // Replace only the targeted character runs, retaining each run's other styling.
    const auto resized = [&format](QTextCharFormat original)
    {
        original.merge(format);
        original.clearProperty(QTextFormat::FontPixelSize);
        original.clearProperty(QTextFormat::FontSizeAdjustment);
        return original;
    };
    auto selection = editor_->textCursor();
    if (!selection.hasSelection())
    {
        editor_->setCurrentCharFormat(resized(editor_->currentCharFormat()));
        return;
    }
    struct Run
    {
        int from, to;
        QTextCharFormat format;
    };
    QList<Run> runs;
    const int start = selection.selectionStart(), end = selection.selectionEnd();
    for (auto block = editor_->document()->findBlock(start); block.isValid() && block.position() < end;
         block = block.next())
        for (auto it = block.begin(); !it.atEnd(); ++it)
        {
            const auto fragment = it.fragment();
            const int from = qMax(start, fragment.position());
            const int to = qMin(end, fragment.position() + fragment.length());
            if (fragment.isValid() && from < to)
                runs.append({from, to, resized(fragment.charFormat())});
        }
    selection.beginEditBlock();
    for (auto block = editor_->document()->findBlock(start); block.isValid() && block.position() < end;
         block = block.next())
        if (block.text().isEmpty())
        {
            QTextCursor paragraph(block);
            paragraph.setBlockCharFormat(resized(block.charFormat()));
        }
    for (const auto &run : runs)
    {
        QTextCursor cursor(editor_->document());
        cursor.setPosition(run.from);
        cursor.setPosition(run.to, QTextCursor::KeepAnchor);
        cursor.setCharFormat(run.format);
    }
    selection.endEditBlock();
    editor_->setTextCursor(selection);
}
void FormattingToolbar::insertSymbol(const QString &text)
{
    if (!editor_)
        return;
    auto cursor = editor_->textCursor();
    cursor.insertText(text);
    editor_->setTextCursor(cursor);
}
void FormattingToolbar::wrapQuotes(const QString &open, const QString &close)
{
    if (!editor_)
        return;
    auto cursor = editor_->textCursor();
    if (cursor.hasSelection())
    {
        const QString selected = cursor.selectedText();
        cursor.insertText(open + selected + close);
    }
    else
    {
        cursor.insertText(open + close);
        cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::MoveAnchor, close.size());
    }
    editor_->setTextCursor(cursor);
}
void FormattingToolbar::changeList(bool numbered)
{
    auto cursor = editor_->textCursor();
    cursor.beginEditBlock();
    const auto style = numbered ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc;
    auto *list = cursor.currentList();
    if (list && list->format().style() == style)
    {
        const int start = cursor.selectionStart(), end = cursor.selectionEnd();
        for (auto block = cursor.document()->findBlock(start); block.isValid() && block.position() <= end;
             block = block.next())
        {
            if (block.position() == end && end > start)
                break;
            if (auto *current = block.textList())
                current->remove(block);
            QTextCursor selected(block);
            auto format = block.blockFormat();
            format.setIndent(0);
            selected.setBlockFormat(format);
        }
    }
    else
    {
        QTextListFormat format;
        format.setStyle(style);
        format.setIndent(list ? list->format().indent() : 1);
        cursor.createList(format);
    }
    cursor.endEditBlock();
}
void FormattingToolbar::indent(int delta)
{
    auto cursor = editor_->textCursor();
    cursor.beginEditBlock();
    const int start = cursor.selectionStart(), end = cursor.selectionEnd();
    QPointer<QTextList> indented;
    for (auto block = cursor.document()->findBlock(start); block.isValid() && block.position() <= end;
         block = block.next())
    {
        if (block.position() == end && end > start)
            break;
        QTextCursor selected(block);
        if (auto *list = block.textList())
        {
            auto format = list->format();
            format.setIndent(qBound(1, format.indent() + delta, 8));
            if (indented && indented->format() == format)
                indented->add(block);
            else
                indented = selected.createList(format);
        }
        else
        {
            indented = nullptr;
            auto format = block.blockFormat();
            format.setIndent(qBound(0, format.indent() + delta, 8));
            selected.setBlockFormat(format);
        }
    }
    cursor.endEditBlock();
}
void FormattingToolbar::clearFormatting()
{
    auto cursor = editor_->textCursor();
    cursor.beginEditBlock();
    const int start = cursor.selectionStart(), end = cursor.selectionEnd();
    for (auto block = cursor.document()->findBlock(start); block.isValid() && block.position() <= end;
         block = block.next())
    {
        if (block.position() == end && end > start)
            break;
        if (auto *list = block.textList())
            list->remove(block);
    }
    cursor.setCharFormat(QTextCharFormat{});
    cursor.setBlockFormat(QTextBlockFormat{});
    cursor.endEditBlock();
    editor_->setTextCursor(cursor);
    if (!cursor.hasSelection())
        editor_->setCurrentCharFormat(QTextCharFormat{});
}
void FormattingToolbar::setInspectorExpanded(bool expanded)
{
    inspectorExpanded_ = expanded;
    inspectorToggle_->setText(expanded ? "Collapse inspector" : "Expand inspector");
    inspectorToggle_->setToolTip(inspectorToggle_->text());
    inspectorToggle_->setIcon(
        uiIcon(expanded ? "chevron_right" : "chevron_left", ThemeManager::instance().colors().text));
    if (auto *button = findChild<QWidget *>("toggleRightPanelButton"))
        button->setAccessibleName(inspectorToggle_->text());
}
void FormattingToolbar::setEditor(QTextEdit *editor)
{
    editor_ = editor;
    for (auto *action : paragraphStyles_)
        action->setEnabled(editor);
    family_->setEnabled(editor);
    size_->setEnabled(editor);
    for (auto *action : icons_.keys())
        action->setEnabled(editor);
    if (!editor)
        return;
    const QSignalBlocker fontBlock(family_), sizeBlock(size_);
    const auto cursor = editor->textCursor();
    const auto format = cursor.charFormat();
    int paragraphStyle = qBound(0, cursor.blockFormat().headingLevel(), 2);
    if (format.fontPointSize() > 0)
        paragraphStyle = qFuzzyCompare(format.fontPointSize(), 22.0)   ? 1
                         : qFuzzyCompare(format.fontPointSize(), 18.0) ? 2
                                                                       : 0;
    for (auto *action : paragraphStyles_)
        action->setChecked(action->data().toInt() == paragraphStyle);
    family_->setCurrentFont(format.font().families().isEmpty() ? editor->document()->defaultFont()
                                                               : format.font());
    const auto defaultFont = editor->document()->defaultFont();
    const qreal defaultPoints =
        defaultFont.pointSizeF() > 0 ? defaultFont.pointSizeF() : QFontInfo(defaultFont).pointSizeF();
    const qreal points = format.fontPointSize() > 0 ? format.fontPointSize()
                         : format.hasProperty(QTextFormat::FontPixelSize)
                             ? format.intProperty(QTextFormat::FontPixelSize) * 72.0 / editor->logicalDpiY()
                             : defaultPoints;
    size_->setValue(qRound(points));
    bold_->setChecked(format.fontWeight() >= QFont::Bold);
    italic_->setChecked(format.fontItalic());
    underline_->setChecked(format.fontUnderline());
    strike_->setChecked(format.fontStrikeOut());
    undo_->setEnabled(editor->document()->isUndoAvailable());
    redo_->setEnabled(editor->document()->isRedoAvailable());
    const auto *list = cursor.currentList();
    bullets_->setChecked(list && list->format().style() == QTextListFormat::ListDisc);
    numbers_->setChecked(list && list->format().style() == QTextListFormat::ListDecimal);
    for (auto *action : alignments_)
        action->setChecked(
            cursor.blockFormat().alignment().testFlag(Qt::AlignmentFlag(action->data().toInt())));
    for (auto *action : spacing_)
        action->setChecked(qRound(cursor.blockFormat().lineHeight()) == action->data().toInt());
}
void FormattingToolbar::refreshIcons()
{
    if (inspectorToggle_)
        setInspectorExpanded(inspectorExpanded_);
    const auto colors = ThemeManager::instance().colors();
    for (auto it = icons_.cbegin(); it != icons_.cend(); ++it)
        it.key()->setIcon(uiIcon(it.value(), colors.text));
    if (textColorAction_)
    {
        textColorAction_->setIcon(
            uiColorIcon("text_color", colors.text, textColor_.isValid() ? textColor_ : colors.text));
        textColorAction_->setData(textColor_);
        textColorAction_->setToolTip(textColor_.isValid() ? "Text color · " + textColor_.name().toUpper()
                                                          : "Text color · Default (follow theme)");
    }
    if (highlightAction_)
    {
        highlightAction_->setIcon(uiColorIcon("highlight", colors.text, highlightColor_));
        highlightAction_->setData(highlightColor_);
        highlightAction_->setToolTip(highlightColor_.alpha()
                                         ? "Highlight color · " + highlightColor_.name().toUpper()
                                         : "No highlight");
    }
}
} // namespace folimere
