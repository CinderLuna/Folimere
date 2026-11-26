// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_TUTORIALCOACH_H
#define FOLIMERE_DESKTOP_TUTORIALCOACH_H
#include <QObject>
#include <QPointer>
#include <QRect>
class QWidget;
class QLabel;
class QPushButton;
namespace folimere
{
// Window-owned, event-driven coach marks. Targets stay interactive; no story data is owned here.
class TutorialCoach : public QObject
{
    Q_OBJECT
  public:
    explicit TutorialCoach(QWidget *host);
    ~TutorialCoach() override;
    void present(QWidget *target, const QString &title, const QString &text, int step, int count,
                 const QString &action = {}, QRect region = {});
    void stop();
    bool isRunning() const
    {
        return running_;
    }
    QWidget *target() const;
  signals:
    void nextRequested();
    void backRequested();
    void actionRequested();
    void dismissed();

  protected:
    bool eventFilter(QObject *object, QEvent *event) override;

  private:
    void arrange();
    void scheduleArrange();
    QPointer<QWidget> host_, target_, shade_, bubble_;
    QLabel *heading_, *message_, *counter_;
    QPushButton *back_, *next_, *try_;
    QRect region_;
    bool running_ = false, pending_ = false;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_TUTORIALCOACH_H
