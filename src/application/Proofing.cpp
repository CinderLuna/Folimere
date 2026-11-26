// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Proofing.h"
#include "storage/FileLimits.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTextBoundaryFinder>
#include <hunspell.hxx>
#include <utility>

static void initializeProofingResources()
{
    Q_INIT_RESOURCE(proofing_dictionaries);
}
namespace folimere
{
namespace
{
bool validLanguageCode(const QString &code)
{
    return QRegularExpression("\\A[A-Za-z0-9_-]{2,64}\\z").match(code).hasMatch() &&
           code.compare("none", Qt::CaseInsensitive) != 0;
}
bool validDictionary(const QByteArray &affixes, const QByteArray &dictionary, QString &error)
{
    QStringDecoder affixDecoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless),
        wordDecoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString affixText = affixDecoder.decode(affixes);
    const QString wordText = wordDecoder.decode(dictionary);
    bool countOk = false;
    const auto header = wordText.section('\n', 0, 0).trimmed();
    const auto count = header.toULongLong(&countOk);
    if (affixDecoder.hasError() || wordDecoder.hasError() ||
        !QRegularExpression("(?m)^SET[ \\t]+UTF-8[ \\t]*\\r?$",
                            QRegularExpression::CaseInsensitiveOption)
             .match(affixText)
             .hasMatch() ||
        !QRegularExpression("\\A[0-9]+\\z").match(header).hasMatch() || !countOk || count == 0 ||
        count > 10000000 || count > quint64(dictionary.size()))
    {
        error = "Choose a UTF-8 Hunspell dictionary pair with a positive word-count header.";
        return false;
    }
    return true;
}
} // namespace

