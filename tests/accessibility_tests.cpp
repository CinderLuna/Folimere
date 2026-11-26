#include "application/ProjectLibrary.h"
#include "desktop/MainWindow.h"
#include "desktop/ProjectLauncher.h"
#include "desktop/Theme.h"
#include "desktop/TutorialCoach.h"
#include "desktop/WriterPane.h"
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <cmath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QTextEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QtTest>

namespace
{
bool openScene(folimere::MainWindow &window, QUuid scene)
{
    auto *tree = window.findChild<QTreeWidget *>("sceneTree");
    for (QTreeWidgetItemIterator item(tree); *item; ++item)
        if ((*item)->data(0, Qt::UserRole).toUuid() == scene)
        {
            tree->setCurrentItem(*item);
            tree->itemActivated(*item, 0);
            return true;
        }
    return false;
}

void showCentered(QWidget &window)
{
    const QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    window.move(available.center() - window.rect().center());
    window.show();
    window.activateWindow();
}

struct AccessibilityEvent
{
    QPointer<QObject> object;
    QAccessible::Event type;
};

// A scoped public-API observer: record real widget events, never fabricate them.
class AccessibilityEvents
{
  public:
    AccessibilityEvents() : previousActive_(QAccessible::isActive())
    {
        sink_ = &events;
        previous_ = QAccessible::installUpdateHandler(record);
        QAccessible::setActive(true);
    }
    ~AccessibilityEvents()
    {
        QAccessible::installUpdateHandler(previous_);
        QAccessible::setActive(previousActive_);
        sink_ = nullptr;
    }
    bool contains(QObject *object, QAccessible::Event type) const
    {
        for (const auto &event : events)
            if (event.object == object && event.type == type)
                return true;
        return false;
    }

  private:
    static void record(QAccessibleEvent *event)
    {
        if (sink_)
            sink_->append({event->object(), event->type()});
    }
    inline static QVector<AccessibilityEvent> *sink_ = nullptr;
    QVector<AccessibilityEvent> events;
    QAccessible::UpdateHandler previous_ = nullptr;
    bool previousActive_;
};
} // namespace

class AccessibilityTests : public QObject
{
    Q_OBJECT
    QTemporaryDir settings_;

