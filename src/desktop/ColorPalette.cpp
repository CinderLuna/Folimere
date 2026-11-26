// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/ColorPalette.h"
#include <QAction>
#include <QGridLayout>
#include <QKeyEvent>
#include <QToolButton>

namespace folimere
{
ColorPalette::ColorPalette(bool highlight, QWidget *parent) : QWidget(parent)
{
    setObjectName(highlight ? "highlightPalette" : "textColorPalette");
    setAccessibleName(highlight ? "Highlight colors" : "Text colors");
    setFocusPolicy(Qt::StrongFocus);
    auto *grid = new QGridLayout(this);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setSpacing(4);
    // Common colors first, followed by neutrals, saturated hues and softer tints.
    const QStringList common = highlight ? QStringList{"#F2DA70", "#FFFF00", "#B8F279", "#79E6C2", "#7DDCF2",
                                                       "#B6C4FF", "#E7B4FA", "#FFB5D4", "#FFCB92", "#E1E7ED"}
                                         : QStringList{"#C44545", "#3973B9", "#7A8E40", "#F2DA70", "#9873BD",
                                                       "#000000", "#FFFFFF", "#434343", "#808080", "#B7B7B7"};
    const QStringList extended{
        "#FFFFFF", "#F2F2F2", "#D9D9D9", "#BFBFBF", "#A6A6A6", "#808080", "#595959", "#404040", "#262626",
        "#000000", "#C00000", "#FF0000", "#FF6B35", "#FFC000", "#FFFF00", "#92D050", "#00B050", "#00B0F0",
        "#0070C0", "#7030A0", "#F4CCCC", "#FCE5CD", "#FFF2CC", "#D9EAD3", "#D0E0E3", "#CFE2F3", "#D9D2E9",
        "#EAD1DC", "#F8CBDD", "#E2EFDA", "#EA9999", "#F9CB9C", "#FFE599", "#B6D7A8", "#A2C4C9", "#9FC5E8",
        "#B4A7D6", "#D5A6BD", "#A9D18E", "#9DC3E6", "#990000", "#B45F06", "#7F6000", "#274E13", "#134F5C",
        "#0B5394", "#351C75", "#741B47", "#C44545", "#3973B9", "#7A8E40", "#9873BD", "#F2DA70"};
    QStringList entries = common;
    for (const auto &hex : extended)
        if (!entries.contains(hex))
            entries << hex;
    for (const auto &hex : entries)
    {
        const QColor color(hex);
        QString name = hex;
        if (hex == "#C44545")
            name = "Red";
        if (hex == "#3973B9")
            name = "Blue";
        if (hex == "#7A8E40")
            name = "Olive";
        if (hex == "#F2DA70")
            name = "Yellow";
        if (hex == "#9873BD")
            name = "Purple";
        auto *action = new QAction(name, this);
        action->setObjectName((highlight ? "highlight" : "textColor") + name);
        action->setData(color);
        auto *button = new QToolButton(this);
        button->setObjectName((highlight ? "highlightSwatch" : "textColorSwatch") + name);
        button->setAccessibleName(name == hex ? hex : name + " " + hex);
        button->setToolTip(button->accessibleName());
        button->setFixedSize(24, 24);
        button->setCheckable(true);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setStyleSheet(
            QString("QToolButton { background:%1; padding:0; border:1px solid #777777; border-radius:2px; }"
                    "QToolButton:checked { border:3px solid palette(text); }"
                    "QToolButton:focus,QToolButton:hover { border:2px solid palette(highlighted-text); }")
                .arg(hex));
        button->installEventFilter(this);
        grid->addWidget(button, swatches_.size() / columns_, swatches_.size() % columns_);
        swatches_ << button;
        colors_ << color;
        connect(button, &QToolButton::clicked, action, &QAction::trigger);
        connect(action, &QAction::triggered, this,
                [this, color]
                {
                    setColor(color);
                    emit colorChosen(color);
                });
    }
}
void ColorPalette::setColor(const QColor &color)
{
    selected_ = color;
    for (int index = 0; index < swatches_.size(); ++index)
    {
        swatches_[index]->setChecked(colors_[index] == selected_);
        if (colors_[index] == selected_)
            setFocusProxy(swatches_[index]);
    }
}
void ColorPalette::focusSelected()
{
    for (auto *button : swatches_)
        if (button->isChecked())
        {
            button->setFocus(Qt::PopupFocusReason);
            return;
        }
    if (!swatches_.isEmpty())
        swatches_.first()->setFocus(Qt::PopupFocusReason);
}
bool ColorPalette::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::KeyPress)
    {
        auto *button = qobject_cast<QToolButton *>(object);
        const int index = swatches_.indexOf(button);
        auto *key = static_cast<QKeyEvent *>(event);
        int next = index;
        switch (key->key())
        {
        case Qt::Key_Left:
            --next;
            break;
        case Qt::Key_Right:
            ++next;
            break;
        case Qt::Key_Up:
            next -= columns_;
            break;
        case Qt::Key_Down:
            next += columns_;
            break;
        case Qt::Key_Home:
            next = 0;
            break;
        case Qt::Key_End:
            next = swatches_.size() - 1;
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            button->click();
            return true;
        default:
            return QWidget::eventFilter(object, event);
        }
        if (index >= 0)
            swatches_[qBound(0, next, int(swatches_.size()) - 1)]->setFocus();
        return true;
    }
    return QWidget::eventFilter(object, event);
}
} // namespace folimere
