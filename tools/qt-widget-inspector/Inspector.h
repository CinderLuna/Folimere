#pragma once
#include <QObject>
#include <QPointer>
#include <QVector>
class QWidget;
class QLabel;
class QToolButton;

namespace qtinspector
{
// Owned by QApplication. GUI thread only. No application-specific dependencies.
class Inspector final : public QObject
{
    Q_OBJECT
  public:
    static Inspector *install();
    static QString report(const QWidget *widget);
    void setPicking(bool enabled);
    bool isPicking() const
    {
        return picking_;
    }
    QWidget *selectedWidget() const;

  protected:
    bool eventFilter(QObject *object, QEvent *event) override;

  private:
    explicit Inspector(QObject *parent);
    void attach(QWidget *window);
    void highlight(QWidget *widget);
    void copySelection();
    void track(QWidget *widget);
    bool isInternal(const QWidget *widget) const;
    void toggleVisible();
    struct Tracking
    {
        QPointer<QWidget> widget;
        bool mouseTracking;
    };
    QVector<Tracking> tracking_;
    QPointer<QWidget> bar_, outline_, selected_, hovered_;
    QPointer<QToolButton> selectButton_;
    QPointer<QLabel> status_;
    QString selectedItem_;
    bool picking_ = false, visible_ = true;
};
} // namespace qtinspector
