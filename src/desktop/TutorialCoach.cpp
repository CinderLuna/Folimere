// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/TutorialCoach.h"
#include "desktop/Theme.h"
#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace folimere
{
namespace
{
class Spotlight : public QWidget
{
    Q_OBJECT
  public:
    QRect highlight;
    explicit Spotlight(QWidget *parent) : QWidget(parent)
    {
        setObjectName("tutorialSpotlight");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setStyleSheet("QWidget#tutorialSpotlight { background:transparent; }");
        setFocusPolicy(Qt::NoFocus);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath path;
        path.setFillRule(Qt::OddEvenFill);
        path.addRect(rect());
        path.addRoundedRect(highlight, 7, 7);
        painter.fillPath(path, QColor(0, 0, 0, 105));
        painter.setPen(QPen(ThemeManager::instance().colors().accent, 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(highlight.adjusted(1, 1, -1, -1), 7, 7);
    }
};
class SpeechBubble : public QWidget
{
    Q_OBJECT
  public:
    explicit SpeechBubble(QWidget *parent) : QWidget(parent)
    {
        setObjectName("tutorialBubble");
        setAttribute(Qt::WA_NoSystemBackground);
        setStyleSheet("QWidget#tutorialBubble { background:transparent; }");
    }
    void paintEvent(QPaintEvent *) override
    {
        const auto colors = ThemeManager::instance().colors();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath shape;
        shape.addRoundedRect(QRectF(98, 1, width() - 100, height() - 2), 14, 14);
        QPainterPath tail;
        tail.moveTo(100, 32);
        tail.lineTo(87, 43);
        tail.lineTo(100, 54);
        tail.closeSubpath();
        shape = shape.united(tail);
        painter.setPen(QPen(colors.accent, 1.5));
        painter.setBrush(colors.panel);
        painter.drawPath(shape);
    }
};
} // namespace
QWidget *TutorialCoach::target() const
{
    return target_;
}
TutorialCoach::TutorialCoach(QWidget *host) : QObject(host), host_(host)
{
    setObjectName("tutorialCoach");
    shade_ = new Spotlight(host);
    bubble_ = new SpeechBubble(host);
    bubble_->setAccessibleName("Guided tutorial");
    auto *layout = new QHBoxLayout(bubble_);
    layout->setContentsMargins(0, 16, 16, 14);
    layout->setSpacing(20);
    auto *mascot = new QLabel;
    mascot->setObjectName("tutorialMascot");
    mascot->setAccessibleName("Cinderluna mascot");
    mascot->setFixedSize(88, 100);
    // Preserve the supplied right-facing artwork: mascot left, speech to the right.
    mascot->setPixmap(QIcon(":/brand/cinderluna-mascot.svg").pixmap(88, 88));
    mascot->setAlignment(Qt::AlignTop);
    mascot->setStyleSheet("background:transparent;");
    layout->addWidget(mascot, 0, Qt::AlignTop);
    auto *text = new QVBoxLayout;
    layout->addLayout(text, 1);
    counter_ = new QLabel;
    counter_->setObjectName("tutorialStepCounter");
    heading_ = new QLabel;
    heading_->setObjectName("tutorialStepTitle");
    heading_->setTextFormat(Qt::PlainText);
    heading_->setWordWrap(true);
    heading_->setStyleSheet("font-weight:bold; background:transparent;");
    message_ = new QLabel;
    message_->setObjectName("tutorialStepMessage");
    message_->setWordWrap(true);
    message_->setTextFormat(Qt::PlainText);
    message_->setStyleSheet("background:transparent;");
    counter_->setStyleSheet("background:transparent;");
    text->addWidget(counter_);
    text->addWidget(heading_);
    text->addWidget(message_);
    auto *controls = new QHBoxLayout;
    text->addLayout(controls);
    const auto button = [controls](const QString &title, const QString &id)
    {
        auto *result = new QPushButton(title);
        result->setObjectName(id);
        result->setAutoDefault(false);
        controls->addWidget(result);
        return result;
    };
    back_ = button("Back", "tutorialBack");
    try_ = button("Try it", "tutorialTry");
    next_ = button("Next", "tutorialNext");
    auto *skip = button("Close", "tutorialClose");
    connect(back_, &QPushButton::clicked, this, &TutorialCoach::backRequested);
    connect(next_, &QPushButton::clicked, this, &TutorialCoach::nextRequested);
    connect(try_, &QPushButton::clicked, this, &TutorialCoach::actionRequested);
    connect(skip, &QPushButton::clicked, this,
            [this]
            {
                stop();
                emit dismissed();
            });
    connect(&ThemeManager::instance(), &ThemeManager::changed, this,
            [this]
            {
                if (shade_)
                    shade_->update();
                if (bubble_)
                    bubble_->update();
            });
    shade_->hide();
    bubble_->hide();
    qApp->installEventFilter(this);
}
TutorialCoach::~TutorialCoach()
{
    delete shade_.data();
    delete bubble_.data();
}
void TutorialCoach::present(QWidget *target, const QString &title, const QString &text, int step, int count,
                            const QString &action, QRect region)
{
    target_ = target;
    region_ = region;
    heading_->setText(title);
    message_->setText(text);
    bubble_->setAccessibleDescription(title + ". " + text);
    counter_->setText(QString("%1 / %2 · Cinderluna’s guided tour").arg(step + 1).arg(count));
    back_->setEnabled(step > 0);
    next_->setText(step + 1 == count ? "Finish" : "Next");
    try_->setVisible(!action.isEmpty());
    try_->setText(action);
    running_ = true;
    arrange();
    scheduleArrange();
}
void TutorialCoach::stop()
{
    running_ = false;
    if (shade_)
        shade_->hide();
    if (bubble_)
        bubble_->hide();
}
void TutorialCoach::scheduleArrange()
{
    if (pending_ || !running_)
        return;
    pending_ = true;
    QTimer::singleShot(0, this,
                       [this]
                       {
                           pending_ = false;
                           arrange();
                       });
}
void TutorialCoach::arrange()
{
    if (!host_ || !shade_ || !bubble_)
        return;
    if (!running_ || !target_ || !target_->isVisible() || !host_->isVisible() ||
        QApplication::activeModalWidget())
    {
        shade_->hide();
        bubble_->hide();
        return;
    }
    auto area = region_.isEmpty() ? target_->rect() : region_;
    area.moveTopLeft(target_->mapTo(host_, area.topLeft()));
    for (auto *parent = target_->parentWidget(); parent && parent != host_; parent = parent->parentWidget())
        area = area.intersected(QRect(parent->mapTo(host_, QPoint()), parent->size()));
    area = area.adjusted(-4, -4, 4, 4).intersected(host_->rect().adjusted(3, 3, -3, -3));
    if (area.isEmpty())
    {
        shade_->hide();
        bubble_->hide();
        return;
    }
    auto *spotlight = static_cast<Spotlight *>(shade_.data());
    spotlight->highlight = area;
    spotlight->setProperty("highlightRect", area);
    spotlight->setGeometry(host_->rect());
    spotlight->update();
    bubble_->setFixedWidth(qMax(120, qMin(510, host_->width() - 24)));
    bubble_->adjustSize();
    const int width = bubble_->width(), height = bubble_->height();
    QPoint position(area.right() + 14, area.top());
    if (position.x() + width > host_->width() - 12)
        position = QPoint(area.left() - width - 14, area.top());
    if (position.x() < 12)
        position = QPoint(area.left(), area.bottom() + 14);
    if (position.y() + height > host_->height() - 12)
        position.setY(area.top() - height - 14);
    position.setX(qBound(12, position.x(), qMax(12, host_->width() - width - 12)));
    position.setY(qBound(12, position.y(), qMax(12, host_->height() - height - 12)));
    bubble_->move(position);
    shade_->show();
    shade_->raise();
    bubble_->show();
    bubble_->raise();
}
bool TutorialCoach::eventFilter(QObject *object, QEvent *event)
{
    if (running_)
    {
        const auto type = event->type();
        if (type == QEvent::Show || type == QEvent::Hide || type == QEvent::WindowActivate ||
            type == QEvent::WindowDeactivate || type == QEvent::Resize || type == QEvent::Move ||
            type == QEvent::LayoutRequest || type == QEvent::WindowStateChange)
        {
            auto *widget = qobject_cast<QWidget *>(object);
            if (widget && (widget == host_ || widget == target_ ||
                           (target_ && widget->isAncestorOf(target_)) || widget->isWindow()))
                scheduleArrange();
        }
    }
    return QObject::eventFilter(object, event);
}
} // namespace folimere

#include "TutorialCoach.moc"
