#include "application/Proofing.h"
#include "desktop/MainWindow.h"
#include "desktop/ProofingController.h"
#include "desktop/Theme.h"
#include "desktop/WriterPane.h"
#include "storage/ProjectStore.h"
#include "story/Project.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QSettings>
#include <QSaveFile>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTreeWidget>
#include <cstdio>

namespace
{
constexpr QSize CaptureSize{1920, 1080};

bool settle(int milliseconds = 80)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    return true;
}

bool saveCapture(QWidget &window, const QString &directory, const QString &name)
{
    settle(140);
    const auto image = window.grab().toImage().scaled(CaptureSize, Qt::IgnoreAspectRatio,
                                                       Qt::SmoothTransformation);
    if (image.size() != CaptureSize)
        return false;
    return image.save(QDir(directory).filePath(name), "PNG");
}

QTreeWidgetItem *sceneItem(QTreeWidget *tree, const QUuid &sceneId)
{
    if (!tree)
        return nullptr;
    QTreeWidgetItemIterator iterator(tree);
    while (*iterator)
    {
        auto *item = *iterator;
        if (item->data(0, Qt::UserRole).toUuid() == sceneId)
            return item;
        ++iterator;
    }
    return nullptr;
}

bool selectScene(folimere::MainWindow &window, const QUuid &sceneId)
{
    auto *tree = window.findChild<QTreeWidget *>("sceneTree");
    auto *item = sceneItem(tree, sceneId);
    if (!item)
        return false;
    tree->setCurrentItem(item);
    tree->scrollToItem(item);
    settle();
    return true;
}

QAction *action(folimere::MainWindow &window, const QString &name)
{
    return window.findChild<QAction *>(name);
}

bool selectWorkspace(folimere::MainWindow &window, int index)
{
    auto *tabs = window.findChild<QTabBar *>("workspaceTabs");
    if (!tabs || index < 0 || index >= tabs->count())
        return false;
    tabs->setCurrentIndex(index);
    settle();
    return true;
}

bool prepareCaptureDictionary(const QString &dictionaryDirectory, QString &error)
{
    // The capture tool runs in a restricted environment where the usual temporary
    // resource extraction path may be unavailable. The regular application continues
    // to use its bundled en_US dictionary; this private copy is only for the capture.
    folimere::ProofingEngine resources;
    const auto root = QDir(dictionaryDirectory).filePath("en_US_local");
    if (!QDir().mkpath(root))
    {
        error = "Could not create the private capture dictionary directory.";
        return false;
    }
    for (const auto &extension : {QStringLiteral(".aff"), QStringLiteral(".dic")})
    {
        QFile source(":/proofing/en_US" + extension);
        if (!source.open(QIODevice::ReadOnly))
        {
            error = source.errorString();
            return false;
        }
        QSaveFile target(root + "/en_US_local" + extension);
        target.setDirectWriteFallback(false);
        const auto bytes = source.readAll();
        if (!target.open(QIODevice::WriteOnly) || target.write(bytes) != bytes.size() || !target.commit())
        {
            error = target.errorString();
            return false;
        }
    }
    return true;
}

folimere::Project showcaseProject()
{
    auto project = folimere::Project::sample();
    project.title = "The Last Train North";
    project.proofingLanguage = "en_US";
    if (project.scenes.size() > 1)
    {
        auto &scene = project.scenes[1];
        scene.html += QStringLiteral(
            "<p>At the station, a brass lantern flickered beside the timetable. Mira noted the "
            "unfamilar name before the rainng erased the ink.</p>");
        scene.synopsis = "An old letter makes Mira question the journey north.";
        scene.status = "Revised";
    }
    return project;
}

