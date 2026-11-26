// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_PROOFINGCONTROLLER_H
#define FOLIMERE_DESKTOP_PROOFINGCONTROLLER_H
#include "application/Proofing.h"
#include <QObject>
#include <QPointer>
#include <QThread>
#include <QTimer>
#include <QUuid>
#include <functional>
class QStackedWidget;
class QMenu;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QCheckBox;
class QTextDocument;
class QTextEdit;
namespace folimere
{
class MainWindow;
class ProofingWorker;
class ProofingController final : public QObject
{
    Q_OBJECT
  public:
    ProofingController(MainWindow *window, QStackedWidget *pages);
    ~ProofingController() override;
    void addMenu(QMenu *edit);
    void reset();
    void selectionChanged();
    void attachDocument(QUuid id, QTextDocument *document);

  private:
    struct Review
    {
        QString text, language;
        QVector<SpellingIssue> issues;
    };
    void refresh();
    void updateLanguages();
    void start(bool manuscript, bool explicitReview = true);
    void next();
    void cancel();
    void invalidate(QUuid id);
    void decorate();
    void populate();
    void showPanel();
    void selectIssue();
    bool currentIssue(QUuid &scene, SpellingIssue &issue) const;
    void reveal(QUuid id, const SpellingIssue &issue);
    void replace(QUuid id, const SpellingIssue &issue, const QString &replacement);
    void ignore(QUuid id, const SpellingIssue &issue, int scope);
    void contextMenu(QTextEdit *editor, QPoint position);
    void suggest(QUuid id, const SpellingIssue &issue, std::function<void(QStringList)> completed);
    QString language(QUuid id) const;
    QString text(QUuid id) const;
    QSet<QString> vocabulary(const QString &language) const;
    MainWindow *window_;
    ProofingWorker *worker_;
    QThread thread_;
    QTimer debounce_;
    QComboBox *projectLanguage_, *sceneLanguage_, *suggestions_;
    QCheckBox *live_;
    QLabel *message_;
    QListWidget *issues_;
    QPushButton *replace_, *stop_;
    QUuid displayedScene_, displayedPath_;
    QHash<QUuid, Review> reviews_;
    QHash<QUuid, QString> lastTexts_;
    QHash<QUuid, QSet<QString>> ignored_;
    QList<QUuid> queue_;
    std::shared_ptr<std::atomic_bool> cancelled_;
    quint64 generation_ = 0, suggestionGeneration_ = 0;
    bool explicit_ = false, manuscript_ = false, updating_ = false;
    int completed_ = 0, total_ = 0, skipped_ = 0;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_PROOFINGCONTROLLER_H
