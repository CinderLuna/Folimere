#include "application/Proofing.h"
#include "desktop/MainWindow.h"
#include "desktop/ManuscriptEditor.h"
#include "desktop/ProofingController.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QtTest>
#include <algorithm>
using namespace folimere;
class ProofingTests : public QObject
{
    Q_OBJECT
    QTemporaryDir settings_{QDir::tempPath() + "/folimere-check-proofing-XXXXXX"};
    Project sample() const
    {
        auto project = Project::sample();
        project.proofingLanguage = "en_US";
        project.scenes[0].html = "<p>Before <b>speling</b> after.</p>";
        return project;
    }
  private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName("FolimereProofingTests");
        QCoreApplication::setApplicationName("ProofingTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings_.path());
    }
    void init()
    {
        QSettings().clear();
        QSettings().setValue("proofing/live", false);
        QSettings().setValue("proofing/temporaryDirectory", settings_.path());
        QSettings().setValue("proofing/dictionaryDirectory", settings_.path() + "/dictionaries");
        QSettings().setValue("recovery/directory", settings_.path() + "/recovery");
    }
    void nativeEngineHandlesVocabularySuggestionsAndUnicodeOffsets()
    {
        ProofingEngine engine;
        const auto input = QString::fromUtf8("🚂 Before speling after. हिन्दी 日本語 café don't don’t é");
        const auto result = engine.check(input, "en_US", {});
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        auto found = std::find_if(result.issues.begin(), result.issues.end(),
                                  [](auto issue) { return issue.word == "speling"; });
        QVERIFY(found != result.issues.end());
        QCOMPARE(found->start, input.indexOf("speling"));
        QCOMPARE(input.mid(found->start, found->length), QString("speling"));
        for (const auto &issue : result.issues)
            QVERIFY(!issue.word.contains(QString::fromUtf8("हिन्दी")));
        QString error;
        QVERIFY(engine.suggestions("speling", "en_US", error).contains("spelling"));
        QVERIFY(engine.check("speling", "en_US", {"speling"}).issues.isEmpty());
        QVERIFY(engine.check("speling", "none", {}).issues.isEmpty());
        QVERIFY(!engine.check("speling", "missing_dictionary", {}).error.isEmpty());
        std::atomic_bool cancelled(true);
        QVERIFY(engine.check("speling", "en_US", {}, &cancelled).issues.isEmpty());
        const auto tokens = ProofingEngine::words(QString::fromUtf8("don't don’t é 🚂"));
        QCOMPARE(tokens.size(), 3);
        QCOMPARE(tokens[0].word, QString("don't"));
        QCOMPARE(tokens[1].word, QString::fromUtf8("don’t"));
    }
    void proofingSettingsRoundTripAndMalformedSettingsStayUntouched()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-dictionary-XXXXXX");
        QVERIFY(directory.isValid());
        auto project = sample();
        project.proofingWords = {"Cinderluna", "Folimere"};
        project.scenes[0].proofingLanguage = "en_GB";
        const auto path = directory.filePath("proofing.folimere");
        QString error;
        QVERIFY2(ProjectStore::save(path, project, {}, error), qPrintable(error));
        Project loaded;
        QVERIFY(ProjectStore::load(path, loaded, error));
        QCOMPARE(loaded.proofingLanguage, project.proofingLanguage);
        QCOMPARE(loaded.proofingWords, project.proofingWords);
        QCOMPARE(loaded.scenes[0].proofingLanguage, QString("en_GB"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto object = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        object["proofing"] = QJsonObject{{"language", "en_US"}, {"words", true}};
        const auto malformed = QJsonDocument(object).toJson();
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(malformed);
        file.close();
        QVERIFY(!ProjectStore::load(path, loaded, error));
        QVERIFY(!ProjectStore::save(path, project, ProjectStore::digest(path), error));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), malformed);
        project.proofingWords = {QString(129, 'a')};
        QVERIFY(!project.validate(error));
    }
    void dictionaryInstallIsAtomicAndDoesNotOverwrite()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-dictionary-XXXXXX");
        QVERIFY(directory.isValid());
        const auto code = QString("test_") + QUuid::createUuid().toString(QUuid::Id128);
        const auto aff = directory.filePath(code + ".aff"), dic = directory.filePath(code + ".dic");
        QFile a(aff), d(dic);
        QVERIFY(a.open(QIODevice::WriteOnly));
        a.write("SET UTF-8\n");
        a.close();
        QVERIFY(d.open(QIODevice::WriteOnly));
        d.write("1\nfolimere\n");
        d.close();
        QString error;
        QVERIFY2(ProofingEngine::installDictionary(aff, dic, error), qPrintable(error));
        QVERIFY(ProofingEngine::languages().contains(code));
        QVERIFY(!ProofingEngine::installDictionary(aff, dic, error));
        ProofingEngine engine;
        QVERIFY(engine.check("folimere", code, {}).issues.isEmpty());
        QVERIFY(QFile::remove(ProofingEngine::dictionaryDirectory() + "/" + code + "/" + code + ".aff"));
        QVERIFY(QFile::remove(ProofingEngine::dictionaryDirectory() + "/" + code + "/" + code + ".dic"));
        QDir().rmdir(ProofingEngine::dictionaryDirectory() + "/" + code);
    }
    void invalidDictionaryImportsDoNotInstallUnusableLanguages()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-dictionary-XXXXXX");
        QVERIFY(directory.isValid());
        const auto code = QString("invalid_") + QUuid::createUuid().toString(QUuid::Id128);
        const auto aff = directory.filePath(code + ".aff"), dic = directory.filePath(code + ".dic");
        QFile a(aff), d(dic);
        QVERIFY(a.open(QIODevice::WriteOnly));
        a.write("SET UTF-8\n");
        a.close();
        for (const auto &bytes :
             {QByteArray("-1\nword\n"), QByteArray("99999999999999999\nword\n"),
              QByteArray("1\nwo") + char(0xff) + "rd\n", QByteArray("1\nword") + char(0xc3)})
        {
            QVERIFY(d.open(QIODevice::WriteOnly | QIODevice::Truncate));
            d.write(bytes);
            d.close();
            QString error;
            QVERIFY(!ProofingEngine::installDictionary(aff, dic, error));
            QVERIFY(!error.isEmpty());
            QVERIFY(!ProofingEngine::languages().contains(code));
            QVERIFY(!QFileInfo::exists(ProofingEngine::dictionaryDirectory() + "/" + code));
        }
        const auto reservedAff = directory.filePath("none.aff"), reservedDic = directory.filePath("none.dic");
        QVERIFY(QFile::copy(aff, reservedAff));
        QFile reserved(reservedDic);
        QVERIFY(reserved.open(QIODevice::WriteOnly));
        reserved.write("1\nword\n");
        reserved.close();
        QString error;
        QVERIFY(!ProofingEngine::installDictionary(reservedAff, reservedDic, error));
        QVERIFY(!ProofingEngine::languages().contains("none"));
    }
    void dictionaryRegistrySkipsCodesThatCannotBeSavedInAProject()
    {
        const auto code = QString("bad language");
        const auto directory = ProofingEngine::dictionaryDirectory() + "/" + code;
        QVERIFY(QDir().mkpath(directory));
        QFile aff(directory + "/" + code + ".aff"), dic(directory + "/" + code + ".dic");
        QVERIFY(aff.open(QIODevice::WriteOnly));
        aff.write("SET UTF-8\n");
        aff.close();
        QVERIFY(dic.open(QIODevice::WriteOnly));
        dic.write("1\nword\n");
        dic.close();
        QVERIFY(!ProofingEngine::languages().contains(code));
    }
    void formatOnlyChangesDoNotDiscardIssuesAfterAProofingReset()
    {
        MainWindow window;
        window.loadProject(sample());
        window.findChild<ProofingController *>()->reset();
        window.findChild<QAction *>("checkSpelling")->trigger();
        auto *issues = window.findChild<QListWidget *>("proofingIssues");
        QTRY_COMPARE_WITH_TIMEOUT(issues->count(), 1, 10000);
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        QTextCursor cursor = editor->document()->find("speling");
        QTextCharFormat format;
        format.setFontItalic(true);
        cursor.mergeCharFormat(format);
        QCOMPARE(cursor.charFormat().fontItalic(), true);
        QCOMPARE(issues->count(), 1);
        QVERIFY(!editor->extraSelections().isEmpty());
    }
    void projectVocabularyLimitDoesNotMakeTheProjectUnsavable()
    {
        auto project = sample();
        for (int i = 0; i < 50000; ++i)
            project.proofingWords << "accepted";
        MainWindow window;
        window.loadProject(project);
        window.findChild<QAction *>("checkSpelling")->trigger();
        auto *issues = window.findChild<QListWidget *>("proofingIssues");
        QTRY_COMPARE_WITH_TIMEOUT(issues->count(), 1, 10000);
        issues->setCurrentRow(0);
        window.findChild<QPushButton *>("proofingIgnoreProject")->click();
        QCOMPARE(window.project().proofingWords.size(), 50000);
        QString error;
        QVERIFY2(window.project().validate(error), qPrintable(error));
        QVERIFY(window.findChild<QLabel *>("proofingMessage")->text().contains("not added"));
    }
    void unicodeDictionaryPathsWorkWithoutChangingTheWorkingDirectory()
    {
        const auto original = QDir::currentPath();
        const auto directory = settings_.path() + QString::fromUtf8("/日本語-документы");
        QVERIFY(QDir().mkpath(directory));
        QSettings().setValue("proofing/temporaryDirectory", directory);
        ProofingEngine engine;
        const auto result = engine.check("speling", "en_US", {});
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.issues.size(), 1);
        QCOMPARE(QDir::currentPath(), original);
    }
    void manuscriptReviewFollowsPathOrderAndExcludesUnusedScenes()
    {
        auto project = Project::blank();
        project.proofingLanguage = "en_US";
        project.scenes[0].title = "Second in path";
        project.scenes[0].html = "<p>speling</p>";
        auto first = project.scenes[0];
        first.id = QUuid::createUuid();
        first.title = "First in path";
        auto unused = first;
        unused.id = QUuid::createUuid();
        unused.title = "Not in path";
        project.scenes << first << unused;
        project.paths[0].scenes.prepend({first.id, project.chapters[0].id});
        MainWindow window;
        window.loadProject(project);
        window.findChild<QAction *>("checkManuscriptSpelling")->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(!window.findChild<QPushButton *>("proofingCancel")->isEnabled(), 10000);
        auto *list = window.findChild<QListWidget *>("proofingIssues");
        QCOMPARE(list->count(), 2);
        QVERIFY(list->item(0)->text().contains("First in path"));
        QVERIFY(list->item(1)->text().contains("Second in path"));
        project.proofingLanguage = "none";
        window.loadProject(project);
        window.findChild<QAction *>("checkManuscriptSpelling")->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(!window.findChild<QPushButton *>("proofingCancel")->isEnabled(), 10000);
        QVERIFY(window.findChild<QLabel *>("proofingMessage")->text().contains("skipped"));
        QCOMPARE(list->count(), 0);
    }
    void checkingDoesNotChangeHtmlAndReplacementPreservesBoldWithOneUndo()
    {
        MainWindow window;
        window.loadProject(sample());
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        QVERIFY(editor);
        const auto html = editor->toHtml();
        const bool modified = editor->document()->isModified(), undo = editor->document()->isUndoAvailable();
        QSignalSpy changes(editor->document(), &QTextDocument::contentsChanged);
        window.findChild<QAction *>("checkSpelling")->trigger();
        auto *issues = window.findChild<QListWidget *>("proofingIssues");
        QTRY_VERIFY_WITH_TIMEOUT(issues->count() > 0, 10000);
        QCOMPARE(editor->toHtml(), html);
        QCOMPARE(editor->document()->isModified(), modified);
        QCOMPARE(editor->document()->isUndoAvailable(), undo);
        QCOMPARE(changes.count(), 0);
        QVERIFY(!editor->extraSelections().isEmpty());
        issues->setCurrentRow(0);
        auto *suggestions = window.findChild<QComboBox *>("proofingSuggestions");
        QTRY_VERIFY_WITH_TIMEOUT(suggestions->findText("spelling") >= 0, 10000);
        suggestions->setCurrentIndex(suggestions->findText("spelling"));
        window.findChild<QPushButton *>("proofingReplace")->click();
        QCOMPARE(editor->toPlainText(), QString("Before spelling after."));
        auto cursor = editor->document()->find("spelling");
        QCOMPARE(cursor.charFormat().fontWeight(), int(QFont::Bold));
        editor->undo();
        QCOMPARE(editor->toHtml(), html);
    }
    void projectAndPersonalIgnoresHaveSeparateOwnership()
    {
        MainWindow window;
        window.loadProject(sample());
        auto *issues = window.findChild<QListWidget *>("proofingIssues");
        auto *check = window.findChild<QAction *>("checkSpelling");
        check->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(issues->count() > 0, 10000);
        issues->setCurrentRow(0);
        window.findChild<QPushButton *>("proofingIgnoreProject")->click();
        QVERIFY(window.project().proofingWords.contains("speling"));
        QVERIFY(QSettings().value("proofing/personal/en_US").toStringList().isEmpty());
        window.loadProject(sample());
        check->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(issues->count() > 0, 10000);
        issues->setCurrentRow(0);
        window.findChild<QPushButton *>("proofingAddPersonal")->click();
        QVERIFY(QSettings().value("proofing/personal/en_US").toStringList().contains("speling"));
        QVERIFY(window.project().proofingWords.isEmpty());
        check->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(!window.findChild<QPushButton *>("proofingCancel")->isEnabled(), 10000);
        QCOMPARE(issues->count(), 0);
    }
    void oldResultsCannotReturnAfterEditsProjectSwitchOrCancellation()
    {
        MainWindow window;
        auto project = sample();
        project.scenes[0].html = "<p>" + QString("speling ").repeated(10000) + "</p>";
        window.loadProject(project);
        auto *check = window.findChild<QAction *>("checkSpelling");
        check->trigger();
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->setPlainText("Correct words.");
        auto clean = sample();
        clean.scenes[0].html = "<p>Correct words.</p>";
        window.loadProject(clean);
        check->trigger();
        auto *stop = window.findChild<QPushButton *>("proofingCancel");
        QTRY_VERIFY_WITH_TIMEOUT(!stop->isEnabled(), 10000);
        QCOMPARE(window.findChild<QListWidget *>("proofingIssues")->count(), 0);
        check->trigger();
        stop->click();
        QVERIFY(!stop->isEnabled());
    }
    void splitViewsShareResultsAndNoneOverrideDisablesChecking()
    {
        MainWindow window;
        window.loadProject(sample());
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        window.findChild<QAction *>("checkSpelling")->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QListWidget *>("proofingIssues")->count() > 0, 10000);
        const auto editors = window.findChildren<ManuscriptEditor *>();
        int decorated = 0;
        for (auto *editor : editors)
            if (!editor->extraSelections().isEmpty())
                ++decorated;
        QVERIFY(decorated >= 2);
        auto project = sample();
        project.scenes[0].proofingLanguage = "none";
        window.loadProject(project);
        window.findChild<QAction *>("checkSpelling")->trigger();
        QCOMPARE(window.findChild<QListWidget *>("proofingIssues")->count(), 0);
        QVERIFY(window.findChild<QLabel *>("proofingMessage")->text().contains("Do not check"));
    }
};
QTEST_MAIN(ProofingTests)
#include "proofing_tests.moc"
