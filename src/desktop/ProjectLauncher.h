// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_PROJECTLAUNCHER_H
#define FOLIMERE_DESKTOP_PROJECTLAUNCHER_H
#include <QDialog>
class QTreeWidget;
class QStackedWidget;
class QLabel;
class QPushButton;
namespace folimere
{
class ProjectLauncher final : public QDialog
{
    Q_OBJECT
  public:
    enum class Request
    {
        Open,
        Tutorial,
        Recovery
    };
    explicit ProjectLauncher(QWidget *parent = nullptr);
    Request request() const
    {
        return request_;
    }
    QString selectedPath() const
    {
        return selectedPath_;
    }
    QString relocatedFrom() const
    {
        return relocatedFrom_;
    }

  private:
    void applyTheme();
    void refresh();
    void openSelected();
    void browse(bool relocate = false);
    void createProject();
    void selectPath(const QString &path);
    QTreeWidget *projects_;
    QStackedWidget *pages_;
    QLabel *message_, *folder_;
    QPushButton *open_, *locate_, *recovery_;
    Request request_ = Request::Open;
    QString selectedPath_, relocatedFrom_;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_PROJECTLAUNCHER_H
