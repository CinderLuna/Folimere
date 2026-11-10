#include "storage/ProjectStore.h"
#include "storage/RecoveryStore.h"
#include "storage/SceneStore.h"
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextStream>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() != 2)
    {
        QTextStream(stderr)
            << "Usage: folimere_probe fixture.html [-platform offscreen via QT_QPA_PLATFORM]\n";
        return 2;
    }
    QFile fixture(args.at(1));
    if (!fixture.open(QIODevice::ReadOnly))
        return 2;
    const auto bytes = fixture.readAll();
    QTextEdit editor;
    editor.resize(1000, 760);
    editor.show();
    QElapsedTimer clock;
    clock.start();
    editor.setHtml(QString::fromUtf8(bytes));
    editor.document()->documentLayout()->documentSize();
    app.processEvents(); // Probe only: includes one layout/paint event drain, not production event-loop
                         // spinning.
    const double loadMs = clock.nsecsElapsed() / 1e6;
    clock.restart();
    auto cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(" Validation edit.");
    const double editMs = clock.nsecsElapsed() / 1e6;
    clock.restart();
    editor.document()->undo();
    const double undoMs = clock.nsecsElapsed() / 1e6;
    clock.restart();
    const auto html = editor.document()->toHtml();
    const double serializeMs = clock.nsecsElapsed() / 1e6;
    QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
    if (!directory.isValid())
        return 3;
    folimere::Scene scene;
    scene.html = html;
    QString error;
    const auto path = directory.filePath("probe.folimere");
    clock.restart();
    if (!folimere::SceneStore::save(path, scene, error))
        return 3;
    const double saveMs = clock.nsecsElapsed() / 1e6;
    clock.restart();
    if (!folimere::SceneStore::save(path, scene, error))
        return 3;
    const double backupSaveMs = clock.nsecsElapsed() / 1e6;
    folimere::Scene loaded;
    clock.restart();
    if (!folimere::SceneStore::load(path, loaded, error))
        return 3;
    const double reopenMs = clock.nsecsElapsed() / 1e6;
    if (loaded.html != scene.html || loaded.id != scene.id)
        return 4;
    auto project = folimere::Project::blank();
    project.scenes[0] = scene;
    project.paths[0].scenes[0].scene = scene.id;
    folimere::Character character;
    character.name = "Synthetic probe character";
    character.notes = "Generated validation data.";
    project.characters << character;
    project.scenes[0].characters << character.id;
    const auto projectPath = directory.filePath("project.folimere");
    clock.restart();
    if (!folimere::ProjectStore::save(projectPath, project, {}, error))
        return 5;
    const double projectFirstSaveMs = clock.nsecsElapsed() / 1e6;
    const auto digest = folimere::ProjectStore::digest(projectPath);
    clock.restart();
    if (!folimere::ProjectStore::save(projectPath, project, digest, error))
        return 5;
    const double projectBackupSaveMs = clock.nsecsElapsed() / 1e6;
    folimere::Project reopened;
    clock.restart();
    if (!folimere::ProjectStore::load(projectPath, reopened, error))
        return 5;
    const double projectReopenMs = clock.nsecsElapsed() / 1e6;
    if (reopened.scenes[0].html != scene.html || reopened.scenes[0].id != scene.id ||
        reopened.characters.size() != 1 || reopened.characters[0].id != character.id ||
        reopened.scenes[0].characters != project.scenes[0].characters)
        return 5;
    clock.restart();
    const auto recoveryPath = directory.filePath("recovery.folimere");
    if (!folimere::RecoveryStore::save(recoveryPath, project, error))
        return 6;
    const double recoveryMs = clock.nsecsElapsed() / 1e6;
    folimere::Project checkpoint;
    if (!folimere::RecoveryStore::load(recoveryPath, checkpoint, error) ||
        checkpoint.scenes[0].html != scene.html || checkpoint.characters[0].id != character.id)
        return 6;
    QJsonObject result{{"qt", qVersion()},
                       {"recovery_checkpoint_ms", recoveryMs},
                       {"recovery_roundtrip_verified", true},
                       {"project_first_save_ms", projectFirstSaveMs},
                       {"project_backup_and_save_ms", projectBackupSaveMs},
                       {"project_reopen_parse_ms", projectReopenMs},
                       {"os", QSysInfo::prettyProductName()},
                       {"platform", QApplication::platformName()},
                       {"fixture_bytes", double(bytes.size())},
                       {"document_characters", editor.document()->characterCount()},
                       {"load_layout_event_drain_ms", loadMs},
                       {"insert_end_ms", editMs},
                       {"undo_ms", undoMs},
                       {"serialize_html_ms", serializeMs},
                       {"first_save_ms", saveMs},
                       {"backup_and_save_ms", backupSaveMs},
                       {"reopen_parse_ms", reopenMs},
                       {"roundtrip_verified", true}};
    QTextStream(stdout) << QJsonDocument(result).toJson();
    return 0;
}