bool captureThemes(folimere::MainWindow &window, const QString &directory)
{
    struct ThemeSpec
    {
        QString id;
        folimere::ColorTheme theme;
    };
    const QList<ThemeSpec> themes{{"slate", folimere::ColorTheme::Slate},
                                  {"parchment", folimere::ColorTheme::Parchment},
                                  {"olive", folimere::ColorTheme::Olive},
                                  {"forest", folimere::ColorTheme::Forest},
                                  {"aubergine", folimere::ColorTheme::Aubergine},
                                  {"rosewood", folimere::ColorTheme::Rosewood}};
    for (const auto &entry : themes)
        for (const auto appearance : {folimere::Appearance::Light, folimere::Appearance::Dark})
        {
            folimere::ThemeManager::instance().setPreferences(entry.theme, appearance);
            const auto tone = appearance == folimere::Appearance::Light ? "light" : "dark";
            if (!saveCapture(window, directory, "folimere-" + entry.id + "-" + tone + ".png"))
                return false;
        }
    // Classic uses the neutral Slate palette; its captures are provided as a stable, familiar baseline.
    for (const auto appearance : {folimere::Appearance::Light, folimere::Appearance::Dark})
    {
        folimere::ThemeManager::instance().setPreferences(folimere::ColorTheme::Slate, appearance);
        const auto tone = appearance == folimere::Appearance::Light ? "light" : "dark";
        if (!saveCapture(window, directory, QStringLiteral("folimere-classic-") + tone + ".png"))
            return false;
    }
    return true;
}
} // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName("Cinderluna");
    QCoreApplication::setApplicationName("Folimere Screenshot Capture");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QTemporaryDir settings;
    if (!settings.isValid())
        return 2;
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    QSettings().setValue("proofing/live", false);

    const QString directory = application.arguments().size() > 1
                                  ? QDir(application.arguments().at(1)).absolutePath()
                                  : QDir::current().filePath("screenshots");
    if (!QDir().mkpath(directory))
        return 3;

    QTemporaryDir dictionary(QDir(directory).filePath(".capture-dictionary-XXXXXX"));
    if (!dictionary.isValid())
        return 4;
    QString error;
    if (!prepareCaptureDictionary(dictionary.path(), error))
        return 4;
    QSettings preferences;
    preferences.setValue("proofing/dictionaryDirectory", dictionary.path());
    preferences.sync();
    if (!folimere::ProofingEngine::languages().contains("en_US_local"))
    {
        std::fprintf(stderr, "Capture dictionary unavailable: %s\n",
                     qPrintable(folimere::ProofingEngine::dictionaryDirectory()));
        return 4;
    }

    const auto project = showcaseProject();
    const auto samplePath = QDir(directory).filePath("folimere-showcase.folimere");
    if (QFile::exists(samplePath))
    {
        folimere::Project previous;
        bool legacy = false;
        if (!folimere::ProjectStore::load(samplePath, previous, error, &legacy) || legacy)
            return 5;
    }
    if (!folimere::ProjectStore::save(samplePath, project, folimere::ProjectStore::digest(samplePath), error))
        return 5;
    QFile::remove(samplePath + ".bak"); // Regenerated fixture has no useful previous version.

    auto captureProject = project;
    captureProject.proofingLanguage = "en_US_local";
    folimere::MainWindow window;
    window.resize(CaptureSize);
    window.loadProject(captureProject);
    window.findChild<folimere::ProofingController *>()->reset();
    window.show();
    settle(250);
    if (!selectScene(window, project.scenes[1].id) || !captureThemes(window, directory))
        return 5;

    folimere::ThemeManager::instance().setPreferences(folimere::ColorTheme::Slate,
                                                      folimere::Appearance::Dark);
    auto *split = action(window, "toggleSplitEditor");
    if (!split)
        return 6;
    split->trigger();
    if (!selectScene(window, project.scenes[2].id) ||
        !saveCapture(window, directory, "folimere-split.png"))
        return 7;
    split->trigger();

    if (!selectWorkspace(window, 1) || !saveCapture(window, directory, "folimere-outline.png"))
        return 8;
    if (!selectWorkspace(window, 2) || !saveCapture(window, directory, "folimere-graph.png"))
        return 9;

    if (!selectWorkspace(window, 0) || !selectScene(window, project.scenes[1].id))
        return 10;
    auto *language = window.findChild<QComboBox *>("proofingProjectLanguage");
    if (!language || language->findData("en_US_local") < 0)
        return 11;
    language->setCurrentIndex(language->findData("en_US_local"));
    language->setItemText(language->currentIndex(), "English (United States)");
    QMetaObject::invokeMethod(language, "activated", Qt::DirectConnection,
                              Q_ARG(int, language->currentIndex()));
    auto *check = action(window, "checkSpelling");
    if (!check)
        return 12;
    check->trigger();
    auto *issues = window.findChild<QListWidget *>("proofingIssues");
    QElapsedTimer timer;
    timer.start();
    while (issues && issues->count() == 0 && timer.elapsed() < 10000)
        settle(50);
    if (!issues || issues->count() == 0)
    {
        const auto *message = window.findChild<QLabel *>("proofingMessage");
        std::fprintf(stderr, "Proofing capture failed: %s\n",
                     qPrintable(message ? message->text() : QStringLiteral("no panel")));
        return 13;
    }
    if (!saveCapture(window, directory, "folimere-proofing.png"))
        return 14;

    return 0;
}
