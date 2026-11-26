// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_APPLICATION_PROOFING_H
#define FOLIMERE_APPLICATION_PROOFING_H
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QVector>
#include <atomic>
#include <memory>
class Hunspell;
namespace folimere
{
struct SpellingIssue
{
    int start = 0, length = 0;
    QString word;
};
struct SpellingResult
{
    QVector<SpellingIssue> issues;
    QString error;
    bool truncated = false;
};
// One instance belongs to one worker thread. No documents or widgets cross this boundary.
class ProofingEngine
{
  public:
    ProofingEngine();
    ~ProofingEngine();
    static QStringList languages();
    static QString languageName(const QString &code);
    static QString dictionaryDirectory();
    static bool installDictionary(const QString &aff, const QString &dic, QString &error);
    static QVector<SpellingIssue> words(const QString &text);
    SpellingResult check(const QString &text, const QString &language, const QSet<QString> &accepted,
                         const std::atomic_bool *cancel = nullptr);
    QStringList suggestions(const QString &word, const QString &language, QString &error);

  private:
    bool load(const QString &language, QString &error);
    std::unique_ptr<QTemporaryDir> temporary_;
    QString language_;
    std::unique_ptr<Hunspell> engine_;
    QHash<QString, bool> spellingCache_;
    QHash<QString, QVector<SpellingIssue>> tokenCache_;
};
} // namespace folimere

#endif // FOLIMERE_APPLICATION_PROOFING_H
