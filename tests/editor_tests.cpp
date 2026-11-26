#include "application/Editing.h"
#include "application/Manuscript.h"
#include "desktop/CharacterEditor.h"
#include "desktop/MainWindow.h"
#include "desktop/PathsView.h"
#include "desktop/ProjectLauncher.h"
#include "desktop/Theme.h"
#include "desktop/TutorialCoach.h"
#include "desktop/WindowHeader.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include "storage/RecoveryStore.h"
#include "storage/SceneStore.h"
#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFontComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLockFile>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextEdit>
#include <QTextList>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVariantAnimation>
#include <QWheelEvent>
#include <QWindow>
#include <QtTest>
#include <cmath>
#if defined(Q_OS_WIN)
#include <qt_windows.h>
#endif

class EditorTests : public QObject
{
    Q_OBJECT
    QTemporaryDir settingsDirectory_{QDir::tempPath() + "/folimere-check-settings-XXXXXX"};
#if defined(Q_OS_WIN)
    static int captionHelperCount(WId owner)
    {
        struct Query
        {
            HWND owner;
            int count = 0;
        } query{reinterpret_cast<HWND>(owner)};
        EnumWindows(
            [](HWND hwnd, LPARAM data) -> BOOL
            {
                auto *query = reinterpret_cast<Query *>(data);
                wchar_t name[256]{};
                if (GetWindow(hwnd, GW_OWNER) == query->owner && GetClassNameW(hwnd, name, 256) &&
                    QString::fromWCharArray(name).contains("_q_titlebar"))
                    ++query->count;
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&query));
        return query.count;
    }
#endif
    static void select(folimere::MainWindow &window, QUuid id)
    {
        auto *tree = window.findChild<QTreeWidget *>("sceneTree");
        for (QTreeWidgetItemIterator it(tree); *it; ++it)
            if ((*it)->data(0, Qt::UserRole).toUuid() == id)
            {
                tree->setCurrentItem(*it);
                return;
            }
    }
    static bool dropTab(folimere::WriterPane *source, int index, QWidget *receiver, QPoint point)
    {
        std::unique_ptr<QMimeData> data(source->mimeDataForTab(index));
        if (!data)
            return false;
        QDragEnterEvent enter(point, Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(receiver, &enter);
        if (!enter.isAccepted())
            return false;
        QDragMoveEvent move(point, Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(receiver, &move);
        QDropEvent drop(QPointF(point), Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(receiver, &drop);
        return drop.isAccepted();
    }
  private slots:
    void defaultProjectTitleUsesSavedFilenameWithoutRewritingMetadata()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const QString name =
            "Synthetic long filename for the title bar with several words and multiple.parts";
        const auto original = dir.filePath(name + ".folimere");
        const auto renamed = dir.filePath("A different saved filename.folimere");
        const auto defaultTitle = Project::blank().title;
        QString error;
        QVERIFY(ProjectStore::save(original, Project::blank(), {}, error));
        const auto digest = ProjectStore::digest(original);
        {
            MainWindow window;
            window.show();
            auto *title = window.findChild<ProjectNameLabel *>("projectName");
            QCOMPARE(title->text(), defaultTitle);
            window.openPath(original);
            QCOMPARE(title->text(), name);
            QVERIFY(title->toolTip().contains(original));
            QVERIFY(window.windowTitle().contains(name));
            QCOMPARE(window.project().title, defaultTitle);
            QCOMPARE(ProjectStore::digest(original), digest);
            QVERIFY(window.saveTo(renamed));
            QCOMPARE(title->text(), QString("A different saved filename"));
            Project stored;
            QVERIFY(ProjectStore::load(renamed, stored, error));
            QCOMPARE(stored.title, defaultTitle);
            QVERIFY(window.close());
        }
        auto named = Project::blank();
        named.title = "Deliberately named novel";
        const auto custom = dir.filePath("Different filename from story title.folimere");
        QVERIFY(ProjectStore::save(custom, named, {}, error));
        MainWindow window;
        window.show();
        window.openPath(custom);
        QCOMPARE(window.findChild<ProjectNameLabel *>("projectName")->text(), named.title);
        window.openPath(renamed);
        QCOMPARE(window.findChild<ProjectNameLabel *>("projectName")->text(),
                 QString("A different saved filename"));
        QVERIFY(window.close());
    }
    void projectNameUsesAvailableHeaderWidthAndElidesOnResize()
    {
        using namespace folimere;
        MainWindow window;
        auto project = Project::blank();
        project.title = QString::fromUtf8(
            "A very long project name — Café 日本語 — The river and the road beyond the northern mountains");
        window.loadProject(project);
        window.resize(1920, 900);
        window.show();
        auto *title = window.findChild<ProjectNameLabel *>("projectName");
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        QVERIFY(title);
        QCoreApplication::processEvents();
        QTRY_VERIFY(title->width() > 230);
        QCOMPARE(title->text(), project.title);
        QCOMPARE(title->toolTip(), project.title);
        QVERIFY(title->accessibleName().contains(project.title));
        QVERIFY(window.windowTitle().contains(project.title));
        const int wideWidth = title->width();
        window.resize(960, 650);
        QTRY_VERIFY(title->width() < wideWidth);
        const auto narrowText = title->displayText();
        QVERIFY(narrowText != project.title);
        QVERIFY(narrowText.endsWith(QChar(0x2026)));
        QVERIFY(title->fontMetrics().horizontalAdvance(narrowText) <= title->contentsRect().width() + 1);
        QCOMPARE(title->text(), project.title); // Resizing never discards the source name.
        const auto titleRect = QRect(title->mapTo(&window, QPoint()), title->size());
        const auto searchRect = QRect(search->mapTo(&window, QPoint()), search->size());
        QVERIFY(!titleRect.intersects(searchRect));
        QVERIFY(search->width() >= search->minimumWidth());
        if (auto *close = window.findChild<QToolButton *>("captionClose"))
            QVERIFY(!searchRect.intersects(QRect(close->mapTo(&window, QPoint()), close->size())));
        window.resize(1920, 900);
        QTRY_VERIFY(title->width() > titleRect.width());
        QVERIFY(title->displayText().size() >= narrowText.size());
        project.title = "Short <title> & name";
        window.loadProject(project);
        QTRY_COMPARE(title->displayText(), project.title);
        QCOMPARE(title->textFormat(), Qt::PlainText);
        QVERIFY(window.close());
    }
    void unifiedWorkspaceTabsAndOverflowArrowsRemainUsable()
    {
        using namespace folimere;
        MainWindow window;
        auto project = Project::blank();
        auto anchor = project.scenes.first().id;
        for (int i = 0; i < 14; ++i)
        {
            anchor = project.addScene(project.paths.first().id, anchor,
                                      QString("Overflow scene number %1").arg(i));
            Character character;
            character.name = QString("Overflow character number %1").arg(i);
            project.characters << character;
        }
        window.loadProject(project);
        window.resize(960, 650);
        window.show();
        auto *modes = window.findChild<QTabBar *>("workspaceTabs");
        QCOMPARE(modes->count(), 4);
        QCOMPARE(modes->tabText(3), QString("Characters"));
        QVERIFY(!window.findChild<QComboBox *>("librarySection"));
        for (auto *label : window.findChildren<QLabel *>())
            QVERIFY(label->text() != "MANUSCRIPT");
        for (const auto &scene : project.scenes)
            select(window, scene.id);
        auto *writer = window.findChild<WriterPane *>("leftWriter");
        auto *tabs = writer->findChild<QTabBar *>("documentTabs");
        QCOMPARE(tabs->count(), project.scenes.size());
        const auto buttons = [](QTabBar *bar)
        {
            QList<QToolButton *> result;
            for (auto *button : bar->findChildren<QToolButton *>())
                if (button->property("tabScrollDirection").isValid())
                    result << button;
            return result;
        };
        QTRY_COMPARE(buttons(tabs).size(), 2);
        QTRY_VERIFY(buttons(tabs).first()->isVisible());
        for (auto *button : buttons(tabs))
        {
            QVERIFY(!button->icon().isNull());
            QVERIFY(!button->accessibleName().isEmpty());
        }
        tabs->setCurrentIndex(0);
        QCoreApplication::processEvents();
        for (auto *button : buttons(tabs))
            if (button->property("tabScrollDirection").toInt() == int(Qt::RightArrow))
                for (int i = 0; i < 40 && button->isEnabled(); ++i)
                    button->click();
        QTRY_VERIFY(tabs->tabRect(tabs->count() - 1).right() < tabs->width());
        for (int mode = 0; mode < 4; ++mode)
        {
            modes->setCurrentIndex(mode);
            if (mode == 0)
                QVERIFY(writer->isVisible());
            if (mode == 1)
                QVERIFY(window.findChild<QTreeWidget *>("outline")->isVisible());
            if (mode == 2)
                QVERIFY(window.findChild<PathsView *>()->isVisible());
            if (mode == 3)
                QVERIFY(window.findChild<QListWidget *>("characterList")->isVisible());
        }
        auto *characters = window.findChild<QListWidget *>("characterList");
        for (int i = 0; i < project.characters.size(); ++i)
            characters->setCurrentRow(i);
        auto *profiles = window.findChild<QTabWidget *>("characterTabs");
        auto *profileTabs = profiles->findChild<QTabBar *>("documentTabs");
        QTRY_COMPARE(buttons(profileTabs).size(), 2);
        for (auto theme : {ColorTheme::Rosewood, ColorTheme::Parchment})
        {
            ThemeManager::instance().setPreferences(theme, Appearance::Dark);
            for (auto *bar : {tabs, profileTabs})
                for (auto *button : buttons(bar))
                    QVERIFY(!button->icon().isNull());
        }
        modes->setCurrentIndex(0);
        QVERIFY(writer->isVisible());
        modes->setCurrentIndex(3);
        QVERIFY(profiles->isVisible());
        QVERIFY(window.close());
    }
    void focusShortcutsRevealTitleAndWritingEnd()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        MainWindow window;
        window.resize(960, 650);
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->setPlainText("First line\nSecond line\nThe scene ends here.");
        editor->moveCursor(QTextCursor::Start);
        auto *scroll = window.findChild<QScrollArea *>("sceneInspectorScroll");
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        window.findChild<QAction *>("focusInspector")->trigger();
        QCOMPARE(scroll->verticalScrollBar()->value(), 0);
        QTRY_VERIFY(window.findChild<QLineEdit *>("sceneTitle")->hasFocus());
        window.findChild<QTabBar *>("inspectorTabs")->setCurrentIndex(1);
        window.findChild<QAction *>("focusInspector")->trigger();
        QCOMPARE(window.findChild<QTabBar *>("inspectorTabs")->currentIndex(), 0);
        QTRY_VERIFY(window.findChild<QLineEdit *>("sceneTitle")->hasFocus());
        window.findChild<QAction *>("focusWriting")->trigger();
        QTRY_VERIFY(editor->hasFocus());
        QCOMPARE(editor->textCursor().position(), editor->document()->characterCount() - 1);
        QVERIFY(window.saveTo(dir.filePath("focus.folimere")));
        QVERIFY(window.close());
    }
    void nativeFullscreenRestoresForegroundAndSinglePressRouting()
    {
#if defined(Q_OS_WIN)
        if (!folimere::WindowHeader::supportsExpandedTitleBar())
            QSKIP("Audited Windows chrome required");
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        editor->setFocus();
        for (int i = 0; i < 6; ++i)
        {
            const auto hwnd = reinterpret_cast<HWND>(window.winId());
            QTRY_COMPARE(GetForegroundWindow(), hwnd);
            const bool wasFull = window.isFullScreen();
            PostMessageW(hwnd, WM_KEYDOWN, VK_F11, 1);
            PostMessageW(hwnd, WM_KEYUP, VK_F11, (LPARAM(1) << 31) | (LPARAM(1) << 30) | 1);
            QTRY_COMPARE(window.isFullScreen(), !wasFull);
            QTRY_COMPARE(GetForegroundWindow(), reinterpret_cast<HWND>(window.winId()));
            QTRY_VERIFY(editor->hasFocus());
        }
        QVERIFY(window.close());
#else
        QSKIP("Windows native messages required");
#endif
    }
    void nativeEditorMouseCursorUsesSystemIBeamAcrossZoom()
    {
#if defined(Q_OS_WIN)
        if (QApplication::platformName() != "windows")
            QSKIP("Native Windows cursor verification requires the windows platform plugin");
        struct RestorePointer
        {
            POINT point{};
            bool valid = GetCursorPos(&point);
            ~RestorePointer()
            {
                if (valid)
                    SetCursorPos(point.x, point.y);
            }
        } restore;
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        if (!QTest::qWaitForWindowActive(&window, 2000))
            QSKIP("An interactive foreground window is required for OS cursor verification");
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        editor->setFocus();
        const auto cursorHandle = []
        {
            CURSORINFO info{};
            info.cbSize = sizeof(info);
            return GetCursorInfo(&info) ? info.hCursor : HCURSOR{};
        };
        for (int step = 0; step < 2; ++step)
        {
            auto *surface = editor->viewport();
            for (const auto &point : {QPoint(12, 12), surface->rect().center()})
            {
                const auto logical = surface->mapTo(&window, point);
                POINT physical{qRound(logical.x() * window.devicePixelRatioF()),
                               qRound(logical.y() * window.devicePixelRatioF())};
                QVERIFY(ClientToScreen(reinterpret_cast<HWND>(window.winId()), &physical));
                if (!SetCursorPos(physical.x, physical.y))
                    QSKIP("The desktop does not allow pointer positioning");
                QTRY_COMPARE_WITH_TIMEOUT(cursorHandle(), LoadCursorW(nullptr, IDC_IBEAM), 2000);
            }
            window.findChild<QAction *>("editorZoomIn")->trigger();
        }
#else
        QSKIP("Windows cursor handles required");
#endif
    }
    void nativeCaptionHelpersDoNotKeepTheTransitionTimerRunning()
    {
#if defined(Q_OS_WIN)
        if (!folimere::WindowHeader::supportsExpandedTitleBar())
            QSKIP("Audited Windows chrome required");
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        const auto helpers = [](HWND owner)
        {
            struct Query
            {
                HWND owner;
                QList<HWND> windows;
            } query{owner, {}};
            EnumWindows(
                [](HWND handle, LPARAM data) -> BOOL
                {
                    auto *query = reinterpret_cast<Query *>(data);
                    wchar_t name[256]{};
                    if (GetWindow(handle, GW_OWNER) == query->owner && GetClassNameW(handle, name, 256) &&
                        QString::fromWCharArray(name).contains("_q_titlebar"))
                        query->windows << handle;
                    return TRUE;
                },
                reinterpret_cast<LPARAM>(&query));
            return query.windows;
        };
        const auto verifyTimers = [&]
        {
            QTest::qWait(250);
            const auto windows = helpers(reinterpret_cast<HWND>(window.winId()));
            QVERIFY(!windows.isEmpty());
            for (auto handle : windows)
            {
                QVERIFY(!KillTimer(handle, 1));
                QVERIFY(SetTimer(handle, 1, 200, nullptr));
                SendMessageW(handle, WM_TIMER, 1, 0);
                QVERIFY(!KillTimer(handle, 1));
            }
        };
        verifyTimers();
        window.showMaximized();
        verifyTimers();
        window.showNormal();
        verifyTimers();
        auto *fullscreen = window.findChild<QAction *>("fullScreenAction");
        fullscreen->trigger();
        fullscreen->trigger();
        verifyTimers();
        QVERIFY(window.close());
#else
        QSKIP("Native Windows caption helpers required");
#endif
    }
    void navigationRebuildRetainsCollapsedChaptersPerReadingPath()
    {
        using namespace folimere;
        MainWindow window;
        auto project = Project::sample();
        auto alternate = project.paths.first();
        alternate.id = QUuid::createUuid();
        alternate.title = "Second route";
        project.paths << alternate;
        window.loadProject(project);
        auto *tree = window.findChild<QTreeWidget *>("sceneTree");
        auto *paths = window.findChild<QComboBox *>("pathChoice");
        const auto chapter = tree->topLevelItem(1)->data(0, Qt::UserRole + 1);
        tree->topLevelItem(1)->setExpanded(false);
        auto *title = window.findChild<QLineEdit *>("sceneTitle");
        title->setFocus();
        title->selectAll();
        QTest::keyClicks(title, "Renamed scene");
        QVERIFY(!tree->topLevelItem(1)->isExpanded());
        QCOMPARE(tree->topLevelItem(1)->data(0, Qt::UserRole + 1), chapter);
        paths->setCurrentIndex(1);
        QVERIFY(tree->topLevelItem(1)->isExpanded());
        paths->setCurrentIndex(0);
        QVERIFY(!tree->topLevelItem(1)->isExpanded());
    }
    void metadataSummariesKeepLiteralMarkupWhenCopied()
    {
        using namespace folimere;
        auto project = Project::sample();
        project.paths.first().title = "<b>Route &amp; literal</b>";
        project.scenes.first().title = "<i>Scene &amp; literal</i>";
        MainWindow window;
        window.loadProject(project);
        const auto copiesLiteralText = [](QLabel *label)
        {
            if (!label)
                return false;
            label->setTextInteractionFlags(Qt::TextSelectableByMouse);
            label->setSelection(0, label->text().size());
            return QString(label->selectedText())
                       .replace(QChar::ParagraphSeparator, '\n')
                       .replace(QChar::LineSeparator, '\n') == label->text();
        };
        int routeSummaries = 0;
        for (auto *label : window.findChildren<QLabel *>())
            if (label->text().contains(project.paths.first().title))
            {
                ++routeSummaries;
                QVERIFY(copiesLiteralText(label));
            }
        QVERIFY(routeSummaries >= 2);
        bool exportLiteral = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = window.findChild<QDialog *>("exportPreviewDialog");
                               if (!dialog)
                                   return;
                               exportLiteral = copiesLiteralText(dialog->findChild<QLabel *>("exportScope"));
                               dialog->reject();
                           });
        window.findChild<QAction *>("exportPath")->trigger();
        QVERIFY(exportLiteral);
        bool alternateLiteral = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *summary = window.findChild<QLabel *>("alternatePathSummary");
                               if (!summary)
                                   return;
                               alternateLiteral = copiesLiteralText(summary);
                               qobject_cast<QDialog *>(summary->window())->reject();
                           });
        window.findChild<QAction *>("alternatePath")->trigger();
        QVERIFY(alternateLiteral);
    }
    void recoveryFailureDoesNotHideAnUnresolvedProjectSaveFailure()
    {
        using namespace folimere;
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        const auto blocker = directory.filePath("not-a-folder");
        QFile file(blocker);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("block");
        file.close();
        QSettings().setValue("recovery/directory", blocker + "/recovery");
        MainWindow window;
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->insertPlainText("Unsaved synthetic writing");
        QVERIFY(!window.saveTo(blocker + "/unwritable.folimere"));
        auto *status = window.findChild<QLabel *>("saveStatus");
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("recovery folder"), 3000);
        QVERIFY(status->text().contains("Save failed"));
        QVERIFY(status->text().contains("memory"));
        QCOMPARE(editor->toPlainText(), QString("Unsaved synthetic writing"));
    }
    void windowsCaseAliasSaveRetainsTheExistingProjectLock()
    {
#if defined(Q_OS_WIN)
        using namespace folimere;
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        MainWindow window;
        const auto path = directory.filePath("case-alias.folimere");
        QVERIFY(window.saveTo(path));
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->insertPlainText("Synthetic case-alias content");
        QVERIFY(window.saveTo(path.toUpper()));
        QLockFile competing(path + ".lock");
        QVERIFY(!competing.tryLock());
        Project loaded;
        QString error;
        QVERIFY(ProjectStore::load(path, loaded, error));
        QTextDocument document;
        document.setHtml(loaded.scenes.first().html);
        QCOMPARE(document.toPlainText(), editor->toPlainText());
#else
        QSKIP("Windows case-insensitive filesystem behavior required");
#endif
    }
    void nativeTitlebarSystemMenuSupportsMouseAndKeyboard()
    {
#if defined(Q_OS_WIN)
        if (!folimere::WindowHeader::supportsExpandedTitleBar())
            QSKIP("Audited Windows chrome required");
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        static bool observed;
        const auto closeMenu = [](HWND owner, UINT, UINT_PTR timer, DWORD)
        {
            KillTimer(owner, timer);
            GUITHREADINFO info{};
            info.cbSize = sizeof(info);
            observed = GetGUIThreadInfo(GetCurrentThreadId(), &info) && (info.flags & GUI_INMENUMODE);
            PostMessageW(owner, WM_CANCELMODE, 0, 0);
        };
        const auto menu = GetSystemMenu(hwnd, FALSE);
        QVERIFY(menu);
        for (int mode = 0; mode < 2; ++mode)
        {
            observed = false;
            QVERIFY(SetTimer(hwnd, 0xF011, 100, closeMenu));
            if (mode == 0)
                SendMessageW(hwnd, WM_NCRBUTTONUP, HTCAPTION, 0);
            else
                SendMessageW(hwnd, WM_SYSKEYDOWN, VK_SPACE, LPARAM(1) << 29);
            QVERIFY(observed);
            QVERIFY(GetMenuState(menu, SC_RESTORE, MF_BYCOMMAND) & MF_GRAYED);
            QVERIFY(!(GetMenuState(menu, SC_MAXIMIZE, MF_BYCOMMAND) & MF_GRAYED));
        }
        window.showMaximized();
        QTRY_VERIFY(window.isMaximized());
        observed = false;
        QVERIFY(SetTimer(hwnd, 0xF011, 100, closeMenu));
        window.findChild<folimere::WindowHeader *>("applicationHeader")->showSystemMenu(false);
        QVERIFY(observed);
        QVERIFY(!(GetMenuState(menu, SC_RESTORE, MF_BYCOMMAND) & MF_GRAYED));
        QVERIFY(GetMenuState(menu, SC_MAXIMIZE, MF_BYCOMMAND) & MF_GRAYED);
        QVERIFY(window.close());
#else
        QSKIP("Windows native menu required");
#endif
    }
    void guidedTourTargetsRealControlsAndCanBeDismissed()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QSettings().remove("tutorial");
        QSettings().setValue("tutorial/directory", dir.path());
        MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.findChild<QAction *>("openTutorial")->trigger();
        auto *coach = window.findChild<TutorialCoach *>("tutorialCoach");
        QVERIFY(coach);
        QVERIFY(coach->isRunning());
        QVERIFY(window.findChild<QDockWidget *>("tutorialDock")->isHidden());
        auto *spotlight = window.findChild<QWidget *>("tutorialSpotlight");
        QTRY_VERIFY(spotlight->isVisible());
        QVERIFY(spotlight->testAttribute(Qt::WA_TransparentForMouseEvents));
        QVERIFY(!QIcon(":/brand/cinderluna-mascot.svg").pixmap(88, 88).isNull());
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        QCOMPARE(coach->target(), editor->viewport());
        editor->setFocus();
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " Interactive practice.");
        QVERIFY(editor->toPlainText().contains("Interactive practice."));
        auto *next = window.findChild<QPushButton *>("tutorialNext");
        next->click();
        QCOMPARE(coach->property("step").toInt(), 1);
        QCOMPARE(coach->target()->objectName(), QString("formatBoldButton"));
        window.findChild<QPushButton *>("tutorialBack")->click();
        QCOMPARE(coach->property("step").toInt(), 0);
        for (int i = 0; i < 11; ++i)
        {
            QVERIFY(coach->target());
            QTRY_VERIFY(coach->target()->isVisible());
            QTRY_VERIFY(!spotlight->property("highlightRect").toRect().isEmpty());
            QTRY_VERIFY(spotlight->isVisible());
            QTRY_VERIFY(QRect(coach->target()->mapTo(&window, QPoint()), coach->target()->size())
                            .intersects(spotlight->property("highlightRect").toRect()));
            auto *bubble = window.findChild<QWidget *>("tutorialBubble");
            QTRY_VERIFY(window.rect().contains(bubble->geometry()));
            if (i != 10)
                next->click();
        }
        next->click();
        QVERIFY(!coach->isRunning());
        window.findChild<QAction *>("guidedTutorial")->trigger();
        QVERIFY(coach->isRunning());
        window.findChild<QPushButton *>("tutorialClose")->click();
        QVERIFY(!coach->isRunning());
        const auto id = window.project().id;
        QVERIFY(window.saveTo(dir.filePath("practice.folimere")));
        window.loadProject(Project::blank());
        QVERIFY(!window.findChild<TutorialCoach *>("tutorialCoach"));
        QVERIFY(window.project().id != id);
        QVERIFY(window.close());
    }
    void interruptedSavedSessionRetainsCheckpointAndStartupOffersRecovery()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto directory = RecoveryStore::directory();
        const auto saved = dir.filePath("saved-session.folimere");
        QProcess process;
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", QApplication::platformName());
        process.setProcessEnvironment(environment);
        process.start(QCoreApplication::applicationDirPath() + "/recovery_fixture"
#if defined(Q_OS_WIN)
                                                               ".exe"
#endif
                      ,
                      {settingsDirectory_.path(), directory, saved});
        QVERIFY(process.waitForFinished(10000));
        QCOMPARE(process.exitCode(), 0);
        QCOMPARE(RecoveryStore::available(directory).size(), 1);
        const auto digest = ProjectStore::digest(saved);
        Project savedProject;
        QString error;
        QVERIFY(ProjectStore::load(saved, savedProject, error));
        QVERIFY(savedProject.scenes.first().html.contains("Interrupted unsaved manuscript checkpoint."));
        ProjectLauncher launcher;
        launcher.show();
        auto *recoveryAction = launcher.findChild<QPushButton *>("launcherRecovery");
        QVERIFY(recoveryAction);
        recoveryAction->click();
        QCOMPARE(launcher.request(), ProjectLauncher::Request::Recovery);
        MainWindow window;
        QVERIFY(!window.isVisible());
        bool recoveryFirst = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = window.findChild<QDialog *>("unsavedRecoveryDialog");
                               recoveryFirst = dialog && !window.findChild<QDialog *>("welcomeDialog");
                               if (dialog)
                                   dialog->accept();
                           });
        QVERIFY(window.reviewUnsavedRecovery());
        QVERIFY(recoveryFirst);
        QVERIFY(!window.isVisible());
        window.show();
        QCOMPARE(window.findChild<WriterPane *>("leftWriter")->currentEditor()->toPlainText(),
                 QString("Interrupted unsaved manuscript checkpoint."));
        QCOMPARE(ProjectStore::digest(saved), digest);
        QVERIFY(window.saveTo(dir.filePath("recovered-copy.folimere")));
        QVERIFY(window.close());
    }
    void keyboardFocusAndLocalEditingStayInTheirScope()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        auto *pane = window.findChild<WriterPane *>("leftWriter");
        auto *editor = pane->currentEditor();
        editor->setFocus();
        QTRY_VERIFY(editor->hasFocus());
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " manuscript-token");
        const auto prose = editor->toPlainText();
        auto *synopsis = window.findChild<QPlainTextEdit *>("sceneSynopsis");
        synopsis->setFocus();
        QTRY_VERIFY(synopsis->hasFocus());
        const auto before = synopsis->toPlainText();
        synopsis->moveCursor(QTextCursor::End);
        QTest::keyClicks(synopsis, " synopsis-token");
        QTest::keyClick(synopsis, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(synopsis->toPlainText(), before);
        QCOMPARE(editor->toPlainText(), prose);
        QTest::keyClicks(synopsis, " menu-undo-token");
        for (auto *menu : window.findChildren<QMenu *>())
            if (menu->title() == "&Edit")
                QMetaObject::invokeMethod(menu, "aboutToShow", Qt::DirectConnection);
        QVERIFY(window.findChild<QAction *>("formatUndo")->isEnabled());
        window.findChild<QAction *>("formatUndo")->trigger();
        QCOMPARE(synopsis->toPlainText(), before);
        QCOMPARE(editor->toPlainText(), prose);
        QTest::keyClick(synopsis, Qt::Key_B, Qt::ControlModifier);
        QCOMPARE(editor->toPlainText(), prose);
        QVERIFY(!editor->currentCharFormat().font().bold());
        QSignalSpy focusCommand(window.findChild<QAction *>("focusWriting"), &QAction::triggered);
        QTest::keyClick(synopsis, Qt::Key_E, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(focusCommand.count(), 1);
        QTRY_VERIFY(editor->hasFocus());
        QTest::keyClick(editor, Qt::Key_I, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_VERIFY(window.findChild<QLineEdit *>("sceneTitle")->hasFocus());
        window.findChild<QAction *>("focusNavigator")->trigger();
        auto *tree = window.findChild<QTreeWidget *>("sceneTree");
        QVERIFY(tree);
        QTRY_VERIFY(tree->hasFocus());
        tree->setCurrentItem(tree->topLevelItem(0)->child(0));
        QTest::keyClick(tree, Qt::Key_Down);
        QTRY_VERIFY(tree->hasFocus());
        tree->setCurrentItem(tree->topLevelItem(0)->child(0));
        QTest::keyClick(tree, Qt::Key_Return);
        QTRY_VERIFY(pane->currentEditor()->hasFocus());
        window.findChild<QAction *>("focusOtherPane")->trigger();
        auto *right = window.findChild<WriterPane *>("rightWriter");
        QTRY_VERIFY(right->currentEditor()->hasFocus());
        window.findChild<QAction *>("dockDocument3")->trigger();
        QCOMPARE(window.findChild<QSplitter *>("writingSplit")->orientation(), Qt::Vertical);
        QDialog modal(&window);
        auto *field = new QLineEdit(&modal);
        const auto count = window.project().scenes.size();
        modal.setModal(true);
        modal.show();
        field->setFocus();
        QCoreApplication::processEvents();
        QTest::keyClick(field, Qt::Key_N, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(window.project().scenes.size(), count);
        modal.close();
        QVERIFY(window.saveTo(dir.filePath("keyboard.folimere")));
        QVERIFY(window.close());
    }
    void offlineHelpUsesLiveBindingsAndFiltersCommands()
    {
        folimere::MainWindow window;
        window.show();
        auto *search = window.findChild<QAction *>("searchProject");
        search->setShortcut(QKeySequence("Ctrl+Shift+K"));
        window.findChild<QAction *>("keyboardShortcuts")->trigger();
        auto *dialog = window.findChild<QDialog *>("helpDialog");
        QVERIFY(dialog);
        QCOMPARE(dialog->windowTitle(), QString("Folimere help"));
        QVERIFY(!dialog->isModal());
        auto *table = dialog->findChild<QTreeWidget *>("shortcutTable");
        bool liveBinding = false;
        for (int i = 0; i < table->topLevelItemCount(); ++i)
            if (table->topLevelItem(i)->text(0) == "Search project")
                liveBinding = table->topLevelItem(i)->text(1).contains("Shift");
        QVERIFY(liveBinding);
        dialog->findChild<QLineEdit *>("shortcutFilter")->setText("Search project");
        int visible = 0;
        for (int i = 0; i < table->topLevelItemCount(); ++i)
            visible += !table->topLevelItem(i)->isHidden();
        QCOMPARE(visible, 1);
        window.findChild<QAction *>("aboutFolimere")->trigger();
        QCOMPARE(dialog->findChild<QTabWidget *>("helpTopics")->currentIndex(), 3);
        auto *about = qobject_cast<QTextBrowser *>(dialog->findChild<QTabWidget *>("helpTopics")->widget(3));
        QVERIFY(about->toPlainText().contains(FOLIMERE_VERSION));
        QVERIFY(about->toPlainText().contains("Microsoft Corporation"));
        dialog->close();
        QVERIFY(window.close());
    }
    void welcomeSkipIsRememberedAndCanBeReopened()
    {
        QSettings().remove("onboarding/welcomeSeen");
        folimere::MainWindow window;
        window.show();
        bool seen = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = window.findChild<QDialog *>("welcomeDialog");
                               seen = dialog != nullptr;
                               if (dialog)
                                   dialog->findChild<QPushButton *>("welcomeSkip")->click();
                           });
        const auto id = window.project().id;
        window.showWelcome(true);
        QVERIFY(seen);
        QCOMPARE(window.project().id, id);
        QVERIFY(QSettings().value("onboarding/welcomeSeen").toBool());
        window.showWelcome(true); // No second dialog and no timer needed to dismiss it.
        bool reopened = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = window.findChild<QDialog *>("welcomeDialog");
                               reopened = dialog != nullptr;
                               if (dialog)
                                   dialog->reject();
                           });
        window.findChild<QAction *>("showWelcome")->trigger();
        QVERIFY(reopened);
        QVERIFY(window.close());
    }
    void tutorialIsSeparateResumableAndResetDoesNotOverwrite()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        QSettings().remove("tutorial");
        QSettings().setValue("tutorial/directory", dir.filePath("tutorials"));
        const auto original = dir.filePath("real-project.folimere");
        QString tutorialPath;
        QUuid tutorialId;
        {
            MainWindow window;
            window.show();
            window.activateWindow();
            QVERIFY(window.saveTo(original));
            auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
            editor->setFocus();
            QTest::keyClicks(editor, "unsaved-real-writing");
            QTimer::singleShot(0, &window,
                               [&]
                               {
                                   if (auto *message =
                                           qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                                       message->button(QMessageBox::Cancel)->click();
                               });
            const auto originalId = window.project().id;
            window.findChild<QAction *>("openTutorial")->trigger();
            QCOMPARE(window.project().id, originalId);
            QVERIFY(editor->toPlainText().contains("unsaved-real-writing"));
            QCOMPARE(QDir(dir.filePath("tutorials")).entryList({"*.folimere"}, QDir::Files).size(), 0);
            QVERIFY(window.saveTo(original));
            QFile source(original);
            QVERIFY(source.open(QIODevice::ReadOnly));
            const auto bytes = source.readAll();
            source.close();
            window.findChild<QAction *>("openTutorial")->trigger();
            tutorialId = window.project().id;
            QVERIFY(tutorialId != originalId);
            tutorialPath = QSettings().value("tutorial/path").toString();
            QVERIFY(tutorialPath != original);
            auto *tasks = window.findChild<QListWidget *>("tutorialTasks");
            QVERIFY(tasks);
            QCOMPARE(tasks->count(), 7);
            tasks->item(0)->setCheckState(Qt::Checked);
            window.findChild<QDockWidget *>("tutorialDock")->close();
            window.findChild<QAction *>("tutorialChecklist")->trigger();
            QVERIFY(window.findChild<QDockWidget *>("tutorialDock")->isVisible());
            QFile check(original);
            QVERIFY(check.open(QIODevice::ReadOnly));
            QCOMPARE(check.readAll(), bytes);
            QVERIFY(bytes.contains("unsaved-real-writing"));
            QVERIFY(window.close());
        }
        {
            MainWindow window;
            window.show();
            window.findChild<QAction *>("openTutorial")->trigger();
            QCOMPARE(window.project().id, tutorialId);
            QCOMPARE(window.findChild<QListWidget *>("tutorialTasks")->item(0)->checkState(), Qt::Checked);
            QFile old(tutorialPath);
            QVERIFY(old.open(QIODevice::ReadOnly));
            const auto previousBytes = old.readAll();
            old.close();
            QTimer::singleShot(0, &window,
                               [&]
                               {
                                   if (auto *message =
                                           qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                                       message->button(QMessageBox::Yes)->click();
                               });
            window.findChild<QAction *>("resetTutorial")->trigger();
            QVERIFY(window.project().id != tutorialId);
            QVERIFY(QSettings().value("tutorial/path").toString() != tutorialPath);
            QCOMPARE(window.findChild<QListWidget *>("tutorialTasks")->item(0)->checkState(), Qt::Unchecked);
            QVERIFY(old.open(QIODevice::ReadOnly));
            QCOMPARE(old.readAll(), previousBytes);
            QVERIFY(window.close());
        }
    }
    void tutorialCreationFailureAndSaveErrorsKeepCurrentWriting()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.show();
        const auto projectId = window.project().id;
        const auto blocker = dir.filePath("not-a-folder");
        QFile file(blocker);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QSettings().remove("tutorial");
        QSettings().setValue("tutorial/directory", blocker + "/child");
        bool explained = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                               explained = message && message->text().contains("unchanged") &&
                                           !message->detailedText().isEmpty();
                               if (message)
                                   message->accept();
                           });
        window.findChild<QAction *>("openTutorial")->trigger();
        QVERIFY(explained);
        QCOMPARE(window.project().id, projectId);
        const auto replaced = dir.filePath("replaced-tutorial.folimere");
        QString error;
        QVERIFY(folimere::ProjectStore::save(replaced, folimere::Project::blank(), {}, error));
        QSettings().setValue("tutorial/path", replaced);
        QSettings().setValue("tutorial/project", QUuid::createUuid().toString());
        const auto digest = folimere::ProjectStore::digest(replaced);
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               if (auto *message =
                                       qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                                   message->accept();
                           });
        window.findChild<QAction *>("openTutorial")->trigger();
        QCOMPARE(window.project().id, projectId);
        QCOMPARE(folimere::ProjectStore::digest(replaced), digest);
        QLockFile lock(dir.filePath("locked.folimere.lock"));
        QVERIFY(lock.tryLock());
        QVERIFY(!window.saveTo(dir.filePath("locked.folimere")));
        QVERIFY(window.findChild<QLabel *>("saveStatus")->text().contains("memory"));
        QVERIFY(window.findChild<QPushButton *>("saveFailureDetails")->isVisible());
        QVERIFY(window.findChild<QPushButton *>("statusSaveAction")->isVisible());
        QVERIFY(window.saveTo(dir.filePath("saved.folimere")));
        QVERIFY(window.findChild<QPushButton *>("saveFailureDetails")->isHidden());
        QVERIFY(window.close());
    }
    void chapterDialogSuggestsNextNumberAndSelectsItForReplacement()
    {
        using namespace folimere;
        MainWindow window;
        window.loadProject(Project::blank());
        window.show();
        const auto create = [&window](const QString &expected, bool accept)
        {
            bool inspected = false;
            QTimer::singleShot(0, &window,
                               [&]
                               {
                                   auto *dialog = window.findChild<QDialog *>("requiredTitleDialog");
                                   if (!dialog)
                                       return;
                                   auto *field = dialog->findChild<QLineEdit *>("requiredTitle");
                                   inspected = field->text() == expected && field->selectedText() == expected;
                                   if (accept)
                                       dialog->accept();
                                   else
                                       dialog->reject();
                               });
            window.findChild<QAction *>("addChapter")->trigger();
            return inspected;
        };
        QVERIFY(create("Chapter 2", true));
        QCOMPARE(window.project().chapters.last().title, QString("Chapter 2"));
        QVERIFY(create("Chapter 3", false));
        QCOMPARE(window.project().chapters.size(), 2);
        auto project = Project::blank();
        project.chapters.first().title = "Chapter 9";
        window.loadProject(project);
        QVERIFY(create("Chapter 10", true));
        QCOMPARE(window.project().chapters.last().title, QString("Chapter 10"));
    }
    void requiredTitleValidationKeepsDialogOpenAndCancelDoesNotMutate()
    {
        folimere::MainWindow window;
        window.show();
        const auto count = window.project().scenes.size();
        bool blankDisabled = false, valueEnabled = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = window.findChild<QDialog *>("requiredTitleDialog");
                               if (!dialog)
                                   return;
                               auto *field = dialog->findChild<QLineEdit *>("requiredTitle");
                               auto *buttons = dialog->findChild<QDialogButtonBox *>();
                               field->setText("   ");
                               blankDisabled = !buttons->button(QDialogButtonBox::Ok)->isEnabled();
                               field->setText("A new scene");
                               valueEnabled = buttons->button(QDialogButtonBox::Ok)->isEnabled();
                               dialog->reject();
                           });
        window.findChild<QAction *>("addScene")->trigger();
        QVERIFY(blankDisabled);
        QVERIFY(valueEnabled);
        QCOMPARE(window.project().scenes.size(), count);
        QVERIFY(window.close());
    }
    void init()
    {
        QSettings().setValue("recovery/directory",
                             settingsDirectory_.path() + "/recovery-" + QTest::currentTestFunction());
    }
    void gapWorkflowsReadersReplaceChapterManagerAndExportPreview()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        MainWindow window;
        auto p = Project::sample();
        for (auto &scene : p.scenes)
            scene.html = "<p><b>fox</b> foxes fox</p>";
        p.scenes[0].notes = "fox private";
        window.loadProject(p);
        window.show();
        window.activateWindow();
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " live-reader-token");
        bool chapterRead = false, manuscriptRead = false, exportSeen = false;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               auto *reader = dialog->findChild<QTextEdit *>("chapterReader");
                               chapterRead = reader && reader->isReadOnly() &&
                                             reader->toPlainText().contains("live-reader-token") &&
                                             !reader->toPlainText().contains("fox private");
                               dialog->reject();
                           });
        window.findChild<QAction *>("readChapter")->trigger();
        QVERIFY(chapterRead);
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               auto *reader = dialog->findChild<QTextEdit *>("manuscriptReader");
                               manuscriptRead = reader && reader->isReadOnly() &&
                                                reader->toPlainText().contains("Winter Halt") &&
                                                !reader->toPlainText().contains("The riverside inn") &&
                                                reader->toPlainText().contains("live-reader-token");
                               dialog->reject();
                           });
        window.findChild<QAction *>("readManuscript")->trigger();
        QVERIFY(manuscriptRead);
        const auto original = editor->document()->toHtml();
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               dialog->findChild<QLineEdit *>("replaceFind")->setText("fox");
                               dialog->findChild<QLineEdit *>("replaceWith")->setText("owl");
                               dialog->findChild<QComboBox *>("replaceScope")->setCurrentIndex(2);
                               dialog->findChild<QCheckBox *>("replaceWhole")->setChecked(true);
                               dialog->findChild<QPushButton *>("replacePreviewButton")->click();
                               auto *matches = dialog->findChild<QListWidget *>("replacePreview");
                               exportSeen =
                                   matches->count() == 14; // Shared scenes counted once across all routes.
                               dialog->findChild<QPushButton *>("replaceAll")->click();
                           });
        window.findChild<QAction *>("replaceText")->trigger();
        QVERIFY(exportSeen);
        QVERIFY(editor->toPlainText().contains("owl foxes owl"));
        editor->undo();
        QCOMPARE(editor->document()->toHtml(), original);
        QVERIFY(window.saveTo(dir.filePath("workflows.folimere")));
        Project loaded;
        QString error;
        QVERIFY(ProjectStore::load(dir.filePath("workflows.folimere"), loaded, error));
        QVERIFY(loaded.scenes.last().html.contains("owl"));
        QCOMPARE(loaded.scenes[0].notes, QString("fox private"));
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               auto *order = dialog->findChild<QListWidget *>("exportSceneOrder");
                               auto *preview = dialog->findChild<QPlainTextEdit *>("exportPreview");
                               exportSeen = order && order->count() == 6 && preview &&
                                            !preview->toPlainText().contains("fox private") &&
                                            !preview->toPlainText().contains("The riverside inn");
                               dialog->findChild<QComboBox *>("exportFormat")->setCurrentIndex(1);
                               exportSeen &= preview->toPlainText().startsWith("# The Last Train North");
                               dialog->reject();
                           });
        QAction *exportAction = nullptr;
        for (auto *action : window.findChildren<QAction *>())
            if (action->text() == "Export selected path…")
                exportAction = action;
        QVERIFY(exportAction);
        exportAction->trigger();
        QVERIFY(exportSeen);
        const auto first = window.project().chapters[0].id;
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               dialog->findChild<QListWidget *>("chapterManagerList")->setCurrentRow(0);
                               dialog->findChild<QPushButton *>("chapterDown")->click();
                               dialog->reject();
                           });
        window.findChild<QAction *>("manageChapters")->trigger();
        QCOMPARE(window.project().chapters[0].id, first);
        QTimer::singleShot(
            0, &window,
            [&]
            {
                auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                if (!dialog)
                    return;
                dialog->findChild<QListWidget *>("chapterManagerList")->setCurrentRow(0);
                dialog->findChild<QPushButton *>("chapterDown")->click();
                dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->click();
            });
        window.findChild<QAction *>("manageChapters")->trigger();
        QCOMPARE(window.project().chapters[1].id, first);
        QVERIFY(window.project().validate(error));
        QVERIFY(window.saveTo(dir.filePath("workflows.folimere")));
        QVERIFY(window.close());
    }
    void importParsingIsTransactionalAndEscapesRichText()
    {
        using namespace folimere;
        auto project = Project::blank();
        const auto path = project.paths[0].id;
        const auto anchor = project.scenes[0].id;
        QString error;
        const auto ids =
            importPlainText(project, path, anchor, "Imported",
                            QString::fromUtf8("<b>Literal</b> नमस्ते\r\n***\r\nSecond paragraph"), true, error);
        QCOMPARE(ids.size(), 2);
        QCOMPARE(project.scenes.size(), 3);
        QTextDocument text;
        text.setHtml(project.scene(ids[0])->html);
        QCOMPARE(text.toPlainText(), QString::fromUtf8("<b>Literal</b> नमस्ते"));
        QCOMPARE(project.paths[0].scenes[1].scene, ids[0]);
        QCOMPARE(project.paths[0].scenes[2].scene, ids[1]);
        const auto size = project.scenes.size();
        QVERIFY(importPlainText(project, {}, anchor, "Invalid", "Text", false, error).isEmpty());
        QVERIFY(importPlainText(project, path, anchor, "Empty", "***", true, error).isEmpty());
        QCOMPARE(project.scenes.size(), size);
        QVERIFY(project.validate(error));
        QTextDocument matches;
        matches.setPlainText("Fox foxes fox");
        QCOMPARE(findMatches(matches, "fox", QTextDocument::FindWholeWords).size(), 2);
        QCOMPARE(findMatches(matches, "fox", QTextDocument::FindCaseSensitively).size(), 2);
        QVERIFY(findMatches(matches, {}).isEmpty());
    }
    void importPreviewCancelAndCommitPreserveSource()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto source = dir.filePath("import.txt");
        QFile file(source);
        QVERIFY(file.open(QIODevice::WriteOnly));
        const QByteArray bytes("First import\n***\nSecond import");
        file.write(bytes);
        file.close();
        MainWindow window;
        window.show();
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs, true);
        bool previewSeen = false;
        for (bool accept : {false, true})
        {
            QTimer::singleShot(
                0, &window,
                [&, accept]
                {
                    auto *picker = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
                    if (!picker)
                        return;
                    picker->selectFile(source);
                    QTimer::singleShot(0, &window,
                                       [&, accept]
                                       {
                                           auto *dialog =
                                               qobject_cast<QDialog *>(QApplication::activeModalWidget());
                                           if (!dialog)
                                               return;
                                           auto *split = dialog->findChild<QComboBox *>("importSplit");
                                           if (!split)
                                           {
                                               dialog->reject();
                                               return;
                                           }
                                           split->setCurrentIndex(1);
                                           previewSeen =
                                               dialog->findChild<QListWidget *>("importScenes")->count() == 2;
                                           if (accept)
                                               dialog->accept();
                                           else
                                               dialog->reject();
                                       });
                    QMetaObject::invokeMethod(picker, "accept", Qt::DirectConnection);
                });
            window.findChild<QAction *>("importText")->trigger();
            QVERIFY(previewSeen);
            QCOMPARE(window.project().scenes.size(), accept ? 3 : 1);
        }
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs, false);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), bytes);
        file.close();
        QVERIFY(window.saveTo(dir.filePath("imported.folimere")));
        QVERIFY(window.close());
    }
    void workspaceRestoresTabsCursorPathPanelsAndProfiles()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("workspace.folimere");
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        const auto second = window.project().scenes[1].id;
        select(window, second);
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        auto cursor = editor->textCursor();
        cursor.setPosition(14);
        editor->setTextCursor(cursor);
        window.findChild<QComboBox *>("pathChoice")->setCurrentIndex(1);
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        window.findChild<QTabBar *>("workspaceTabs")->setCurrentIndex(3);
        window.findChild<QListWidget *>("characterList")->setCurrentRow(0);
        QVERIFY(window.saveTo(path));
        QVERIFY(window.close());
        window.loadProject(Project::blank());
        MainWindow restored;
        restored.openPath(path);
        restored.show();
        QCOMPARE(restored.findChild<QComboBox *>("pathChoice")->currentIndex(), 1);
        QCOMPARE(restored.findChild<QTabBar *>("workspaceTabs")->currentIndex(), 3);
        QCOMPARE(restored.findChild<QTabWidget *>("characterTabs")->count(), 1);
        auto *left = restored.findChild<WriterPane *>("leftWriter");
        QCOMPARE(left->currentScene(), second);
        QCOMPARE(left->currentEditor()->textCursor().position(), 14);
        QVERIFY(!restored.findChild<WriterPane *>("rightWriter")->isHidden());
        QVERIFY(restored.close());
        auto changed = restored.project();
        restored.loadProject(Project::blank());
        changed.removeScene(second);
        QString error;
        QVERIFY(ProjectStore::save(path, changed, ProjectStore::digest(path), error));
        MainWindow stale;
        stale.openPath(path);
        stale.show();
        // The deleted scene is discarded, while the independent Characters
        // document in that pane remains a valid restored view.
        auto *staleRight = stale.findChild<WriterPane *>("rightWriter");
        QVERIFY(!staleRight->isHidden());
        QCOMPARE(staleRight->currentWidget(), stale.findChild<QWidget *>("charactersPanel"));
        for (auto *pane : {stale.findChild<WriterPane *>("leftWriter"), staleRight})
            for (int i = 0; i < pane->count(); ++i)
                QVERIFY(pane->widget(i)->property("sceneId").toUuid() != second);
        QVERIFY(stale.findChild<WriterPane *>("leftWriter")->currentScene() != second);
        QVERIFY(stale.close());
    }
    void recoveryWriteFailureIsVisibleAndKeepsDirtyText()
    {
        using namespace folimere;
        QTemporaryDir destination(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(destination.isValid());
        MainWindow window;
        window.show();
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->setPlainText("First unsaved checkpoint");
        const QDir dir(RecoveryStore::directory());
        QTRY_COMPARE(dir.entryList({"*.folimere"}, QDir::Files).size(), 1);
        const auto path = dir.filePath(dir.entryList({"*.folimere"}, QDir::Files).first());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("broken checkpoint");
        file.close();
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " retained writing");
        QTRY_VERIFY(window.findChild<QLabel *>("saveStatus")->text().contains("recovery checkpoint failed"));
        QVERIFY(editor->toPlainText().endsWith("retained writing"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("broken checkpoint"));
        file.close();
        QVERIFY(window.saveTo(destination.filePath("preserved.folimere")));
        QVERIFY(window.close());
    }
    void interruptedProcessRecoversCheckpointWithoutReplacingOriginals()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto directory = RecoveryStore::directory();
        QProcess process;
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", QApplication::platformName());
        process.setProcessEnvironment(environment);
        process.start(QCoreApplication::applicationDirPath() + "/recovery_fixture"
#if defined(Q_OS_WIN)
                                                               ".exe"
#endif
                      ,
                      {settingsDirectory_.path(), directory});
        QVERIFY(process.waitForFinished(10000));
        QCOMPARE(process.exitCode(), 0);
        QCOMPARE(RecoveryStore::available(directory).size(), 1);
        MainWindow window;
        window.show();
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (dialog)
                                   dialog->accept();
                           });
        window.findChild<QAction *>("recoverUnsaved")->trigger();
        QCOMPARE(window.findChild<WriterPane *>("leftWriter")->currentEditor()->toPlainText(),
                 QString("Interrupted unsaved manuscript checkpoint."));
        QCOMPARE(window.project().characters.size(), 2);
        QVERIFY(window.saveTo(dir.filePath("recovered.folimere")));
        QCOMPARE(RecoveryStore::available(directory).size(), 1); // Source copy deliberately retained.
        QVERIFY(window.close());
    }
    void themeTextContrast()
    {
        const auto luminance = [](const QColor &c)
        {
            auto linear = [](double x)
            { return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4); };
            return 0.2126 * linear(c.redF()) + 0.7152 * linear(c.greenF()) + 0.0722 * linear(c.blueF());
        };
        const auto contrast = [&](QColor a, QColor b)
        {
            const auto x = luminance(a), y = luminance(b);
            return (qMax(x, y) + 0.05) / (qMin(x, y) + 0.05);
        };
        for (const auto &entry : folimere::availableThemes())
            for (bool dark : {false, true})
            {
                const auto colors = folimere::themeColors(entry.second, dark);
                QVERIFY(contrast(colors.text, colors.background) >= 4.5);
                QVERIFY(contrast(colors.selectedText, colors.selection) >= 4.5);
                QVERIFY(contrast(colors.accent, colors.background) >= 3.0);
            }
    }
    void initTestCase()
    {
        QVERIFY(settingsDirectory_.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory_.path());
        QApplication::setOrganizationName("CinderlunaTests");
        QApplication::setApplicationName("FolimereTests");
        QApplication::setWindowIcon(QIcon(QFINDTESTDATA("../assets/brand/folimere-icon.svg")));
    }
    void cleanup()
    {
        folimere::ThemeManager::instance().setPreferences(folimere::ColorTheme::Olive,
                                                          folimere::Appearance::Light);
    }
    void independentThemesPersistWithoutChangingManuscript()
    {
        using namespace folimere;
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        select(window, window.project().scenes[1].id);
        const auto path = directory.filePath("appearance.folimere");
        QVERIFY(window.saveTo(path));
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        const auto html = editor->document()->toHtml();
        const auto digest = ProjectStore::digest(path);
        window.findChild<QAction *>("themeOlive")->trigger();
        window.findChild<QAction *>("appearanceDark")->trigger();
        auto &manager = ThemeManager::instance();
        QVERIFY(manager.isDark());
        QCOMPARE(manager.theme(), ColorTheme::Olive);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-olive-dark.png");
        window.findChild<QTabBar *>("workspaceTabs")->setCurrentIndex(2);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-olive-dark-paths.png");
        window.findChild<QTabBar *>("workspaceTabs")->setCurrentIndex(0);
        window.findChild<QAction *>("appearanceLight")->trigger();
        QVERIFY(!manager.isDark());
        QCOMPARE(manager.theme(), ColorTheme::Olive);
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-olive-light.png");
        window.findChild<QAction *>("themeForest")->trigger();
        QVERIFY(!manager.isDark());
        QCOMPARE(manager.theme(), ColorTheme::Forest);
        QSettings settings;
        QCOMPARE(settings.value("ui/theme").toString(), QString("forest"));
        QCOMPARE(settings.value("ui/appearance").toString(), QString("light"));
        manager.reload();
        QCOMPARE(manager.theme(), ColorTheme::Forest);
        QCOMPARE(manager.appearance(), Appearance::Light);
        window.findChild<QAction *>("appearanceSystem")->trigger();
        QCOMPARE(manager.appearance(), Appearance::System);
        for (const auto &entry : availableThemes())
            for (auto appearance : {Appearance::Light, Appearance::Dark, Appearance::System})
            {
                auto *action = window.findChild<QAction *>("theme" + entry.first);
                QVERIFY(action);
                action->trigger();
                QVERIFY(manager.setPreferences(entry.second, appearance));
                manager.reload();
                QCOMPARE(manager.theme(), entry.second);
                QCOMPARE(manager.appearance(), appearance);
                QVERIFY(action->isChecked());
                QCOMPARE(editor->document()->toHtml(), html);
            }
        QCOMPARE(editor->document()->toHtml(), html);
        QVERIFY(!editor->document()->isModified());
        QSignalSpy unexpectedEdit(editor->document(), &QTextDocument::contentsChanged);
        QVERIFY(!unexpectedEdit.wait(1700));
        QCOMPARE(ProjectStore::digest(path), digest);
        QVERIFY(window.close());
    }
    void titlebarSearchFindsNotesAndUnsavedWriting()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        auto *header = window.findChild<WindowHeader *>("applicationHeader");
        auto *clear = search->findChild<QToolButton *>();
        QVERIFY(clear);
        QTRY_VERIFY(!clear->isVisible());
        QSignalSpy textChanges(search, &QLineEdit::textChanged);
        QCOMPARE(search->parentWidget(), header);
        QTest::keyClick(&window, Qt::Key_K, Qt::ControlModifier);
        QTRY_VERIFY(search->hasFocus());
        QTest::keyClicks(search, "sender unnamed");
        QTRY_VERIFY(clear->isVisible());
        auto *model = window.findChild<QStandardItemModel *>("projectSearchResults");
        QTRY_COMPARE(model->rowCount(), 1);
        QCOMPARE(model->index(0, 0).data(Qt::UserRole + 1).toString(), QString("Notes"));
        auto *popup = search->completer()->popup();
        QTRY_VERIFY(popup->isVisible());
        popup->setCurrentIndex({});
        QTest::keyClick(popup, Qt::Key_Down);
        QTest::keyClick(popup, Qt::Key_Return);
        QTRY_COMPARE(window.findChild<QLineEdit *>("sceneTitle")->text(), QString("An unopened envelope"));
        QVERIFY(search->text().isEmpty());
        QTRY_VERIFY(!clear->isVisible());
        QVERIFY(!textChanges.isEmpty());
        QCOMPARE(textChanges.last().first().toString(), QString());
        auto *editor = window.findChild<WriterPane *>("leftWriter")->currentEditor();
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " unsaved-needle");
        search->setFocus();
        search->setText("unsaved-needle");
        QTRY_COMPARE(model->rowCount(), 1);
        QTRY_COMPARE(model->index(0, 0).data(Qt::UserRole + 1).toString(), QString("Manuscript"));
        QTRY_VERIFY(popup->isVisible());
        QTest::mouseClick(popup->viewport(), Qt::LeftButton, Qt::NoModifier,
                          popup->visualRect(popup->model()->index(0, 0)).center());
        QTRY_VERIFY(search->text().isEmpty());
        QTRY_VERIFY(!clear->isVisible());
        search->setFocus();
        search->setText("Mira");
        QTRY_VERIFY(clear->isVisible());
        QTest::mouseClick(clear, Qt::LeftButton);
        QTRY_VERIFY(search->text().isEmpty());
        QTRY_VERIFY(!clear->isVisible());
        search->setFocus();
        QTRY_VERIFY(search->hasFocus());
        search->setText("Mira");
        QTRY_VERIFY(popup->isVisible());
        QVERIFY(model->index(0, 0).data(Qt::UserRole + 3).toBool());
        QVERIFY(popup->model()->index(0, 0).data(Qt::UserRole + 3).toBool());
        QTest::mouseClick(popup->viewport(), Qt::LeftButton, Qt::NoModifier,
                          popup->visualRect(popup->model()->index(0, 0)).center());
        QTRY_VERIFY(search->text().isEmpty());
        QTRY_VERIFY(!clear->isVisible());
        QTRY_VERIFY(window.findChild<QTabWidget *>("characterTabs")->isVisible());
        QVERIFY(window.saveTo(dir.filePath("search.folimere")));
        QVERIFY(window.close());
    }
    void editorZoomIsViewOnlySharedAndRestored()
    {
        using namespace folimere;
        QSettings().remove("ui/editorZoom");
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        auto *left = window.findChild<WriterPane *>("leftWriter");
        auto *editor = left->currentEditor();
        QCoreApplication::processEvents();
        auto *doc = editor->document();
        const auto html = doc->toHtml();
        const auto font = doc->defaultFont();
        const int height = editor->cursorRect().height();
        const bool modified = doc->isModified();
        const bool undo = doc->isUndoAvailable();
        QSignalSpy changes(doc, &QTextDocument::contentsChanged);
        auto *in = window.findChild<QAction *>("editorZoomIn");
        auto *out = window.findChild<QAction *>("editorZoomOut");
        auto *reset = window.findChild<QAction *>("editorZoomReset");
        auto *percentage = window.findChild<QToolButton *>("editorZoomResetButton");
        const int percentageWidth = percentage->width();
        QCOMPARE(percentage->minimumWidth(), percentage->maximumWidth());
        for (int i = 0; i < 5; ++i)
            in->trigger();
        QTRY_VERIFY(editor->cursorRect().height() > height);
        QCOMPARE(window.findChild<QToolButton *>("editorZoomResetButton")->text(), QString("150%"));
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        auto *right = window.findChild<WriterPane *>("rightWriter")->currentEditor();
        QCOMPARE(right->document(), doc);
        QCOMPARE(right->cursorRect().height(), editor->cursorRect().height());
        for (int i = 0; i < 20; ++i)
            in->trigger();
        QVERIFY(!in->isEnabled());
        QCOMPARE(QSettings().value("ui/editorZoom").toInt(), 200);
        QCOMPARE(percentage->width(), percentageWidth);
        for (int i = 0; i < 30; ++i)
            out->trigger();
        QVERIFY(!out->isEnabled());
        QCOMPARE(QSettings().value("ui/editorZoom").toInt(), 50);
        QCOMPARE(percentage->width(), percentageWidth);
        reset->trigger();
        const auto position = right->viewport()->rect().center();
        QWheelEvent wheel(position, right->viewport()->mapToGlobal(position), QPoint(), QPoint(0, 120),
                          Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(right->viewport(), &wheel);
        QCOMPARE(window.findChild<QToolButton *>("editorZoomResetButton")->text(), QString("110%"));
        QCOMPARE(doc->toHtml(), html);
        QCOMPARE(doc->defaultFont(), font);
        QCOMPARE(doc->isModified(), modified);
        QCOMPARE(doc->isUndoAvailable(), undo);
        QCOMPARE(changes.count(), 0);
        MainWindow restored;
        restored.show();
        QCOMPARE(restored.findChild<QToolButton *>("editorZoomResetButton")->text(), QString("110%"));
        reset->trigger();
    }
    void inspectorToolbarToggleAnimatesAndReversesWithoutDisablingCharacterAccess()
    {
        using namespace folimere;
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        auto *shell = window.findChild<QWidget *>("inspectorShell");
        auto *inspector = window.findChild<QWidget *>("sceneInspector");
        auto *toggle = window.findChild<QAction *>("toggleRightPanel");
        QVERIFY(toggle->isEnabled());
        QVERIFY(!toggle->isCheckable());
        const int initial = shell->width();
        toggle->trigger();
        auto *animation = window.findChild<QVariantAnimation *>("inspectorWidthAnimation");
        QVERIFY(animation);
        QCOMPARE(animation->state(), QAbstractAnimation::Running);
        QTRY_VERIFY(shell->width() < initial);
        QVERIFY(shell->width() > 18);
        toggle->trigger();
        QTRY_COMPARE(shell->maximumWidth(), QWIDGETSIZE_MAX);
        QVERIFY(inspector->isVisible());
        QVERIFY(shell->width() >= 263);
        window.findChild<QTabBar *>("workspaceTabs")->setCurrentIndex(3);
        QVERIFY(toggle->isEnabled());
        toggle->trigger();
        QTRY_VERIFY(inspector->isHidden());
        QCOMPARE(shell->width(), 18);
        QVERIFY(!toggle->isChecked());
        QCOMPARE(window.findChild<QPushButton *>("collapseInspector")->accessibleName(),
                 QString("Expand inspector"));
        toggle->trigger();
        QTRY_COMPARE(shell->maximumWidth(), QWIDGETSIZE_MAX);
        QVERIFY(inspector->isVisible());
    }
    void characterPanelLivesInsideDocumentPaneAndCanCloseReopenAndDock()
    {
        using namespace folimere;
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        auto *writer = window.findChild<WriterPane *>("leftWriter");
        auto *scenePage = writer->currentWidget();
        auto *sceneEditor = writer->currentEditor();
        const auto html = sceneEditor->document()->toHtml();
        auto *mode = window.findChild<QTabBar *>("workspaceTabs");
        mode->setCurrentIndex(3);
        auto *panel = window.findChild<QWidget *>("charactersPanel");
        QVERIFY(panel);
        QCOMPARE(writer->currentWidget(), panel);
        QVERIFY(writer->indexOf(scenePage) >= 0);
        QVERIFY(window.findChild<QWidget *>("formattingToolbar")->isVisible());
        QVERIFY(window.findChild<QWidget *>("inspectorShell")->isVisible());
        QVERIFY(!writer->currentEditor());
        window.findChild<QListWidget *>("characterList")->setCurrentRow(0);
        auto *profiles = window.findChild<QTabWidget *>("characterTabs");
        QCOMPARE(profiles->count(), 1);
        QVERIFY(writer->isAncestorOf(profiles));
        auto *profile = profiles->currentWidget();
        writer->closeTab(writer->indexOf(panel));
        QVERIFY(!panel->isVisible());
        QTest::mouseClick(mode, Qt::LeftButton, Qt::NoModifier, mode->tabRect(3).center());
        QCOMPARE(profiles->currentWidget(), profile);
        QCOMPARE(writer->currentWidget(), panel);
        auto *right = window.findChild<WriterPane *>("rightWriter");
        QVERIFY(QMetaObject::invokeMethod(writer, "tabDockRequested", Qt::DirectConnection,
                                          Q_ARG(WriterPane *, writer), Q_ARG(QWidget *, panel),
                                          Q_ARG(int, int(WriterPane::SplitRight))));
        QVERIFY(!right->isHidden());
        QCOMPARE(right->currentWidget(), panel);
        QCOMPARE(writer->currentWidget(), scenePage);
        QCOMPARE(sceneEditor->document()->toHtml(), html);
        right->closeTab(right->indexOf(panel));
        QTRY_VERIFY(right->isHidden());
        window.loadProject(Project::blank());
        QCOMPARE(profiles->count(), 0);
        QVERIFY(window.findChild<QWidget *>("charactersPanel"));
    }
    void characterProfilesLinkScenesSearchAutosaveAndReopen()
    {
        using namespace folimere;
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("cast.folimere");
        MainWindow window;
        window.loadProject(Project::sample());
        window.show();
        window.activateWindow();
        auto *writer = window.findChild<WriterPane *>("leftWriter");
        const auto prose = writer->currentEditor()->document()->toHtml();
        auto *section = window.findChild<QTabBar *>("workspaceTabs");
        section->setCurrentIndex(3);
        QTest::mouseClick(window.findChild<QPushButton *>("addCharacter"), Qt::LeftButton);
        QCOMPARE(window.project().characters.size(), 3);
        const auto characterId = window.project().characters.last().id;
        auto *tabs = window.findChild<QTabWidget *>("characterTabs");
        auto *profile = qobject_cast<CharacterEditor *>(tabs->currentWidget());
        QVERIFY(profile);
        QCOMPARE(profile->characterId(), characterId);
        auto *name = profile->findChild<QLineEdit *>("characterName");
        name->selectAll();
        QTest::keyClicks(name, "Ada");
        QTest::keyClicks(profile->findChild<QLineEdit *>("characterAliases"), "Station keeper");
        QTest::keyClicks(profile->findChild<QLineEdit *>("characterRole"), "Guide");
        QTest::keyClicks(profile->findChild<QLineEdit *>("characterGroup"), "Railway");
        auto *notes = profile->findChild<QPlainTextEdit *>("characterNotes");
        QTest::keyClicks(notes, "character-private-needle");
        QCOMPARE(window.project().character(characterId)->name, QString("Ada"));
        QCOMPARE(tabs->tabText(tabs->currentIndex()), QString("Ada"));
        auto *filter = window.findChild<QLineEdit *>("characterFilter");
        filter->setText("station keeper");
        auto *list = window.findChild<QListWidget *>("characterList");
        QCOMPARE(list->count(), 1);
        QCOMPARE(list->item(0)->data(Qt::UserRole).toUuid(), characterId);
        filter->clear();
        auto *link = profile->findChild<QPushButton *>("linkCharacterScenes");
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (dialog)
                                   dialog->reject();
                           });
        link->click();
        QVERIFY(!window.project().scenes[0].characters.contains(characterId));
        QTimer::singleShot(0, &window,
                           [&]
                           {
                               auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                               if (!dialog)
                                   return;
                               auto *choices = dialog->findChild<QListWidget *>("characterSceneChoices");
                               choices->item(0)->setCheckState(Qt::Checked);
                               choices->item(choices->count() - 1)->setCheckState(Qt::Checked);
                               dialog->accept();
                           });
        link->click();
        QVERIFY(window.project().scenes[0].characters.contains(characterId));
        QVERIFY(window.project().scenes.last().characters.contains(characterId));
        auto *appearances = profile->findChild<QListWidget *>("characterAppearances");
        QCOMPARE(appearances->count(), 2);
        auto *route = profile->findChild<QComboBox *>("characterAppearanceRoute");
        route->setCurrentIndex(1);
        QCOMPARE(appearances->count(), 1); // The inn is outside the main manuscript.
        route->setCurrentIndex(2);
        QCOMPARE(appearances->count(), 2);
        const auto mainRoute = window.project().paths[0].id;
        auto *pathChoice = window.findChild<QComboBox *>("pathChoice");
        const auto inn = window.project().scenes.last().id;
        auto *innItem = appearances->item(1);
        QCOMPARE(innItem->data(Qt::UserRole).toUuid(), inn);
        QVERIFY(QMetaObject::invokeMethod(appearances, "itemActivated", Qt::DirectConnection,
                                          Q_ARG(QListWidgetItem *, innItem)));
        QCOMPARE(section->currentIndex(), 0);
        QCOMPARE(pathChoice->currentData().toUuid(), mainRoute);
        QCOMPARE(writer->currentScene(), inn);
        auto *cast = window.findChild<QListWidget *>("sceneCast");
        QCOMPARE(cast->item(2)->checkState(), Qt::Checked);
        cast->item(2)->setCheckState(Qt::Unchecked);
        QVERIFY(!window.project().scenes.last().characters.contains(characterId));
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        window.activateWindow();
        QCoreApplication::processEvents();
        search->setFocus();
        QTRY_VERIFY(search->hasFocus());
        search->setText("character-private-needle");
        auto *model = window.findChild<QStandardItemModel *>("projectSearchResults");
        QTRY_COMPARE(model->rowCount(), 1);
        QCOMPARE(model->index(0, 0).data(Qt::UserRole).toUuid(), characterId);
        QVERIFY(model->index(0, 0).data(Qt::UserRole + 3).toBool());
        auto *popup = search->completer()->popup();
        QTRY_VERIFY(popup->isVisible());
        popup->setCurrentIndex({});
        QTest::keyClick(popup, Qt::Key_Down);
        QTest::keyClick(popup, Qt::Key_Return);
        QTRY_COMPARE(section->currentIndex(), 3);
        QCOMPARE(tabs->count(), 1);
        QCOMPARE(profile->characterId(), characterId);
        QCOMPARE(renderManuscript(window.project(), mainRoute, false).contains("character-private-needle"),
                 false);
        QVERIFY(QMetaObject::invokeMethod(tabs, "tabCloseRequested", Qt::DirectConnection, Q_ARG(int, 0)));
        QCOMPARE(tabs->count(), 0);
        QCOMPARE(window.project().character(characterId)->notes, QString("character-private-needle"));
        list->setCurrentRow(2);
        QCOMPARE(tabs->count(), 1);
        profile = qobject_cast<CharacterEditor *>(tabs->currentWidget());
        QCOMPARE(profile->characterId(), characterId);
        QVERIFY(window.saveTo(path));
        const QByteArray beforeAutosave = ProjectStore::digest(path);
        QTest::keyClicks(profile->findChild<QPlainTextEdit *>("characterMotivation"), "Protect the station");
        QTRY_VERIFY_WITH_TIMEOUT(ProjectStore::digest(path) != beforeAutosave, 5000);
        Project reopened;
        QString error;
        QVERIFY(ProjectStore::load(path, reopened, error));
        QCOMPARE(reopened.character(characterId)->motivation, QString("Protect the station"));
        QCOMPARE(reopened.character(characterId)->aliases, QString("Station keeper"));
        QCOMPARE(reopened.character(characterId)->notes, QString("character-private-needle"));
        QVERIFY(reopened.scenes[0].characters.contains(characterId));
        QVERIFY(!reopened.scenes.last().characters.contains(characterId));
        section->setCurrentIndex(0);
        select(window, window.project().scenes[1].id);
        select(window, window.project().scenes[0].id);
        QCOMPARE(writer->currentEditor()->document()->toHtml(), prose);
        QVERIFY(window.close());
        window.loadProject(Project::blank()); // Release the saved project's lock.
        MainWindow restored;
        restored.openPath(path);
        restored.show();
        QCOMPARE(restored.project().character(characterId)->name, QString("Ada"));
        restored.findChild<QTabBar *>("workspaceTabs")->setCurrentIndex(3);
        restored.findChild<QListWidget *>("characterList")->setCurrentRow(2);
        auto *restoredTabs = restored.findChild<QTabWidget *>("characterTabs");
        QCOMPARE(restoredTabs->count(), 1);
        QTimer::singleShot(0, &restored,
                           []
                           {
                               if (auto *dialog =
                                       qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                                   dialog->button(QMessageBox::Yes)->click();
                           });
        restoredTabs->currentWidget()->findChild<QPushButton *>("deleteCharacter")->click();
        QVERIFY(!restored.project().character(characterId));
        for (const auto &scene : restored.project().scenes)
            QVERIFY(!scene.characters.contains(characterId));
        QCOMPARE(restoredTabs->count(), 0);
        QVERIFY(restored.saveTo(path));
        restored.loadProject(Project::blank());
        QCOMPARE(restoredTabs->count(), 0);
        QVERIFY(restored.project().characters.isEmpty());
        QVERIFY(restored.close());
    }
    void fullscreenRestoresWindowStateAndHeaderSpace()
    {
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *action = window.findChild<QAction *>("fullScreenAction");
        QVERIFY(action);
        QCOMPARE(action->shortcut(), QKeySequence(Qt::Key_F11));
        const auto normalGeometry = window.geometry();
        QTest::keyClick(&window, Qt::Key_F11);
        QTRY_VERIFY(window.isFullScreen());
        QVERIFY(action->isChecked());
        auto *header = window.findChild<folimere::WindowHeader *>("applicationHeader");
        QVERIFY(header);
        QCOMPARE(header->property("captionReservedWidth").toInt(), 0);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-fullscreen.png");
        if (QApplication::platformName() == "windows" &&
            qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.screen()
                ->grabWindow(window.winId(), 0, 0, window.width(), 140)
                .save("sample-fullscreen-chrome.png");
        QTest::keyClick(&window, Qt::Key_Escape);
        QTRY_VERIFY(!window.isFullScreen());
        QVERIFY(!window.isMaximized());
        QCOMPARE(window.geometry(), normalGeometry);
        QVERIFY(!action->isChecked());
        window.showMaximized();
        QTRY_VERIFY(window.isMaximized());
        action->trigger();
        QTRY_VERIFY(window.isFullScreen());
        action->trigger();
        QTRY_VERIFY(!window.isFullScreen());
        QVERIFY(window.isMaximized());
        window.showNormal();
        QTRY_VERIFY(!window.isMaximized() && !window.isFullScreen());
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        if (window.windowFlags().testFlag(Qt::ExpandedClientAreaHint))
        {
            QVERIFY(header->property("captionReservedWidth").toInt() > 0);
            QCOMPARE(header->mapTo(&window, QPoint(0, 0)).y(), 0);
            QVERIFY(!window.windowHandle()->flags().testFlag(Qt::WindowTitleHint));
            // Simulate QWidget restoring the title hint during native recreation.
            window.windowHandle()->setFlag(Qt::WindowTitleHint, true);
            header->updateCaptionSpace();
            QVERIFY(!window.windowHandle()->flags().testFlag(Qt::WindowTitleHint));
            QVERIFY(window.findChild<QToolButton *>("captionClose")->isVisible());
            window.hide();
            header->updateCaptionSpace(); // Hidden DWM bounds must use the fallback.
            QVERIFY(header->property("captionReservedWidth").toInt() > 0);
            window.show();
            QTRY_VERIFY(!window.windowHandle()->flags().testFlag(Qt::WindowTitleHint));
        }
#endif
        if (QApplication::platformName() == "windows" &&
            qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.screen()
                ->grabWindow(window.winId(), 0, 0, window.width(), 140)
                .save("sample-window-chrome.png");
        QVERIFY(window.close());
    }
    void fullscreenShortcutRetainsFocusAndWorksOnEachPress()
    {
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QTRY_VERIFY(window.isActiveWindow());
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        auto *action = window.findChild<QAction *>("fullScreenAction");
        QSignalSpy toggles(action, &QAction::triggered);
        const QList<QWidget *> targets{editor, window.findChild<QLineEdit *>("projectSearch"),
                                       window.findChild<QPlainTextEdit *>("sceneSynopsis"),
                                       window.findChild<QComboBox *>("pathChoice"),
                                       window.findChild<QComboBox *>("fontFamily")};
        for (auto *target : targets)
        {
            QVERIFY(target);
            target->setFocus();
            QTRY_VERIFY(target->hasFocus());
            const auto before = toggles.count();
            QTest::keyClick(target, Qt::Key_F11);
            QCOMPARE(toggles.count(), before + 1);
            QTRY_VERIFY(window.isFullScreen());
            QTRY_VERIFY(window.isActiveWindow());
            QTRY_VERIFY(target->hasFocus());
            QKeyEvent repeated(QEvent::KeyPress, Qt::Key_F11, Qt::NoModifier, {}, true);
            QApplication::sendEvent(target, &repeated);
            QCOMPARE(toggles.count(), before + 1);
            QTest::keyClick(target, Qt::Key_F11);
            QCOMPARE(toggles.count(), before + 2);
            QTRY_VERIFY(!window.isFullScreen());
            QTRY_VERIFY(window.isActiveWindow());
            QTRY_VERIFY(target->hasFocus());
        }
        auto *pathPicker = window.findChild<QComboBox *>("pathChoice");
        pathPicker->setFocus();
        QTRY_VERIFY(pathPicker->hasFocus());
        QCoreApplication::processEvents();
        pathPicker->showPopup();
        QTRY_VERIFY(pathPicker->view()->isVisible());
        QTRY_VERIFY(QApplication::activePopupWidget());
        auto *popup = QApplication::activePopupWidget();
        QVERIFY(popup);
        QTest::keyClick(popup, Qt::Key_F11);
        QTRY_VERIFY(window.isFullScreen());
        QVERIFY(!pathPicker->view()->isVisible());
        QTest::keyClick(&window, Qt::Key_F11);
        QTRY_VERIFY(!window.isFullScreen());
        QMenu *view = nullptr;
        for (auto *menu : window.findChildren<QMenu *>())
            if (menu->actions().contains(action))
                view = menu;
        QVERIFY(view);
        view->popup(window.mapToGlobal(QPoint(100, 50)));
        QTRY_VERIFY(view->isVisible());
        QTest::keyClick(view, Qt::Key_F11);
        QTRY_VERIFY(window.isFullScreen());
        QVERIFY(!view->isVisible());
        QTest::keyClick(&window, Qt::Key_F11);
        QTRY_VERIFY(!window.isFullScreen());
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        search->setFocus();
        search->setText("Untitled scene");
        auto *completion = search->completer()->popup();
        QTRY_VERIFY(completion->isVisible());
        QTest::keyClick(completion, Qt::Key_F11);
        QTRY_VERIFY(window.isFullScreen());
        QVERIFY(!completion->isVisible());
        QTest::keyClick(&window, Qt::Key_F11);
        QTRY_VERIFY(!window.isFullScreen());
        search->clear();
        QDialog modal(&window);
        modal.setModal(true);
        modal.show();
        QTRY_COMPARE(QApplication::activeModalWidget(), &modal);
        const auto beforeModal = toggles.count();
        QTest::keyClick(&modal, Qt::Key_F11);
        QCOMPARE(toggles.count(), beforeModal);
        QVERIFY(!window.isFullScreen());
        modal.close();
        QVERIFY(window.close());
    }
    void titlebarControlsStayOutsideQtCaptionSlots()
    {
        folimere::MainWindow window;
        window.show();
        QCoreApplication::processEvents();
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        QCOMPARE(window.windowFlags().testFlag(Qt::ExpandedClientAreaHint),
                 folimere::WindowHeader::supportsExpandedTitleBar());
        if (!folimere::WindowHeader::supportsExpandedTitleBar())
            return;
        auto *header = window.findChild<folimere::WindowHeader *>("applicationHeader");
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        QVERIFY(header);
        QVERIFY(search);
        for (const QSize size : {QSize(960, 650), QSize(1440, 1000)})
        {
            window.resize(size);
            QCoreApplication::processEvents();
            auto *minimize = window.findChild<QToolButton *>("captionMinimize");
            QVERIFY(minimize);
            const int searchRight = search->mapTo(&window, QPoint(search->width(), 0)).x();
            QVERIFY2(searchRight < minimize->mapTo(&window, QPoint()).x(),
                     "Project search overlaps caption controls");
            QVERIFY(search->width() >= search->minimumWidth());
            for (const auto *name : {"captionMinimize", "captionMaximize", "captionClose"})
            {
                auto *button = window.findChild<QToolButton *>(name);
                QVERIFY(button);
                QCOMPARE(button->mapTo(header, QPoint()).y(), 0);
                QCOMPARE(button->height(), header->height());
            }
            auto *close = window.findChild<QToolButton *>("captionClose");
            QCOMPARE(close->mapTo(header, QPoint(close->width(), 0)).x(), header->width());
        }
        const int clearance = header->property("captionReservedWidth").toInt();
        window.hide();
        header->updateCaptionSpace();
        QCOMPARE(header->property("captionReservedWidth").toInt(), clearance);
        window.show();
        window.setWindowTitle("Updated project title");
        QTRY_COMPARE(window.windowTitle(), QString("Updated project title"));
        QVERIFY(!window.windowHandle()->flags().testFlag(Qt::WindowTitleHint));
        QVERIFY(window.windowHandle()->flags().testFlag(Qt::CustomizeWindowHint));
#endif
        QVERIFY(window.close());
    }
    void captionButtonsUseSystemCommandsAndFullscreenHasNoCaption()
    {
        if (!folimere::WindowHeader::supportsExpandedTitleBar())
            QSKIP("Windows audited-runtime caption integration");
        folimere::MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *maximize = window.findChild<QToolButton *>("captionMaximize");
        auto *minimize = window.findChild<QToolButton *>("captionMinimize");
        QVERIFY(maximize);
        QVERIFY(minimize);
        QCOMPARE(maximize->accessibleName(), QString("Maximize"));
#if defined(Q_OS_WIN)
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        const QPoint center = maximize->mapTo(&window, maximize->rect().center());
        POINT nativeCenter{qRound(center.x() * window.devicePixelRatioF()),
                           qRound(center.y() * window.devicePixelRatioF())};
        ClientToScreen(hwnd, &nativeCenter);
        const LPARAM nativePosition = MAKELPARAM(nativeCenter.x, nativeCenter.y);
        QCOMPARE(SendMessageW(hwnd, WM_NCHITTEST, 0, nativePosition), LRESULT(HTMAXBUTTON));
        SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTMAXBUTTON, nativePosition);
        SendMessageW(hwnd, WM_NCLBUTTONUP, HTMAXBUTTON, nativePosition);
#endif
        QTRY_VERIFY(window.isMaximized());
        QCOMPARE(maximize->accessibleName(), QString("Restore Down"));
        QCOMPARE(maximize->text(), QString(QChar(0xE923)));
        maximize->click();
        QTRY_VERIFY(!window.isMaximized());
        QCOMPARE(maximize->text(), QString(QChar(0xE922)));
        minimize->click();
        QTRY_VERIFY(window.isMinimized());
#if defined(Q_OS_WIN)
        PostMessageW(reinterpret_cast<HWND>(window.winId()), WM_SYSCOMMAND, SC_RESTORE, 0);
        QTRY_VERIFY(!window.isMinimized());
        auto *fullscreen = window.findChild<QAction *>("fullScreenAction");
        for (int cycle = 0; cycle < 3; ++cycle)
        {
            QVERIFY(captionHelperCount(window.winId()) > 0);
            fullscreen->trigger();
            QTRY_VERIFY(window.isFullScreen());
            QTest::qWait(250); // Includes the Qt helper's delayed show/paint interval.
            const auto style = GetWindowLongPtrW(reinterpret_cast<HWND>(window.winId()), GWL_STYLE);
            QVERIFY(!(style & WS_CAPTION));
            QCOMPARE(captionHelperCount(window.winId()), 0);
            QVERIFY(!maximize->isVisible());
            QVERIFY(!window.windowHandle()->flags().testFlag(Qt::WindowTitleHint));
            fullscreen->trigger();
            QTRY_VERIFY(!window.isFullScreen());
            QTRY_VERIFY(maximize->isVisible());
        }
#endif
        QVERIFY(window.close());
    }
    void titlebarPolishKeepsShortcutSeparateFromQuery()
    {
        folimere::MainWindow window;
        window.show();
        QCoreApplication::processEvents();
        auto *header = window.findChild<folimere::WindowHeader *>("applicationHeader");
        auto *search = window.findChild<QLineEdit *>("projectSearch");
        auto *hint = window.findChild<QLabel *>("searchShortcut");
        QVERIFY(header->testAttribute(Qt::WA_StyledBackground));
        QVERIFY(!window.findChild<QLabel *>("brand"));
        QCOMPARE(search->placeholderText(), QString("Search project…"));
        QVERIFY(hint);
        QCOMPARE(hint->text(), QString("Ctrl+K"));
        search->setText("a long project search query");
        QTRY_VERIFY(hint->isVisible());
        QVERIFY(hint->geometry().right() < search->width());
        QVERIFY(hint->geometry().left() > search->width() / 2);
        QVERIFY(search->textMargins().right() >= hint->width());
        QVERIFY(window.close());
    }
    void formattingToolbarAndStableStatusHeight()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.show();
        QCoreApplication::processEvents();
        auto *toolbar = window.findChild<QWidget *>("formattingToolbar");
        QVERIFY(toolbar);
        auto *bold = window.findChild<QAction *>("formatBold");
        auto *italic = window.findChild<QAction *>("formatItalic");
        QVERIFY(bold && italic);
        QVERIFY(bold->isCheckable());
        QVERIFY(italic->isCheckable());
        const int height = window.statusBar()->height();
        QVERIFY(window.statusBar()->isSizeGripEnabled());
        QVERIFY(window.findChild<QWidget *>("statusResizeGrip"));
        auto *body = window.findChild<QAction *>("paragraphBody");
        auto *heading1 = window.findChild<QAction *>("paragraphHeading1");
        auto *heading2 = window.findChild<QAction *>("paragraphHeading2");
        QVERIFY(body && heading1 && heading2);
        QVERIFY(body->isCheckable() && heading1->isCheckable() && heading2->isCheckable());
        QCOMPARE(body->actionGroup(), heading1->actionGroup());
        QVERIFY(body->actionGroup()->isExclusive());
        auto *label = window.findChild<QLabel *>("saveStatus");
        QVERIFY(!label->wordWrap());
        label->setText(QString(1000, 'x'));
        QTRY_COMPARE(window.statusBar()->height(), height);
        QVERIFY(height <= window.statusBar()->fontMetrics().height() + 20);
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        bold->trigger();
        QTest::keyClicks(editor, "Formatted text");
        editor->selectAll();
        QVERIFY(bold->isChecked());
        QVERIFY(editor->fontWeight() >= QFont::Bold);
        italic->trigger();
        QVERIFY(italic->isChecked());
        QVERIFY(editor->fontItalic());
        auto *tabs = window.findChild<QTabBar *>("workspaceTabs");
        tabs->setCurrentIndex(1);
        QVERIFY(!bold->isEnabled());
        QTRY_COMPARE(window.statusBar()->height(), height);
        QVERIFY(window.saveTo(dir.filePath("toolbar.folimere")));
        QVERIFY(window.close());
    }
    void compactLayoutCollapseAndNotesShareContent()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.loadProject(folimere::Project::sample());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *navigation = window.findChild<QWidget *>("manuscriptNavigation");
        auto *modes = window.findChild<QTabBar *>("workspaceTabs");
        auto *path = window.findChild<QComboBox *>("pathChoice");
        QVERIFY(navigation->isAncestorOf(modes));
        QVERIFY(navigation->isAncestorOf(path));
        QVERIFY(!window.findChild<QPushButton *>("splitView"));
        auto *toolbar = window.findChild<QWidget *>("formattingToolbar");
        auto *top = window.findChild<QToolBar *>("formattingTopRow");
        auto *bottom = window.findChild<QToolBar *>("formattingBottomRow");
        QVERIFY(top->isVisible() && bottom->isVisible());
        QVERIFY(top->height() > 20 && bottom->height() > 20);
        QVERIFY(bottom->y() > top->y());
        QVERIFY(toolbar->height() < 110);
        auto *bold = window.findChild<QAction *>("formatBold");
        QVERIFY(!bold->icon().isNull());
        QVERIFY(!bold->icon().pixmap(20, 20).isNull());
        auto *inspector = window.findChild<QWidget *>("sceneInspector");
        auto *collapse = window.findChild<QPushButton *>("collapseInspector");
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        const int originalWidth = editor->width();
        collapse->click();
        QTRY_VERIFY(inspector->isHidden());
        QVERIFY(collapse->isVisible());
        QVERIFY(editor->width() > originalWidth);
        QCOMPARE(collapse->accessibleName(), QString("Expand inspector"));
        collapse->click();
        QTRY_COMPARE(window.findChild<QWidget *>("inspectorShell")->maximumWidth(), QWIDGETSIZE_MAX);
        QVERIFY(inspector->isVisible());
        auto *tabs = window.findChild<QTabBar *>("inspectorTabs");
        tabs->setCurrentIndex(1);
        auto *notes = window.findChild<QPlainTextEdit *>("sceneNotes");
        QVERIFY(notes->isVisible());
        notes->setPlainText("Private notes from the focused tab.");
        tabs->setCurrentIndex(0);
        QVERIFY(notes->isVisible());
        window.resize(960, 650);
        QTRY_VERIFY(toolbar->width() <= window.findChild<QWidget *>("editorColumn")->width());
        auto *overflow = window.findChild<QToolButton *>("formattingOverflow");
        QVERIFY(overflow && overflow->isVisible());
        QVERIFY(overflow->menu()->actions().contains(window.findChild<QAction *>("formatClear")));
        QVERIFY(overflow->menu()->actions().contains(window.findChild<QAction *>("formatUndo")));
        auto *title = window.findChild<QLineEdit *>("sceneTitle");
        QVERIFY(title->mapTo(inspector, QPoint(title->width(), 0)).x() <= inspector->width());
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-compact-narrow.png");
        QVERIFY(window.saveTo(dir.filePath("compact.folimere")));
        QVERIFY(window.close());
    }
    void formattingRoundTripsAndClearsInOneUndoStep()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto file = dir.filePath("formatting.folimere");
        QString expectedFamily;
        {
            folimere::MainWindow window;
            window.show();
            auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
            editor->setPlainText("First paragraph\nSecond paragraph");
            editor->selectAll();
            window.findChild<QFontComboBox *>("fontFamily")->setCurrentFont(QFont("Arial"));
            expectedFamily = window.findChild<QFontComboBox *>("fontFamily")->currentFont().family();
            window.findChild<QSpinBox *>("fontSize")->setValue(18);
            const auto run = [&](const char *name)
            {
                auto *action = window.findChild<QAction *>(name);
                QVERIFY2(action, name);
                action->trigger();
            };
            run("formatBold");
            run("formatUnderline");
            run("formatStrike");
            run("textColorRed");
            run("highlightYellow");
            run("formatAlignCenter");
            run("lineSpacing150");
            run("formatNumbers");
            auto first = editor->document()->begin();
            QVERIFY(first.textList());
            QCOMPARE(first.textList(), first.next().textList());
            run("formatIndent");
            QCOMPARE(first.textList()->format().indent(), 2);
            QCOMPARE(first.textList(), first.next().textList());
            run("formatUndo");
            QCOMPARE(first.textList()->format().indent(), 1);
            QVERIFY(window.saveTo(file));
            editor->selectAll();
            run("formatClear");
            QVERIFY(!editor->document()->begin().textList());
            QVERIFY(!editor->textCursor().charFormat().fontUnderline());
            run("formatUndo");
            QVERIFY(editor->document()->begin().textList());
            QVERIFY(editor->textCursor().charFormat().fontUnderline());
            QVERIFY(window.saveTo(file));
            QVERIFY(window.close());
        }
        folimere::MainWindow reopened;
        reopened.openPath(file);
        auto *restored = reopened.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        QTextCursor cursor(restored->document());
        cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        const auto format = cursor.charFormat();
        QCOMPARE(format.font().family(), expectedFamily);
        QCOMPARE(format.fontPointSize(), qreal(18));
        QCOMPARE(format.fontWeight(), int(QFont::Bold));
        QVERIFY(format.fontUnderline() && format.fontStrikeOut());
        QCOMPARE(format.foreground().color(), QColor("#C44545"));
        QCOMPARE(format.background().color(), QColor("#F2DA70"));
        QVERIFY(cursor.blockFormat().alignment().testFlag(Qt::AlignHCenter));
        QCOMPARE(cursor.blockFormat().lineHeight(), qreal(150));
        QCOMPARE(cursor.currentList()->format().style(), QTextListFormat::ListDecimal);
        QCOMPARE(restored->toPlainText(), QString("First paragraph\nSecond paragraph"));
        QVERIFY(reopened.close());
    }
    void documentTabDockingMovesUnsavedViewsWithoutChangingStoryOrder()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.loadProject(folimere::Project::sample());
        window.show();
        auto *left = window.findChild<folimere::WriterPane *>("leftWriter");
        auto *right = window.findChild<folimere::WriterPane *>("rightWriter");
        const auto id = window.project().scenes[1].id;
        select(window, id);
        auto *editor = left->currentEditor();
        auto *page = left->currentWidget();
        auto *document = editor->document();
        editor->moveCursor(QTextCursor::End);
        QTest::keyClicks(editor, " Unsaved docking text.");
        const auto html = document->toHtml();
        const auto position = editor->textCursor().position();
        const auto route = window.project().paths[0];
        QTRY_VERIFY(dropTab(left, left->currentIndex(), left, QPoint(left->width() - 5, left->height() / 2)));
        QTRY_VERIFY(right->isVisible());
        QCOMPARE(left->count(), 1);
        QCOMPARE(right->currentWidget(), page);
        QCOMPARE(right->currentEditor(), editor);
        QCOMPARE(editor->textCursor().position(), position);
        QCOMPARE(document->toHtml(), html);
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-docked-horizontal.png");
        QVERIFY(dropTab(right, 0, left, QPoint(5, left->height() / 2)));
        QTRY_VERIFY(right->isVisible());
        QCOMPARE(left->count(), 1);
        QCOMPARE(right->count(), 1);
        QCOMPARE(right->currentEditor(), editor);
        QCOMPARE(window.findChild<QSplitter *>("writingSplit")->indexOf(right), 0);
        editor->undo();
        QVERIFY(!editor->toPlainText().endsWith("Unsaved docking text."));
        editor->redo();
        QCOMPARE(document->toHtml(), html);
        QCOMPARE(window.project().paths[0].scenes.size(), route.scenes.size());
        for (int index = 0; index < route.scenes.size(); ++index)
            QCOMPARE(window.project().paths[0].scenes[index].scene, route.scenes[index].scene);
        // Drop through the real QTextEdit viewport, which must not insert MIME text.
        auto *viewport = left->currentEditor()->viewport();
        QVERIFY(dropTab(right, right->currentIndex(), viewport, viewport->rect().center()));
        QTRY_VERIFY(right->isHidden());
        QCOMPARE(left->currentEditor(), editor);
        QCOMPARE(document->toHtml(), html);
        window.findChild<QAction *>("formatBold")->trigger();
        QVERIFY(editor->fontWeight() >= QFont::Bold);
        QVERIFY(window.saveTo(dir.filePath("docked.folimere")));
        folimere::Project loaded;
        QString error;
        QVERIFY(folimere::ProjectStore::load(dir.filePath("docked.folimere"), loaded, error));
        QVERIFY(loaded.scene(id)->html.contains("Unsaved docking text."));
        QVERIFY(window.close());
    }
    void soleTabDocksOnAllEdgesWithoutSavingAndSharesItsUndoHistory()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.show();
        auto *left = window.findChild<folimere::WriterPane *>("leftWriter");
        auto *right = window.findChild<folimere::WriterPane *>("rightWriter");
        auto *split = window.findChild<QSplitter *>("writingSplit");
        auto *document = left->currentEditor()->document();
        left->currentEditor()->insertPlainText("Shared original.");
        const auto file = dir.filePath("clean.folimere");
        QVERIFY(window.saveTo(file));
        const auto html = document->toHtml();
        const auto digest = folimere::ProjectStore::digest(file);
        for (int edge = 0; edge < 4; ++edge)
        {
            QPoint point;
            if (edge == 0)
                point = QPoint(5, left->height() / 2);
            if (edge == 1)
                point = QPoint(left->width() - 5, left->height() / 2);
            if (edge == 2)
                point = QPoint(left->width() / 2, left->tabBar()->height() + 8);
            if (edge == 3)
                point = QPoint(left->width() / 2, left->height() - 5);
            QVERIFY(dropTab(left, 0, left, point));
            QTRY_VERIFY(right->isVisible());
            QCOMPARE(left->currentEditor()->document(), right->currentEditor()->document());
            QCOMPARE(document->toHtml(), html);
            QCOMPARE(split->orientation(), edge < 2 ? Qt::Horizontal : Qt::Vertical);
            QCOMPARE(split->indexOf(right), edge == 0 || edge == 2 ? 0 : 1);
            if (edge == 2 && qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
                window.grab().save("sample-docked-vertical.png");
            right->tabCloseRequested(0);
            QTRY_VERIFY(right->isHidden());
            QCOMPARE(left->currentEditor()->document(), document);
        }
        QSignalSpy unexpectedEdit(document, &QTextDocument::contentsChanged);
        QVERIFY(!unexpectedEdit.wait(1700));
        QCOMPARE(folimere::ProjectStore::digest(file), digest);
        QVERIFY(!QFileInfo::exists(file + ".bak"));
        QVERIFY(dropTab(left, 0, left, QPoint(left->width() - 5, left->height() / 2)));
        right->currentEditor()->moveCursor(QTextCursor::End);
        right->currentEditor()->insertPlainText(" Shared edit.");
        QVERIFY(left->currentEditor()->toPlainText().endsWith("Shared edit."));
        left->currentEditor()->undo();
        QCOMPARE(document->toHtml(), html);
        // Reuniting two views of one scene must not create duplicate tabs.
        auto *survivor = right->currentEditor();
        QVERIFY(dropTab(left, 0, right, right->rect().center()));
        QTRY_COMPARE(left->count(), 1);
        QCOMPARE(left->currentEditor(), survivor);
        QVERIFY(right->isHidden());
        QVERIFY(window.saveTo(file));
        QVERIFY(window.close());
    }
    void canceledForeignAndStaleTabDropsDoNotAlterWriting()
    {
        folimere::MainWindow window, foreign;
        window.show();
        auto *left = window.findChild<folimere::WriterPane *>("leftWriter");
        auto *right = window.findChild<folimere::WriterPane *>("rightWriter");
        const auto html = left->currentEditor()->document()->toHtml();
        const QPoint point(left->width() - 5, left->height() / 2);
        std::unique_ptr<QMimeData> data(left->mimeDataForTab(0));
        QDragEnterEvent enter(point, Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(left, &enter);
        QVERIFY(enter.isAccepted());
        QVERIFY(left->findChild<QLabel *>("documentDropIndicator")->isVisible());
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-dock-preview.png");
        QDragLeaveEvent leave;
        QApplication::sendEvent(left, &leave);
        QVERIFY(!left->findChild<QLabel *>("documentDropIndicator")->isVisible());
        QVERIFY(right->isHidden());
        QCOMPARE(left->count(), 1);
        auto *other = foreign.findChild<folimere::WriterPane *>("leftWriter");
        QVERIFY(!dropTab(other, 0, left, point));
        QMimeData spoof;
        spoof.setData("application/x-folimere-document-tab", window.project().scenes[0].id.toRfc4122());
        QDragEnterEvent forged(point, Qt::MoveAction, &spoof, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(left, &forged);
        QVERIFY(!forged.isAccepted());
        QCOMPARE(left->currentEditor()->document()->toHtml(), html);
        left->tabCloseRequested(0);
        QDragEnterEvent stale(point, Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(left, &stale);
        QVERIFY(!stale.isAccepted());
        QCOMPARE(window.project().scenes.size(), 1);
        QVERIFY(window.close());
        QVERIFY(foreign.close());
    }
    void titlebarDoubleClickAndWholeChapterRowToggle()
    {
        folimere::MainWindow window;
        window.loadProject(folimere::Project::sample());
        window.show();
        QTRY_VERIFY(window.findChild<QWidget *>("titleMenuSeparator"));
#if defined(Q_OS_WIN)
        if (folimere::WindowHeader::supportsExpandedTitleBar())
        {
            const auto hwnd = reinterpret_cast<HWND>(window.winId());
            auto *title = window.findChild<QLabel *>("projectName");
            for (int click = 0; click < 2; ++click)
            {
                const QPoint local = title->mapTo(&window, title->rect().center());
                POINT native{qRound(local.x() * window.devicePixelRatioF()),
                             qRound(local.y() * window.devicePixelRatioF())};
                ClientToScreen(hwnd, &native);
                const auto point = MAKELPARAM(native.x, native.y);
                QCOMPARE(SendMessageW(hwnd, WM_NCHITTEST, 0, point), LRESULT(HTCAPTION));
                SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, HTCAPTION, point);
                QTRY_COMPARE(window.isMaximized(), click == 0);
            }
        }
#endif
        auto *tree = window.findChild<QTreeWidget *>("sceneTree");
        auto *chapter = tree->topLevelItem(0);
        QVERIFY(chapter->isExpanded());
        const auto row = tree->visualItemRect(chapter);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, row.center());
        QVERIFY(!chapter->isExpanded());
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, row.center());
        QVERIFY(chapter->isExpanded());
        QVERIFY(window.close());
    }
    void colorPalettesApplySwatchesAndTintOnlyTheirIconIndicators()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        folimere::MainWindow window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        editor->setPlainText("Palette sample");
        editor->selectAll();
        auto *text = window.findChild<QAction *>("formatColor");
        auto *highlight = window.findChild<QAction *>("formatHighlight");
        auto *textGrid = window.findChild<QWidget *>("textColorPalette");
        auto *highlightGrid = window.findChild<QWidget *>("highlightPalette");
        QVERIFY(textGrid->findChildren<QToolButton *>().size() >= 50);
        QVERIFY(highlightGrid->findChildren<QToolButton *>().size() >= 50);
        for (auto *button : textGrid->findChildren<QToolButton *>())
        {
            QVERIFY(button->text().isEmpty());
            QVERIFY(!button->accessibleName().isEmpty());
        }
        window.findChild<QAction *>("textColorRed")->trigger();
        QCOMPARE(editor->textCursor().charFormat().foreground().color(), QColor("#C44545"));
        auto textImage = text->icon().pixmap(20, 20).toImage().scaled(20, 20);
        QCOMPARE(textImage.pixelColor(10, 15), QColor("#C44545"));
        text->menu()->popup(window.mapToGlobal(QPoint(300, 130)));
        auto *red = window.findChild<QToolButton *>("textColorSwatchRed");
        auto *blue = window.findChild<QToolButton *>("textColorSwatchBlue");
        QTRY_VERIFY(red->hasFocus());
        QTest::keyClick(red, Qt::Key_Right);
        QTRY_VERIFY(blue->hasFocus());
        QTest::keyClick(blue, Qt::Key_Return);
        QVERIFY(!text->menu()->isVisible());
        QCOMPARE(editor->textCursor().charFormat().foreground().color(), QColor("#3973B9"));
        editor->moveCursor(QTextCursor::End);
        editor->setFocus();
        QTest::keyClicks(editor, " blue");
        text->menu()->popup(window.mapToGlobal(QPoint(300, 130)));
        QTRY_VERIFY(blue->hasFocus());
        QTest::mouseClick(red, Qt::LeftButton);
        QTRY_VERIFY(!text->menu()->isVisible());
        QTest::keyClicks(editor, " red");
        QCOMPARE(editor->textCursor().charFormat().foreground().color(), QColor("#C44545"));
        text->menu()->popup(window.mapToGlobal(QPoint(300, 130)));
        QTRY_VERIFY(red->hasFocus());
        QTest::mouseClick(blue, Qt::LeftButton);
        QTRY_VERIFY(!text->menu()->isVisible());
        QTest::keyClicks(editor, " blue again");
        QCOMPARE(editor->textCursor().charFormat().foreground().color(), QColor("#3973B9"));
        auto *colorButton = window.findChild<QToolBar *>("formattingBottomRow")->widgetForAction(text);
        QVERIFY(colorButton);
        QTimer::singleShot(100, red, [red] { QTest::mouseClick(red, Qt::LeftButton); });
        QTest::mouseClick(colorButton, Qt::LeftButton);
        QTRY_VERIFY(editor->hasFocus());
        QTest::keyClicks(editor, " new red");
        auto inserted = editor->textCursor();
        inserted.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor, 7);
        QCOMPARE(inserted.selectedText(), QString("new red"));
        QCOMPARE(inserted.charFormat().foreground().color(), QColor("#C44545"));
        window.findChild<QAction *>("textColorBlue")->trigger();
        window.findChild<QAction *>("highlightPurple")->trigger();
        auto tip = highlight->icon().pixmap(20, 20).toImage().scaled(20, 20);
        QCOMPARE(tip.pixelColor(8, 13), QColor("#9873BD"));
        QCOMPARE(highlight->data().value<QColor>(), QColor("#9873BD"));
        const auto html = editor->document()->toHtml();
        folimere::ThemeManager::instance().setPreferences(folimere::ColorTheme::Forest,
                                                          folimere::Appearance::Dark);
        QCOMPARE(editor->document()->toHtml(), html);
        textImage = text->icon().pixmap(20, 20).toImage().scaled(20, 20);
        QCOMPARE(textImage.pixelColor(10, 15), QColor("#3973B9"));
        tip = highlight->icon().pixmap(20, 20).toImage().scaled(20, 20);
        QCOMPARE(tip.pixelColor(8, 13), QColor("#9873BD"));
        window.findChild<QAction *>("highlightNone")->trigger();
        QCOMPARE(highlight->data().value<QColor>().alpha(), 0);
        QVERIFY(window.findChild<QAction *>("textColorMoreOptions"));
        QVERIFY(window.findChild<QAction *>("highlightMoreOptions"));
        editor->selectAll();
        window.findChild<QAction *>("textColorDefault")->trigger();
        QCOMPARE(editor->textCursor().charFormat().foreground().style(), Qt::NoBrush);
        const auto defaultHtml = editor->document()->toHtml();
        folimere::ThemeManager::instance().setPreferences(folimere::ColorTheme::Olive,
                                                          folimere::Appearance::Light);
        QCOMPARE(editor->document()->toHtml(), defaultHtml);
        QVERIFY(!text->data().value<QColor>().isValid());
        textImage = text->icon().pixmap(20, 20).toImage().scaled(20, 20);
        QCOMPARE(textImage.pixelColor(10, 15), folimere::ThemeManager::instance().colors().text);
        QVERIFY(window.saveTo(dir.filePath("palette.folimere")));
        folimere::Project reopened;
        QString error;
        QVERIFY(folimere::ProjectStore::load(dir.filePath("palette.folimere"), reopened, error));
        QTextDocument restored;
        restored.setHtml(reopened.scenes.first().html);
        QTextCursor restoredCursor(&restored);
        restoredCursor.select(QTextCursor::Document);
        QCOMPARE(restoredCursor.charFormat().foreground().style(), Qt::NoBrush);
        QVERIFY(window.close());
    }
    void externalChangeKeepsUnsavedWritingAvailable()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto original = dir.filePath("original.folimere"), copy = dir.filePath("copy.folimere");
        folimere::MainWindow window;
        window.show();
        QVERIFY(window.saveTo(original));
        auto external = window.project();
        external.title = "External version";
        QString error;
        QVERIFY(folimere::ProjectStore::save(original, external, folimere::ProjectStore::digest(original),
                                             error));
        auto *editor = window.findChild<folimere::WriterPane *>("leftWriter")->currentEditor();
        QTest::keyClicks(editor, "Keep this unsaved writing.");
        QVERIFY(!window.saveTo(original));
        QVERIFY(editor->toPlainText().contains("Keep this unsaved writing."));
        QVERIFY(window.saveTo(copy));
        folimere::Project loaded;
        QVERIFY(folimere::ProjectStore::load(original, loaded, error));
        QCOMPARE(loaded.title, QString("External version"));
        QVERIFY(folimere::ProjectStore::load(copy, loaded, error));
        QVERIFY(loaded.scenes.first().html.contains("Keep this unsaved writing."));
        QVERIFY(window.close());
    }
    void selectedPathExportExcludesPrivateMaterial()
    {
        auto project = folimere::Project::sample();
        project.scenes[1].notes = "SECRET_EDITOR_NOTE";
        project.scenes[1].synopsis = "SECRET_SYNOPSIS";
        const auto main = folimere::renderManuscript(project, project.paths[0].id, false);
        const auto alternate = folimere::renderManuscript(project, project.paths[1].id, true);
        QVERIFY(main.contains("Winter Halt"));
        QVERIFY(!main.contains("The riverside inn"));
        QVERIFY(alternate.contains("The riverside inn"));
        QVERIFY(!alternate.contains("Winter Halt"));
        QVERIFY(!main.contains("SECRET_"));
        QVERIFY(!alternate.contains("SECRET_"));
        QVERIFY(alternate.startsWith("# The Last Train North"));
        QVERIFY(main.indexOf("An unopened envelope") < main.indexOf("A familiar stranger"));
    }
    void sharedEditingAutosaveAndReopen()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("project.folimere");
        const auto sample = folimere::Project::sample();
        const auto sceneId = sample.scenes[1].id;
        {
            folimere::MainWindow window;
            window.loadProject(sample);
            window.show();
            select(window, sceneId);
            auto *title = window.findChild<QLineEdit *>("sceneTitle");
            QCOMPARE(title->text(), QString("An unopened envelope"));
            auto *left = window.findChild<folimere::WriterPane *>("leftWriter");
            auto *editor = left->currentEditor();
            QVERIFY(editor);
            editor->moveCursor(QTextCursor::End);
            QTest::keyClicks(editor, " A new beginning.");
            editor->undo();
            editor->redo();
            title->setFocus();
            title->selectAll();
            QTest::keyClicks(title, "Revised scene");
            auto *notes = window.findChild<QPlainTextEdit *>("sceneNotes");
            notes->setPlainText("Private editorial note.");
            QVERIFY(window.saveTo(path));
            window.findChild<QAction *>("toggleSplitEditor")->trigger();
            auto *right = window.findChild<folimere::WriterPane *>("rightWriter");
            QVERIFY(right->isVisible());
            QVERIFY(right->currentEditor());
            QCOMPARE(right->currentEditor()->document(), editor->document());
            right->currentEditor()->moveCursor(QTextCursor::End);
            QTest::keyClicks(right->currentEditor(), " Shared edit.");
            QVERIFY(editor->toPlainText().endsWith(" Shared edit."));
            QTRY_VERIFY_WITH_TIMEOUT((
                                         [&]
                                         {
                                             folimere::Project loaded;
                                             QString error;
                                             return folimere::ProjectStore::load(path, loaded, error) &&
                                                    loaded.scene(sceneId)->html.contains("Shared edit.");
                                         })(),
                                     5000);
            auto *choice = window.findChild<QComboBox *>("pathChoice");
            choice->setCurrentIndex(1);
            QCOMPARE(title->text(), QString("Revised scene"));
            auto *tabs = window.findChild<QTabBar *>("workspaceTabs");
            tabs->setCurrentIndex(1);
            QVERIFY(window.findChild<QTreeWidget *>("outline")->topLevelItemCount() > 0);
            tabs->setCurrentIndex(2);
            QVERIFY(window.saveTo(path));
            tabs->setCurrentIndex(0);
            window.findChild<QAction *>("toggleSplitEditor")->trigger();
            QTRY_COMPARE(left->currentEditor()->document()->textWidth(),
                         qreal(left->currentEditor()->viewport()->width()));
            if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
                window.grab().save("workspace-write.png");
            tabs->setCurrentIndex(1);
            QCoreApplication::processEvents();
            if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
                window.grab().save("workspace-outline.png");
            tabs->setCurrentIndex(2);
            QCoreApplication::processEvents();
            if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
                window.grab().save("workspace-paths.png");
            QVERIFY(window.close());
        }
        folimere::MainWindow reopened;
        reopened.openPath(path);
        select(reopened, sceneId);
        QCOMPARE(reopened.findChild<QLineEdit *>("sceneTitle")->text(), QString("Revised scene"));
        QCOMPARE(reopened.findChild<QPlainTextEdit *>("sceneNotes")->toPlainText(),
                 QString("Private editorial note."));
        QVERIFY(reopened.findChild<folimere::WriterPane *>("leftWriter")
                    ->currentEditor()
                    ->toPlainText()
                    .endsWith(" Shared edit."));
        QVERIFY(reopened.close());
    }
    void legacyMigratesSeparately()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto original = dir.filePath("legacy.folimere"), target = dir.filePath("project.folimere");
        folimere::Scene scene;
        scene.html = "<p>Original manuscript</p>";
        QString error;
        QVERIFY(folimere::SceneStore::save(original, scene, error));
        const auto before = folimere::ProjectStore::digest(original);
        folimere::MainWindow window;
        window.openPath(original);
        QVERIFY(!window.saveTo(original));
        QVERIFY(window.saveTo(target));
        QCOMPARE(folimere::ProjectStore::digest(original), before);
        folimere::Project loaded;
        bool legacy = true;
        QVERIFY(folimere::ProjectStore::load(target, loaded, error, &legacy));
        QVERIFY(!legacy);
        QCOMPARE(loaded.scenes.first().id, scene.id);
        QVERIFY(window.close());
    }
    void closingTabDoesNotDeleteScene()
    {
        folimere::MainWindow window;
        window.loadProject(folimere::Project::sample());
        window.show();
        auto *pane = window.findChild<folimere::WriterPane *>("leftWriter");
        const int count = window.project().scenes.size();
        pane->tabCloseRequested(0);
        QCOMPARE(pane->count(), 0);
        QCOMPARE(window.project().scenes.size(), count);
        auto *tree = window.findChild<QTreeWidget *>("sceneTree");
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier,
                          tree->visualItemRect(tree->currentItem()).center());
        QCOMPARE(pane->count(), 1);
        select(window, window.project().scenes[1].id);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-write.png");
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        select(window, window.project().scenes[2].id);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-split.png");
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        auto *tabs = window.findChild<QTabBar *>("workspaceTabs");
        tabs->setCurrentIndex(1);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-outline.png");
        tabs->setCurrentIndex(2);
        QCoreApplication::processEvents();
        if (qEnvironmentVariableIsSet("FOLIMERE_TEST_SCREENSHOTS"))
            window.grab().save("sample-paths.png");
        QVERIFY(window.close());
    }
};
QTEST_MAIN(EditorTests)
#include "editor_tests.moc"