  private slots:
    void initTestCase()
    {
        QVERIFY(settings_.isValid());
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName("FolimereAccessibilityTests");
        QCoreApplication::setApplicationName("AccessibilityTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings_.path());
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
        QApplication::setQuitOnLastWindowClosed(false);
    }
    void init()
    {
        QSettings().clear();
        QSettings().setValue("recovery/directory", settings_.filePath("recovery"));
        QSettings().setValue("projects/folder", settings_.filePath("projects"));
        QSettings().setValue("proofing/dictionaryDirectory", settings_.filePath("dictionaries"));
        QSettings().setValue("proofing/temporaryDirectory", settings_.path());
        QSettings().setValue("proofing/live", false);
    }
    void cleanup()
    {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY2(QApplication::topLevelWidgets().isEmpty(), "A test leaked a top-level widget");
    }
    void launcherExposesNamedActionsAndUnavailableOpen()
    {
        folimere::ProjectLauncher launcher;
        showCentered(launcher);
        QVERIFY(QTest::qWaitForWindowExposed(&launcher));
        auto *create = launcher.findChild<QPushButton *>("launcherNew");
        QVERIFY(create);
        auto *createInterface = QAccessible::queryAccessibleInterface(create);
        QVERIFY(createInterface);
        QCOMPARE(createInterface->role(), QAccessible::Button);
        QVERIFY(createInterface->text(QAccessible::Name).contains("New project"));
        QVERIFY(!createInterface->state().disabled);
        auto *action = createInterface->actionInterface();
        QVERIFY(action);
        QVERIFY(action->actionNames().contains(QAccessibleActionInterface::pressAction()));

        auto *projects = launcher.findChild<QTreeWidget *>("launcherProjects");
        QVERIFY(projects);
        auto *tree = QAccessible::queryAccessibleInterface(projects);
        QVERIFY(tree);
        QCOMPARE(tree->role(), QAccessible::Tree);
        QCOMPARE(tree->text(QAccessible::Name), QString("Existing and recent projects"));
        auto *open = launcher.findChild<QPushButton *>("launcherOpen");
        QVERIFY(open);
        auto *openInterface = QAccessible::queryAccessibleInterface(open);
        QVERIFY(openInterface);
        QVERIFY(openInterface->state().disabled);
        auto *options = launcher.findChild<QToolButton *>("launcherManage");
        QVERIFY(options);
        QCOMPARE(QAccessible::queryAccessibleInterface(options)->text(QAccessible::Name),
                 QString("Selected project options"));
    }
    void editorProvidesTextSelectionAndRenameNotification()
    {
        folimere::MainWindow window;
        showCentered(window);
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *pane = window.findChild<folimere::WriterPane *>("leftWriter");
        QVERIFY(pane);
        auto *editor = pane->currentEditor();
        QVERIFY(editor);
        editor->setPlainText("Synthetic accessible prose.");
        auto *interface = QAccessible::queryAccessibleInterface(editor);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::EditableText);
        QVERIFY(interface->text(QAccessible::Name).startsWith("Manuscript: "));
        QVERIFY(interface->state().focusable);
        auto *text = interface->textInterface();
        QVERIFY2(text, "Manuscript must expose the text interface used by assistive technology");
        QCOMPARE(text->text(0, text->characterCount()), editor->toPlainText());
        QTextCursor cursor(editor->document());
        cursor.setPosition(10);
        cursor.setPosition(20, QTextCursor::KeepAnchor);
        editor->setTextCursor(cursor);
        QCOMPARE(text->selectionCount(), 1);
        int start = -1;
        int end = -1;
        text->selection(0, &start, &end);
        QCOMPARE(start, 10);
        QCOMPARE(end, 20);
        QCOMPARE(text->cursorPosition(), 20);

        AccessibilityEvents events;
        auto *title = window.findChild<QLineEdit *>("sceneTitle");
        QVERIFY(title);
        title->setFocus();
        QTRY_VERIFY(title->hasFocus());
        title->selectAll();
        QTest::keyClicks(title, "Renamed synthetic scene");
        QCOMPARE(interface->text(QAccessible::Name), QString("Manuscript: Renamed synthetic scene"));
        QTRY_VERIFY(events.contains(editor, QAccessible::NameChanged));
    }
    void inspectorFocusLabelsAndVisibilityFollowCommands()
    {
        folimere::MainWindow window;
        showCentered(window);
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *title = window.findChild<QLineEdit *>("sceneTitle");
        auto *synopsis = window.findChild<QPlainTextEdit *>("sceneSynopsis");
        auto *scroll = window.findChild<QScrollArea *>("sceneInspectorScroll");
        auto *tabs = window.findChild<QTabBar *>("inspectorTabs");
        QVERIFY(title && synopsis && scroll && tabs);
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        window.findChild<QAction *>("focusInspector")->trigger();
        QTRY_VERIFY(title->hasFocus());
        QCOMPARE(scroll->verticalScrollBar()->value(), 0);
        auto *interface = QAccessible::queryAccessibleInterface(title);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::EditableText);
        QCOMPARE(interface->text(QAccessible::Name), QString("Scene title"));
        QVERIFY(interface->state().focused);
        QVERIFY(!interface->state().invisible);
        const auto relations = interface->relations(QAccessible::Label);
        bool labelled = false;
        for (const auto &relation : relations)
            labelled |= relation.first && relation.first->text(QAccessible::Name).contains("Title");
        QVERIFY2(labelled, "Scene title must expose its visible label relationship");
        auto *synopsisInterface = QAccessible::queryAccessibleInterface(synopsis);
        QVERIFY(synopsisInterface);
        QVERIFY(!synopsisInterface->relations(QAccessible::Label).isEmpty());
        auto *tabInterface = QAccessible::queryAccessibleInterface(tabs);
        QVERIFY(tabInterface);
        QCOMPARE(tabInterface->role(), QAccessible::PageTabList);
        QCOMPARE(tabInterface->text(QAccessible::Name), tabs->tabText(tabs->currentIndex()));
        QStringList sections;
        for (int index = 0; index < tabInterface->childCount(); ++index)
            if (auto *tab = tabInterface->child(index); tab && tab->role() == QAccessible::PageTab)
                sections.append(tab->text(QAccessible::Name));
        QVERIFY(sections.contains("Scene"));
        QVERIFY(sections.contains("Notes"));
        QVERIFY(sections.contains("Proofing"));
    }
    void documentTabsExposeSelectionAndCloseShortcutRetainsWriting()
    {
        folimere::MainWindow window;
        const auto project = folimere::Project::sample();
        window.loadProject(project);
        showCentered(window);
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(openScene(window, project.scenes.at(1).id));
        auto *pane = window.findChild<folimere::WriterPane *>("leftWriter");
        QVERIFY(pane);
        auto *editor = pane->currentEditor();
        QVERIFY(editor);
        editor->insertPlainText(" Retained unsaved writing.");
        QPointer<QTextDocument> document(editor->document());
        const QString prose = document->toHtml();
        auto *tabs = QAccessible::queryAccessibleInterface(pane->tabBar());
        QVERIFY(tabs);
        QCOMPARE(tabs->role(), QAccessible::PageTabList);
        QCOMPARE(tabs->text(QAccessible::Name), pane->tabText(pane->currentIndex()));
        int selected = 0;
        for (int index = 0; index < tabs->childCount(); ++index)
        {
            auto *tab = tabs->child(index);
            if (tab && tab->role() == QAccessible::PageTab && tab->state().selected)
            {
                ++selected;
                QCOMPARE(tab->text(QAccessible::Name), pane->tabText(pane->currentIndex()));
            }
        }
        QCOMPARE(selected, 1);
        const int originalTab = pane->currentIndex();
        auto *firstTab = tabs->child(0);
        QVERIFY(firstTab && firstTab->actionInterface());
        firstTab->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QCOMPARE(pane->currentIndex(), 0);
        QVERIFY(firstTab->state().selected);
        auto *original = tabs->child(originalTab);
        QVERIFY(original && original->actionInterface());
        original->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QCOMPARE(pane->currentIndex(), originalTab);
        auto *close = window.findChild<QAction *>("closeDocument");
        QVERIFY(close);
        QCOMPARE(close->shortcut(), QKeySequence("Ctrl+W"));
        editor->setFocus();
        QTRY_VERIFY(editor->hasFocus());
        const int count = pane->count();
        QTest::keyClick(editor, Qt::Key_W, Qt::ControlModifier);
        QTRY_COMPARE(pane->count(), count - 1);
        QVERIFY(document);
        QCOMPARE(document->toHtml(), prose);
        QCOMPARE(window.project().scenes.size(), project.scenes.size());
        QVERIFY(openScene(window, project.scenes.at(1).id));
        QCOMPARE(pane->currentEditor()->document(), document.data());
        QCOMPARE(pane->currentEditor()->document()->toHtml(), prose);
        window.findChild<QAction *>("showWorkspace1")->trigger();
        QVERIFY(!close->isEnabled());
    }
    void closeShortcutHandlesSplitLastTabAndModalIsolation()
    {
        folimere::MainWindow window;
        showCentered(window);
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *left = window.findChild<folimere::WriterPane *>("leftWriter");
        auto *right = window.findChild<folimere::WriterPane *>("rightWriter");
        QVERIFY(left && right);
        window.findChild<QAction *>("toggleSplitEditor")->trigger();
        QVERIFY(right->isVisible());
        right->currentEditor()->setFocus();
        QTRY_VERIFY(right->currentEditor()->hasFocus());
        QTest::keyClick(right->currentEditor(), Qt::Key_W, Qt::ControlModifier);
        QTRY_VERIFY(right->isHidden());
        QCOMPARE(left->count(), 1);
        {
            QDialog dialog(&window);
            dialog.setModal(true);
            auto *layout = new QVBoxLayout(&dialog);
            auto *field = new QLineEdit;
            layout->addWidget(field);
            showCentered(dialog);
            field->setFocus();
            QTRY_VERIFY(field->hasFocus());
            QTest::keyClick(field, Qt::Key_W, Qt::ControlModifier);
            QCOMPARE(left->count(), 1);
        }
        window.activateWindow();
        left->currentEditor()->setFocus();
        QTRY_VERIFY(left->currentEditor()->hasFocus());
        QTest::keyClick(left->currentEditor(), Qt::Key_W, Qt::ControlModifier);
        QTRY_COMPARE(left->count(), 0);
        QVERIFY(window.isVisible());
        QVERIFY(!window.findChild<QAction *>("closeDocument")->isEnabled());
        QTRY_VERIFY(window.findChild<QTreeWidget *>("sceneTree")->hasFocus());
    }
    void proofingExposesLanguagesIssuesAndActionAvailability()
    {
        folimere::MainWindow window;
        auto project = folimere::Project::blank();
        project.proofingLanguage = "en_US";
        project.scenes[0].html = "<p>This is a speling test.</p>";
        window.loadProject(project);
        showCentered(window);
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *replace = window.findChild<QPushButton *>("proofingReplace");
        QVERIFY(replace);
        auto *replaceInterface = QAccessible::queryAccessibleInterface(replace);
        QVERIFY(replaceInterface);
        QVERIFY(replaceInterface->state().disabled);
        window.findChild<QAction *>("checkSpelling")->trigger();
        auto *language = window.findChild<QComboBox *>("proofingProjectLanguage");
        QVERIFY(language);
        auto *languageInterface = QAccessible::queryAccessibleInterface(language);
        QVERIFY(languageInterface);
        QCOMPARE(languageInterface->role(), QAccessible::ComboBox);
        QCOMPARE(languageInterface->text(QAccessible::Name), QString("Project proofing language"));
        auto *issues = window.findChild<QListWidget *>("proofingIssues");
        QVERIFY(issues);
        QTRY_COMPARE_WITH_TIMEOUT(issues->count(), 1, 10000);
        auto *list = QAccessible::queryAccessibleInterface(issues);
        QVERIFY(list);
        QCOMPARE(list->role(), QAccessible::List);
        QVERIFY(list->text(QAccessible::Name).startsWith("Spelling issues"));
        QVERIFY(list->childCount() > 0);
        auto *issue = list->child(0);
        QVERIFY(issue);
        QCOMPARE(issue->role(), QAccessible::ListItem);
        QVERIFY(issue->text(QAccessible::Name).contains("speling"));
        issues->setCurrentRow(0);
        QTRY_VERIFY_WITH_TIMEOUT(!replaceInterface->state().disabled, 10000);
        QCOMPARE(replaceInterface->text(QAccessible::Name), QString("Replace"));
        QVERIFY(replaceInterface->actionInterface());
    }
    void tutorialControlsAndCurrentInstructionAreAccessible()
    {
        QWidget host;
        host.resize(1000, 700);
        auto *layout = new QVBoxLayout(&host);
        auto *target = new QLineEdit;
        target->setAccessibleName("Practice scene title");
        layout->addWidget(target);
        showCentered(host);
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        folimere::TutorialCoach coach(&host);
        coach.present(target, "Name the scene", "Enter a descriptive scene title.", 0, 2, "Focus title");
        auto *bubble = host.findChild<QWidget *>("tutorialBubble");
        QVERIFY(bubble);
        QTRY_VERIFY(bubble->isVisible());
        auto *interface = QAccessible::queryAccessibleInterface(bubble);
        QVERIFY(interface);
        QCOMPARE(interface->text(QAccessible::Name), QString("Guided tutorial"));
        QVERIFY(interface->text(QAccessible::Description).contains("Enter a descriptive scene title."));
        auto *back = host.findChild<QPushButton *>("tutorialBack");
        auto *next = host.findChild<QPushButton *>("tutorialNext");
        QVERIFY(back && next);
        QVERIFY(QAccessible::queryAccessibleInterface(back)->state().disabled);
        QCOMPARE(QAccessible::queryAccessibleInterface(next)->text(QAccessible::Name), QString("Next"));
        coach.present(target, "Finished", "Continue writing.", 1, 2);
        QVERIFY(!QAccessible::queryAccessibleInterface(back)->state().disabled);
        QCOMPARE(QAccessible::queryAccessibleInterface(next)->text(QAccessible::Name), QString("Finish"));
        auto *close = host.findChild<QPushButton *>("tutorialClose");
        QVERIFY(close);
        auto *closeInterface = QAccessible::queryAccessibleInterface(close);
        QVERIFY(closeInterface && closeInterface->actionInterface());
        closeInterface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QTRY_VERIFY(!coach.isRunning());
        QVERIFY(interface->state().invisible);
    }
    void highContrastContrastRatios()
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
        for (bool dark : {false, true})
        {
            const auto colors = folimere::themeColors(folimere::ColorTheme::HighContrast, dark);
            QVERIFY(colors.highContrast);
            QVERIFY2(contrast(colors.text, colors.background) >= 7.0, "High contrast text fails WCAG AAA");
            QVERIFY(contrast(colors.selectedText, colors.selection) >= 4.5);
            QVERIFY(contrast(colors.accent, colors.background) >= 4.5);
            QVERIFY(contrast(colors.muted, colors.background) >= 4.5);
        }
    }
    void highContrastDetectionAndPreferences()
    {
        auto &manager = folimere::ThemeManager::instance();
        const auto originalTheme = manager.theme();
        const auto originalAppearance = manager.appearance();

        bool found = false;
        for (const auto &entry : folimere::availableThemes())
            if (entry.second == folimere::ColorTheme::HighContrast)
                found = true;
        QVERIFY(found);

        QVERIFY(manager.setPreferences(folimere::ColorTheme::HighContrast, folimere::Appearance::Dark));
        QVERIFY(manager.isHighContrast());
        QVERIFY(manager.colors().highContrast);
        QVERIFY(manager.isDark());

        manager.reload();
        QCOMPARE(manager.theme(), folimere::ColorTheme::HighContrast);
        QVERIFY(manager.isHighContrast());

        manager.setPreferences(folimere::ColorTheme::Slate, folimere::Appearance::Light);
        QVERIFY(!manager.isHighContrast());
        manager.setHighContrastOverride(true);
        QVERIFY(manager.isHighContrast());
        QVERIFY(manager.colors().highContrast);
        manager.setHighContrastOverride(false);
        QVERIFY(!manager.isHighContrast());
        manager.setHighContrastOverride(std::nullopt);

        manager.setPreferences(originalTheme, originalAppearance);
    }
    void highContrastStylesheetBordersAndFocus()
    {
        auto &manager = folimere::ThemeManager::instance();
        manager.setHighContrastOverride(true);
        const auto css = manager.colors().stylesheet();
        QVERIFY(css.contains("outline:2px solid"));
        QVERIFY(css.contains("QToolButton { border:1px solid"));
        QVERIFY(css.contains("QTreeWidget,QListWidget { border:1px solid"));
        QVERIFY(css.contains("QTextEdit#manuscriptEditor { border:1px solid"));
        manager.setHighContrastOverride(std::nullopt);
    }
    void highContrastLauncherApplication()
    {
        auto &manager = folimere::ThemeManager::instance();
        manager.setHighContrastOverride(true);
        folimere::ProjectLauncher launcher;
        showCentered(launcher);
        QVERIFY(QTest::qWaitForWindowExposed(&launcher));
        QVERIFY(launcher.styleSheet().contains("QDialog#projectLauncher"));
        QVERIFY(launcher.styleSheet().contains("border:2px solid"));
        manager.setHighContrastOverride(std::nullopt);
    }
};

QTEST_MAIN(AccessibilityTests)
#include "accessibility_tests.moc"
