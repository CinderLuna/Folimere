#include "application/ProjectLibrary.h"
#include "desktop/CharacterEditor.h"
#include "desktop/MainWindow.h"
#include "desktop/ProjectLauncher.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include "storage/RecoveryStore.h"
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

class LauncherTests : public QObject
{
    Q_OBJECT
    QTemporaryDir settings_{QDir::tempPath() + "/folimere-check-settings-XXXXXX"};
  private slots:
    void initTestCase()
    {
        QVERIFY(settings_.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings_.path());
        QCoreApplication::setOrganizationName("CinderlunaLauncherTests");
        QCoreApplication::setApplicationName("FolimereLauncherTests");
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
        QApplication::setQuitOnLastWindowClosed(false);
    }
    void init()
    {
        QSettings().clear();
        QSettings().setValue("recovery/directory",
                             settings_.path() + "/recovery-" + QTest::currentTestFunction());
    }
    void libraryPathsResolveAliasesWithoutPublishingEmptyPaths()
    {
        using folimere::ProjectLibrary;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        const auto actual = dir.filePath("actual");
        const auto alias = dir.filePath("alias");
        QVERIFY(QDir().mkdir(actual));
        struct AliasCleanup
        {
            QString path;
            ~AliasCleanup()
            {
#if defined(Q_OS_WIN)
                QDir().rmdir(path);
#else
                QFile::remove(path);
#endif
            }
        } cleanup{alias};
#if defined(Q_OS_WIN)
        if (QProcess::execute("cmd.exe", {"/c", "mklink", "/J", alias, actual}) != 0)
            QSKIP("Directory junction creation is unavailable on this filesystem.");
#else
        if (!QFile::link(actual, alias))
            QSKIP("Directory symbolic links are unavailable on this filesystem.");
#endif
        const auto original = actual + "/Story.folimere";
        const auto alternate = alias + "/Story.folimere";
        QString error;
        QVERIFY(ProjectLibrary::create("Synthetic story", original, error));
        QVERIFY(ProjectLibrary::samePath(original, alternate));
        QCOMPARE(ProjectLibrary::resolvedPath(original), ProjectLibrary::resolvedPath(alternate));
        QVERIFY(ProjectLibrary::samePath(actual + "/New.folimere", alias + "/New.folimere"));
        QVERIFY(ProjectLibrary::record(original));
        QVERIFY(ProjectLibrary::record(alternate));
        QCOMPARE(ProjectLibrary::entries().size(), 1);
        QVERIFY(!ProjectLibrary::record(""));
        QVERIFY(!ProjectLibrary::forget(""));
        QVERIFY(!ProjectLibrary::setFolder(""));
        QVERIFY(ProjectLibrary::samePath("", ""));
        QVERIFY(!ProjectLibrary::samePath("", dir.path()));
        QCOMPARE(ProjectLibrary::resolvedPath(""), QString{});
#if defined(Q_OS_WIN)
        QVERIFY(ProjectLibrary::samePath(original.toUpper(), original));
#endif
    }
    void emptyRecoverySettingFallsBackToApplicationData()
    {
        QSettings().setValue("recovery/directory", "");
        QCOMPARE(folimere::RecoveryStore::directory(),
                 QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/recovery");
    }
    void redesignedLauncherOffersEmptyStateAndProjectOptions()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        ProjectLauncher empty;
        empty.show();
        QVERIFY(!QIcon(":/brand/startup-banner.svg").pixmap(800, 180).isNull());
        QCOMPARE(empty.findChild<QStackedWidget *>("launcherPages")->currentIndex(), 1);
        QVERIFY(empty.findChild<QPushButton *>("launcherNew")->isVisible());
        QVERIFY(!empty.findChild<QPushButton *>("launcherOpen")->isVisible());
        QString error;
        const auto path = dir.filePath("Story.folimere");
        QVERIFY(ProjectLibrary::create("Story", path, error));
        empty.findChild<QPushButton *>("launcherRefresh")->click();
        auto *tabs = empty.findChild<QTabBar *>("launcherTabs");
        QCOMPARE(empty.findChild<QStackedWidget *>("launcherPages")->currentIndex(), 0);
        tabs->setCurrentIndex(1);
        QVERIFY(!empty.findChild<QPushButton *>("launcherOpen")->isVisible());
        tabs->setCurrentIndex(0);
        QVERIFY(empty.findChild<QPushButton *>("launcherOpen")->isVisible());
        auto *manage = empty.findChild<QToolButton *>("launcherManage");
        QVERIFY(manage->isVisible());
        QCOMPARE(manage->menu()->actions().size(), 2);
        manage->menu()->actions().last()->trigger();
        QVERIFY(QFile::exists(path));
        QCOMPARE(empty.findChild<QStackedWidget *>("launcherPages")->currentIndex(), 1);
    }
    void sceneTitleMarkupIsLiteralAndRenamingUpdatesAccessibleIdentity()
    {
        QTextDocument document;
        document.setHtml("<p>Unchanged synthetic prose.</p>");
        const auto html = document.toHtml();
        QSignalSpy changes(&document, &QTextDocument::contentsChanged);
        folimere::WriterPane pane;
        const auto id = QUuid::createUuid();
        const QString title = "<b>A literal scene title</b>";
        const QString breadcrumb = "<i>A literal chapter name</i>";
        pane.openScene(id, title, &document);
        pane.updateSceneDetails(id, title, breadcrumb);
        auto *heading = pane.currentWidget()->findChild<QLabel *>("heading");
        auto *crumb = pane.currentWidget()->findChild<QLabel *>("sceneBreadcrumb");
        QCOMPARE(heading->textFormat(), Qt::PlainText);
        QCOMPARE(crumb->textFormat(), Qt::PlainText);
        QCOMPARE(heading->text(), title);
        QCOMPARE(crumb->text(), breadcrumb);
        const QString renamed = "<u>Renamed scene</u>";
        pane.renameScene(id, renamed);
        QCOMPARE(pane.currentEditor()->accessibleName(), "Manuscript: " + renamed);
        QCOMPARE(document.toHtml(), html);
        QCOMPARE(changes.count(), 0);
    }
    void characterAppearanceRouteFitsWithoutHorizontalScrollingForLongNames()
    {
        folimere::Character character;
        character.name = "Synthetic character";
        auto project = folimere::Project::blank();
        folimere::CharacterEditor shortName(character);
        shortName.updateAppearances(project);
        const auto ordinaryWidth =
            shortName.findChild<QComboBox *>("characterAppearanceRoute")->minimumSizeHint().width();
        const auto longTitle = QString(300, 'W');
        project.paths[0].title = longTitle;
        folimere::CharacterEditor longName(character);
        longName.updateAppearances(project);
        auto *route = longName.findChild<QComboBox *>("characterAppearanceRoute");
        QCOMPARE(route->minimumSizeHint().width(), ordinaryWidth);
        QCOMPARE(route->itemText(1), longTitle);
        route->setCurrentIndex(1);
        longName.updateAppearances(project);
        QCOMPARE(route->currentData().toUuid(), project.paths[0].id);
        longName.resize(360, 650);
        longName.show();
        QApplication::processEvents();
        auto *scroll = longName.findChild<QScrollArea *>();
        QVERIFY(scroll);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QVERIFY(route->width() <= scroll->viewport()->width());
    }
    void projectGroupsSortByModificationAndSupportKeyboardNavigation()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        QString error;
        const auto recent = dir.filePath("Recent.folimere");
        const auto old = dir.filePath("Old.folimere");
        const auto missing = dir.filePath("Missing.folimere");
        for (const auto &path : {recent, old, missing})
            QVERIFY(ProjectLibrary::create(QFileInfo(path).completeBaseName(), path, error));
        QFile oldFile(old);
        QVERIFY(oldFile.open(QIODevice::ReadWrite));
        QVERIFY(oldFile.setFileTime(QDateTime(QDate::currentDate().addMonths(-2), QTime(12, 0)),
                                    QFileDevice::FileModificationTime));
        oldFile.close();
        QVERIFY(ProjectLibrary::record(missing));
        QVERIFY(QFile::remove(missing));
        ProjectLauncher launcher;
        launcher.show();
        auto *tree = launcher.findChild<QTreeWidget *>("launcherProjects");
        QCOMPARE(tree->topLevelItemCount(), 3);
        QCOMPARE(tree->topLevelItem(0)->text(0), QString("Today"));
        QCOMPARE(tree->topLevelItem(1)->text(0), QString("Older"));
        QCOMPARE(tree->topLevelItem(2)->text(0), QString("Missing files"));
        QCOMPARE(tree->currentItem()->text(0), QString("Recent"));
        for (const int width : {640, 800})
        {
            launcher.resize(width, 650);
            QApplication::processEvents();
            const auto date = tree->currentItem()->text(1);
            QVERIFY2(tree->columnWidth(1) >= tree->fontMetrics().horizontalAdvance(date) + 12,
                     "The full modification date and time must fit at the minimum launcher width.");
        }