ProofingEngine::ProofingEngine()
{
    initializeProofingResources();
}
ProofingEngine::~ProofingEngine() = default;
QString ProofingEngine::dictionaryDirectory()
{
    return QSettings()
        .value("proofing/dictionaryDirectory",
               QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/dictionaries")
        .toString();
}
QStringList ProofingEngine::languages()
{
    QStringList result{"en_US", "en_GB"};
    QDir root(dictionaryDirectory());
    for (const auto &code : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (validLanguageCode(code) && QFile::exists(root.filePath(code + "/" + code + ".aff")) &&
            QFile::exists(root.filePath(code + "/" + code + ".dic")) && !result.contains(code))
            result << code;
    return result;
}
QString ProofingEngine::languageName(const QString &code)
{
    if (code == "none")
        return "Do not check";
    if (code == "en_US")
        return "English (United States)";
    if (code == "en_GB")
        return "English (United Kingdom)";
    return code;
}
bool ProofingEngine::installDictionary(const QString &aff, const QString &dic, QString &error)
{
    error.clear();
    const QFileInfo affInfo(aff), dicInfo(dic);
    const auto code = affInfo.completeBaseName();
    if (affInfo.suffix().compare("aff", Qt::CaseInsensitive) != 0 ||
        dicInfo.suffix().compare("dic", Qt::CaseInsensitive) != 0 || !validLanguageCode(code) ||
        dicInfo.completeBaseName() != code || languages().contains(code, Qt::CaseInsensitive))
    {
        error = "Choose matching .aff/.dic filenames with a new language code (for example fr_FR). Installed "
                "dictionaries are not overwritten.";
        return false;
    }
    QFile af(aff), df(dic);
    if (!af.open(QIODevice::ReadOnly) || !df.open(QIODevice::ReadOnly))
    {
        error = "The dictionary files could not be read.";
        return false;
    }
    if (af.size() > 16 * 1024 * 1024 || df.size() > 64 * 1024 * 1024)
    {
        error = "This dictionary exceeds the supported import size (16 MB affixes / 64 MB words).";
        return false;
    }
    QByteArray a;
    QByteArray d;
    if (!readBoundedFile(af, 16 * 1024 * 1024, a, error) || !readBoundedFile(df, 64 * 1024 * 1024, d, error))
        return false;
    if (!validDictionary(a, d, error))
        return false;
    QDir().mkpath(dictionaryDirectory());
    QTemporaryDir staging(dictionaryDirectory() + "/.import-XXXXXX");
    if (!staging.isValid())
    {
        error = "The dictionary folder is not writable.";
        return false;
    }
    for (const auto &part : {qMakePair(QString(".aff"), a), qMakePair(QString(".dic"), d)})
    {
        QSaveFile file(staging.path() + "/" + code + part.first);
        file.setDirectWriteFallback(false);
        if (!file.open(QIODevice::WriteOnly) || file.write(part.second) != part.second.size() ||
            !file.commit())
        {
            error = file.errorString();
            return false;
        }
    }
    if (!QDir().rename(staging.path(), dictionaryDirectory() + "/" + code))
    {
        error = "Could not install the dictionary. No existing dictionary was changed.";
        return false;
    }
    staging.setAutoRemove(false);
    return true;
}
bool ProofingEngine::load(const QString &language, QString &error)
{
    if (engine_ && language_ == language)
        return true;
    engine_.reset();
    language_.clear();
    spellingCache_.clear();
    if (!languages().contains(language))
    {
        error = "Dictionary unavailable: " + language +
                ". Select an installed language or import its UTF-8 dictionary pair.";
        return false;
    }
    QString base = dictionaryDirectory() + "/" + language + "/" + language;
    if (language == "en_US" || language == "en_GB")
    {
        if (!temporary_)
        {
            const auto configuredTemp =
                QSettings().value("proofing/temporaryDirectory", QDir::tempPath()).toString().trimmed();
            const auto tempRoot = configuredTemp.isEmpty() ? QDir::tempPath() : configuredTemp;
            temporary_ = std::make_unique<QTemporaryDir>(tempRoot + "/folimere-proofing-XXXXXX");
        }
        if (!temporary_->isValid())
        {
            error = "Unable to prepare the bundled dictionary.";
            return false;
        }
        base = temporary_->path() + "/" + language;
        for (const auto &extension : {".aff", ".dic"})
        {
            if (QFile::exists(base + extension))
                continue;
            QFile source(":/proofing/" + language + extension);
            QSaveFile target(base + extension);
            target.setDirectWriteFallback(false);
            if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly))
            {
                error = "Unable to prepare the bundled dictionary: " + source.errorString() + " / " +
                        target.errorString();
                return false;
            }
            const auto bytes = source.readAll();
            if (target.write(bytes) != bytes.size() || !target.commit())
            {
                error = target.errorString();
                return false;
            }
        }
    }
#ifdef Q_OS_WIN
    const auto affPath = (base + ".aff").toUtf8(), dicPath = (base + ".dic").toUtf8();
#else
    const auto affPath = QFile::encodeName(base + ".aff"), dicPath = QFile::encodeName(base + ".dic");
#endif
    engine_ = std::make_unique<Hunspell>(affPath.constData(), dicPath.constData());
    if (QString::fromLatin1(engine_->get_dict_encoding()).compare("UTF-8", Qt::CaseInsensitive) != 0)
    {
        engine_.reset();
        error = "This release supports UTF-8 Hunspell dictionaries only.";
        return false;
    }
    language_ = language;
    return true;
}
QVector<SpellingIssue> ProofingEngine::words(const QString &text)
{
    QVector<SpellingIssue> result;
    // Unicode word boundaries handle script-specific segmentation. Join apostrophe words
    // (including curly apostrophes) without treating UTF-16 code units as characters.
    QTextBoundaryFinder finder(QTextBoundaryFinder::Word, text);
    int start = -1;
    for (int end = 0; end != -1; end = finder.toNextBoundary())
    {
        const auto reasons = finder.boundaryReasons();
        if ((reasons & QTextBoundaryFinder::EndOfItem) && start >= 0 && end > start)
        {
            const auto word = text.mid(start, end - start);
            bool letter = false;
            for (const auto c : word)
                letter |= c.isLetter();
            if (letter && word.size() <= 128)
            {
                if (!result.isEmpty() && start == result.last().start + result.last().length + 1 &&
                    (text.at(start - 1) == QChar('\'') || text.at(start - 1) == QChar(0x2019)))
                {
                    auto &last = result.last();
                    last.length = end - last.start;
                    last.word = text.mid(last.start, last.length);
                }
                else
                    result.append({start, end - start, word});
            }
            start = -1;
        }
        if (reasons & QTextBoundaryFinder::StartOfItem)
            start = end;
    }
    return result;
}
SpellingResult ProofingEngine::check(const QString &text, const QString &language,
                                     const QSet<QString> &accepted, const std::atomic_bool *cancel)
{
    SpellingResult result;
    if (language == "none" || (cancel && cancel->load()))
        return result;
    if (!load(language, result.error))
        return result;
    // Cached word verdicts avoid repeated Hunspell work in unchanged prose.
    int offset = 0;
    for (const auto &paragraph : text.split('\n'))
    {
        if (cancel && cancel->load())
            return {};
        QVector<SpellingIssue> tokens;
        if (tokenCache_.contains(paragraph))
            tokens = tokenCache_.value(paragraph);
        else
        {
            tokens = words(paragraph);
            if (paragraph.size() <= 8192)
            {
                if (tokenCache_.size() >= 512)
                    tokenCache_.clear();
                tokenCache_.insert(paragraph, tokens);
            }
        }
        for (auto token : std::as_const(tokens))
        {
            if (cancel && cancel->load())
                return {};
            const auto normalized =
                token.word.normalized(QString::NormalizationForm_C).replace(QChar(0x2019), QChar('\''));
            if (accepted.contains(normalized.toCaseFolded()))
                continue;
            // Do not report foreign-script prose as English misspellings.
            bool foreign = false;
            if (language.startsWith("en_"))
                for (auto c : normalized)
                    foreign |= c.isLetter() && c.script() != QChar::Script_Latin;
            if (foreign)
                continue;
            if (!spellingCache_.contains(normalized))
            {
                if (spellingCache_.size() >= 20000)
                    spellingCache_.clear();
                spellingCache_.insert(normalized, engine_->spell(normalized.toUtf8().toStdString()));
            }
            if (!spellingCache_.value(normalized))
            {
                token.start += offset;
                result.issues << token;
                if (result.issues.size() >= 2000)
                {
                    result.truncated = true;
                    return result;
                }
            }
        }
        offset += paragraph.size() + 1;
    }
    return result;
}
QStringList ProofingEngine::suggestions(const QString &word, const QString &language, QString &error)
{
    QStringList result;
    if (!load(language, error))
        return result;
    const auto normalized = word.normalized(QString::NormalizationForm_C).replace(QChar(0x2019), QChar('\''));
    for (const auto &suggestion : engine_->suggest(normalized.toUtf8().toStdString()))
    {
        result << QString::fromUtf8(suggestion.data(), int(suggestion.size()));
        if (result.size() == 12)
            break;
    }
    return result;
}
} // namespace folimere