        tree->setFocus();
        QTest::keyClick(tree, Qt::Key_Left);
        QTest::keyClick(tree, Qt::Key_Left);
        QVERIFY(!tree->topLevelItem(0)->isExpanded());
        QVERIFY(!launcher.findChild<QPushButton *>("launcherOpen")->isEnabled());
        QTest::keyClick(tree, Qt::Key_Right);
        QVERIFY(tree->topLevelItem(0)->isExpanded());
        tree->setCurrentItem(tree->topLevelItem(2)->child(0));
        QVERIFY(!launcher.findChild<QPushButton *>("launcherOpen")->isEnabled());
        QVERIFY(launcher.findChild<QPushButton *>("launcherLocate")->isEnabled());
        launcher.findChild<QPushButton *>("launcherRefresh")->click();
        QCOMPARE(tree->currentItem()->text(0), QString("Missing"));
        QCOMPARE(tree->currentItem()->toolTip(0), QDir::toNativeSeparators(missing));
    }
    void catalogDiscoversRecordsLocatesAndForgetsWithoutDeleting()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        QString error;
        const auto first = dir.filePath("First.folimere");
        const auto second = dir.filePath("Second.folimere");
        QVERIFY(ProjectLibrary::create("First story", first, error));
        QVERIFY(ProjectLibrary::create("Second story", second, error));
        QCOMPARE(ProjectLibrary::entries().size(), 2);
        QVERIFY(ProjectLibrary::record(first));
        QVERIFY(ProjectLibrary::record(first));
        QCOMPARE(ProjectLibrary::entries().size(), 2);
        QCOMPARE(ProjectLibrary::entries().first().path, first);
        const auto relocated = dir.filePath("Moved.folimere");
        QVERIFY(QFile::rename(first, relocated));
        QVERIFY(!ProjectLibrary::entries().first().exists);
        QVERIFY(ProjectLibrary::forget(first));
        for (const auto &entry : ProjectLibrary::entries())
            QVERIFY(entry.path != first);
        QVERIFY(ProjectLibrary::record(relocated));
        QCOMPARE(ProjectLibrary::entries().first().path, relocated);
        const auto digest = ProjectStore::digest(second);
        QVERIFY(ProjectLibrary::forget(second));
        QCOMPARE(ProjectStore::digest(second), digest);
        for (const auto &entry : ProjectLibrary::entries())
            QVERIFY(entry.path != second);
        QVERIFY(ProjectLibrary::record(second));
        QCOMPARE(ProjectLibrary::entries().first().path, second);
    }
    void createRefusesExistingFilesAndLocksAndStoresActualTitle()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("nested/Story.folimere");
        QString error;
        QVERIFY(!ProjectLibrary::create("   ", path, error));
        QVERIFY(!QFile::exists(path));
        QVERIFY(ProjectLibrary::create("  A named story  ", path, error));
        Project loaded;
        QVERIFY(ProjectStore::load(path, loaded, error));
        QCOMPARE(loaded.title, QString("A named story"));
        const auto digest = ProjectStore::digest(path);
        QVERIFY(!ProjectLibrary::create("Replacement", path, error));
        QCOMPARE(ProjectStore::digest(path), digest);
        const auto malformed = dir.filePath("malformed.folimere");
        QFile bad(malformed);
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("not a project");
        bad.close();
        const auto badDigest = ProjectStore::digest(malformed);
        QVERIFY(!ProjectLibrary::create("Replacement", malformed, error));
        QCOMPARE(ProjectStore::digest(malformed), badDigest);
        const auto locked = dir.filePath("locked.folimere");
        QLockFile owner(locked + ".lock");
        QVERIFY(owner.tryLock());
        QVERIFY(!ProjectLibrary::create("Locked story", locked, error));
        QVERIFY(!QFile::exists(locked));
    }
    void existingSelectionPrecedesEditorAndMissingEntryCanBeRemoved()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        const auto path = dir.filePath("Existing.folimere");
        QString error;
        QVERIFY(ProjectLibrary::create("Existing story", path, error));
        QVERIFY(ProjectLibrary::record(path));
        ProjectLauncher launcher;
        for (auto *widget : QApplication::topLevelWidgets())
            QVERIFY(!qobject_cast<MainWindow *>(widget));
        QTimer::singleShot(0, &launcher, [&] { launcher.findChild<QPushButton *>("launcherOpen")->click(); });
        QCOMPARE(launcher.exec(), int(QDialog::Accepted));
        QCOMPARE(launcher.request(), ProjectLauncher::Request::Open);
        QCOMPARE(launcher.selectedPath(), path);
        {
            MainWindow editor;
            QVERIFY(!editor.isVisible());
            QVERIFY(editor.openPath(path));
            QCOMPARE(editor.project().title, QString("Existing story"));
            editor.show();
            QVERIFY(editor.isVisible());
            QVERIFY(editor.close());
        }
        ProjectLauncher missing;
        missing.show();
        QVERIFY(QFile::remove(path));
        missing.findChild<QPushButton *>("launcherRefresh")->click();
        QCOMPARE(missing.findChild<QTreeWidget *>("launcherProjects")->topLevelItemCount(), 1);
        QVERIFY(!missing.findChild<QPushButton *>("launcherOpen")->isEnabled());
        QVERIFY(missing.findChild<QPushButton *>("launcherLocate")->isEnabled());
        missing.findChild<QPushButton *>("launcherForget")->click();
        QCOMPARE(missing.findChild<QTreeWidget *>("launcherProjects")->topLevelItemCount(), 0);
        missing.reject();
    }
    void createDialogSavesBeforeAcceptingAndCancelCreatesNothing()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        ProjectLauncher launcher;
        launcher.show();
        bool validated = false;
        QTimer deadline;
        deadline.setSingleShot(true);
        connect(&deadline, &QTimer::timeout, &launcher,
                [&]
                {
                    const auto dialogs = launcher.findChildren<QDialog *>();
                    for (int i = dialogs.size() - 1; i >= 0; --i)
                        dialogs[i]->reject();
                });
        QTimer::singleShot(0, &launcher,
                           [&]
                           {
                               auto *dialog = launcher.findChild<QDialog *>("launcherCreateDialog");
                               if (!dialog)
                                   return;
                               auto *button = dialog->findChild<QPushButton *>("createProject");
                               validated = !button->isEnabled();
                               dialog->findChild<QLineEdit *>("newProjectName")->setText("A first story");
                               validated &= button->isEnabled();
                               dialog->findChild<QLineEdit *>("newProjectName")->setFocus();
                               QTest::keyClick(dialog->findChild<QLineEdit *>("newProjectName"),
                                               Qt::Key_Return);
                           });
        deadline.start(3000);
        launcher.findChild<QPushButton *>("launcherNew")->click();
        deadline.stop();
        QVERIFY(validated);
        QCOMPARE(launcher.result(), int(QDialog::Accepted));
        QVERIFY(QFile::exists(launcher.selectedPath()));
        Project stored;
        QString error;
        QVERIFY(ProjectStore::load(launcher.selectedPath(), stored, error));
        QCOMPARE(stored.title, QString("A first story"));
        const auto before = QDir(dir.path()).entryList(QDir::Files);
        ProjectLauncher canceled;
        canceled.show();
        QTimer::singleShot(0, &canceled,
                           [&]
                           {
                               if (auto *dialog = canceled.findChild<QDialog *>("launcherCreateDialog"))
                                   dialog->reject();
                           });
        canceled.findChild<QPushButton *>("launcherNew")->click();
        QVERIFY(canceled.selectedPath().isEmpty());
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files), before);
        canceled.reject();
    }
    void recoveryAndTutorialAreExplicitLauncherChoices()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        QVERIFY(QDir().mkpath(RecoveryStore::directory()));
        QString error;
        QVERIFY(RecoveryStore::save(QDir(RecoveryStore::directory()).filePath("checkpoint.folimere"),
                                    Project::blank(), error));
        ProjectLauncher launcher;
        launcher.show();
        auto *recovery = launcher.findChild<QPushButton *>("launcherRecovery");
        QVERIFY(recovery);
        QVERIFY(recovery->isVisible());
        recovery->click();
        QCOMPARE(launcher.result(), int(QDialog::Accepted));
        QCOMPARE(launcher.request(), ProjectLauncher::Request::Recovery);
        ProjectLauncher tutorial;
        tutorial.show();
        tutorial.findChild<QPushButton *>("launcherTutorial")->click();
        QCOMPARE(tutorial.request(), ProjectLauncher::Request::Tutorial);
        for (auto *widget : QApplication::topLevelWidgets())
            QVERIFY(!qobject_cast<MainWindow *>(widget));
    }
    void failedOpenKeepsEditorHiddenAndDoesNotChangeTheFile()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        const auto path = dir.filePath("Broken.folimere");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("broken synthetic project");
        file.close();
        const auto digest = ProjectStore::digest(path);
        MainWindow editor;
        QTimer::singleShot(0, &editor,
                           [&]
                           {
                               if (auto *message =
                                       qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                                   message->accept();
                           });
        QVERIFY(!editor.openPath(path));
        QVERIFY(!editor.isVisible());
        QCOMPARE(ProjectStore::digest(path), digest);
        QVERIFY(QSettings().value("projects/recentPaths").toStringList().isEmpty());
    }
    void successfulEditorOpenAndSavePopulateRecentProjects()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.filePath("empty-library")));
        const auto path = dir.filePath("elsewhere/Recent.folimere");
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        {
            MainWindow editor;
            QVERIFY(editor.saveTo(path));
            QCOMPARE(ProjectLibrary::entries().size(), 1);
            QCOMPARE(ProjectLibrary::entries().first().path, path);
            QVERIFY(editor.close());
        }
        QVERIFY(ProjectLibrary::forget(path));
        QVERIFY(ProjectLibrary::entries().isEmpty());
        MainWindow editor;
        QVERIFY(editor.openPath(path));
        QCOMPARE(ProjectLibrary::entries().first().path, path);
        QVERIFY(editor.close());
    }
    void locateKeepsMissingEntryUntilReplacementHasOpened()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QVERIFY(ProjectLibrary::setFolder(dir.path()));
        const auto missing = dir.filePath("Missing.folimere");
        const auto moved = dir.filePath("Moved.folimere");
        QString error;
        QVERIFY(ProjectLibrary::create("Moved story", moved, error));
        QVERIFY(ProjectLibrary::record(missing));
        ProjectLauncher launcher;
        launcher.show();
        auto *tree = launcher.findChild<QTreeWidget *>("launcherProjects");
        const auto matches = tree->findItems("Missing", Qt::MatchExactly | Qt::MatchRecursive);
        QCOMPARE(matches.size(), 1);
        tree->setCurrentItem(matches.first());
        QTimer::singleShot(0, &launcher,
                           [&]
                           {
                               if (auto *dialog =
                                       qobject_cast<QFileDialog *>(QApplication::activeModalWidget()))
                               {
                                   dialog->selectFile(moved);
                                   QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
                               }
                           });
        launcher.findChild<QPushButton *>("launcherLocate")->click();
        QCOMPARE(launcher.selectedPath(), moved);
        QCOMPARE(launcher.relocatedFrom(), missing);
        QVERIFY(QSettings().value("projects/recentPaths").toStringList().contains(missing));
        MainWindow editor;
        QVERIFY(editor.openPath(launcher.selectedPath()));
        QVERIFY(ProjectLibrary::forget(launcher.relocatedFrom()));
        QVERIFY(!QSettings().value("projects/recentPaths").toStringList().contains(missing));
        QVERIFY(QFile::exists(moved));
        QVERIFY(editor.close());
    }
};
QTEST_MAIN(LauncherTests)
#include "launcher_tests.moc"
