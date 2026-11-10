#include "storage/ProjectStore.h"
#include "storage/RecoveryStore.h"
#include "story/Project.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>
#include <QtTest>

class ProjectTests : public QObject
{
    Q_OBJECT
  private slots:
    void longSceneGraphsValidateWithoutRecursingAndStillRejectCycles()
    {
        auto project = folimere::Project::blank();
        project.scenes.clear();
        project.paths[0].scenes.clear();
        constexpr int count = 20000;
        project.scenes.reserve(count);
        project.paths[0].scenes.reserve(count);
        for (int i = 0; i < count; ++i)
        {
            folimere::Scene scene;
            scene.title = QString("Synthetic scene %1").arg(i);
            project.scenes.append(scene);
            project.paths[0].scenes.append({scene.id, project.chapters[0].id});
        }
        QString error;
        QVERIFY2(project.validate(error), qPrintable(error));
        folimere::ReadingPath reverse;
        reverse.scenes = {{project.scenes.last().id, project.chapters[0].id},
                          {project.scenes.first().id, project.chapters[0].id}};
        project.paths.append(reverse);
        QVERIFY(!project.validate(error));
        QVERIFY(error.contains("cycle"));
    }
    void previousRecoveryCheckpointRemainsDiscoverableWithoutPrimary()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("checkpoint.folimere");
        auto project = folimere::Project::blank();
        project.title = "Previous completed checkpoint";
        QString error;
        QVERIFY(folimere::RecoveryStore::save(path, project, error));
        project.title = "Newer checkpoint";
        QVERIFY(folimere::RecoveryStore::save(path, project, error));
        QCOMPARE(folimere::RecoveryStore::available(dir.path()), QStringList{path});
        QVERIFY(QFile::remove(path));
        QLockFile owner(path + ".active.lock");
        QVERIFY(owner.tryLock());
        QVERIFY(folimere::RecoveryStore::available(dir.path()).isEmpty());
        owner.unlock();
        QCOMPARE(folimere::RecoveryStore::available(dir.path()), QStringList{path});
        folimere::Project recovered;
        bool previous = false;
        QVERIFY(folimere::RecoveryStore::load(path, recovered, error, &previous));
        QVERIFY(previous);
        QCOMPARE(recovered.title, QString("Previous completed checkpoint"));
        QVERIFY(!QFile::exists(path));
        QVERIFY(QFile::exists(path + ".bak"));
    }
    void invalidBackupNeverGetsReplaced_data()
    {
        QTest::addColumn<QByteArray>("backup");
        QTest::newRow("malformed") << QByteArray("{broken backup");
        QTest::newRow("unsupported") << QByteArray("{\"format\":\"folimere-project\",\"version\":99}");
    }
    void invalidBackupNeverGetsReplaced()
    {
        QFETCH(QByteArray, backup);
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("project.folimere");
        auto project = folimere::Project::blank();
        QString error;
        QVERIFY(folimere::ProjectStore::save(path, project, {}, error));
        const auto originalDigest = folimere::ProjectStore::digest(path);
        QFile file(path + ".bak");
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(backup), backup.size());
        file.close();
        project.title = "Unsaved replacement";
        QVERIFY(!folimere::ProjectStore::save(path, project, originalDigest, error));
        QVERIFY(error.contains("Save As"));
        QCOMPARE(folimere::ProjectStore::digest(path), originalDigest);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), backup);
    }
    void includingAtPathEndKeepsItsLastChapterInsteadOfAnUnusedLaterChapter()
    {
        auto project = folimere::Project::blank();
        const auto expected = project.chapters.first().id;
        folimere::Chapter unused;
        unused.title = "Empty later chapter";
        project.chapters.append(unused);
        folimere::Scene scene;
        scene.title = "Unused scene";
        project.scenes.append(scene);
        QString error;
        QVERIFY(project.includeScene(project.paths.first().id, {}, scene.id, error));
        QCOMPARE(project.paths.first().scenes.last().chapter, expected);
        QVERIFY2(project.validate(error), qPrintable(error));
    }
    void proofingLanguageKeysRejectTrailingNewlines()
    {
        auto project = folimere::Project::blank();
        QString error;
        project.proofingLanguage = "en_US\n";
        QVERIFY(!project.validate(error));
        project.proofingLanguage = "en_US";
        project.scenes[0].proofingLanguage = "en_GB\n";
        QVERIFY(!project.validate(error));
        project.scenes[0].proofingLanguage = "en_GB";
        QVERIFY2(project.validate(error), qPrintable(error));
    }
    void emptyRecoveryDirectoryDoesNotScanWorkingProjects()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("ordinary-project.folimere");
        QString error;
        QVERIFY(folimere::ProjectStore::save(path, folimere::Project::blank(), {}, error));
        struct WorkingDirectory
        {
            QString previous = QDir::currentPath();
            ~WorkingDirectory()
            {
                QDir::setCurrent(previous);
            }
        } current;
        QVERIFY(QDir::setCurrent(dir.path()));
        QVERIFY(folimere::RecoveryStore::available(QString{}).isEmpty());
        QVERIFY(folimere::RecoveryStore::available("   ").isEmpty());
        QVERIFY(QFile::exists(path));
    }
    void chapterManagementPreservesScenesAndValidatesAllRoutes()
    {
        auto p = folimere::Project::sample();
        const auto scenes = p.scenes;
        folimere::Chapter empty;
        empty.title = "Empty chapter";
        p.chapters << empty;
        QString emptyError;
        QVERIFY(p.moveChapter(empty.id, -3, emptyError));
        auto withEmptyScene = p;
        const auto newScene = withEmptyScene.addScene(p.paths[0].id, {}, "First in empty chapter", empty.id);
        QVERIFY(!newScene.isNull());
        QCOMPARE(withEmptyScene.paths[0].scenes.first().chapter, empty.id);
        QVERIFY(withEmptyScene.validate(emptyError));
        QVERIFY(p.removeChapter(empty.id, p.chapters[1].id, emptyError));
        const auto chapter = p.chapters[1].id;
        QString error;
        QVERIFY(p.moveChapter(chapter, -1, error));
        QCOMPARE(p.chapters.first().id, chapter);
        for (const auto &path : p.paths)
            QCOMPARE(path.scenes.first().chapter, chapter);
        QVERIFY(p.validate(error));
        const auto before = p.chapters;
        QVERIFY(!p.moveChapter(chapter, -1, error));
        QCOMPARE(p.chapters.first().id, before.first().id);
        const auto destination = p.chapters.last().id;
        QVERIFY(p.removeChapter(chapter, destination, error));
        QCOMPARE(p.chapters.size(), 2);
        QCOMPARE(p.scenes.size(), scenes.size());
        for (int i = 0; i < scenes.size(); ++i)
        {
            QCOMPARE(p.scenes[i].html, scenes[i].html);
            QCOMPARE(p.scenes[i].characters, scenes[i].characters);
        }
        for (const auto &path : p.paths)
            for (const auto &occurrence : path.scenes)
                QVERIFY(occurrence.chapter != chapter);
        QVERIFY(p.removeChapter(p.chapters.first().id, destination, error));
        QVERIFY(!p.removeChapter(destination, {}, error));
        QVERIFY(p.validate(error));
    }
    void recoveryCheckpointsRetainPreviousAndExcludeActiveOwners()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("checkpoint.folimere");
        auto p = folimere::Project::sample();
        QString error;
        QVERIFY(folimere::RecoveryStore::save(path, p, error));
        QLockFile owner(path + ".active.lock");
        QVERIFY(owner.tryLock());
        QVERIFY(folimere::RecoveryStore::available(dir.path()).isEmpty());
        owner.unlock();
        QCOMPARE(folimere::RecoveryStore::available(dir.path()).size(), 1);
        p.title = "New checkpoint";
        QVERIFY(folimere::RecoveryStore::save(path, p, error));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("broken");
        file.close();
        const auto digest = folimere::ProjectStore::digest(path);
        QVERIFY(!folimere::RecoveryStore::save(path, p, error));
        QCOMPARE(folimere::ProjectStore::digest(path), digest);
        folimere::Project recovered;
        bool previous = false;
        QVERIFY(folimere::RecoveryStore::load(path, recovered, error, &previous));
        QVERIFY(previous);
        QCOMPARE(recovered.title, QString("The Last Train North"));
        QCOMPARE(recovered.characters.size(), p.characters.size());
        QCOMPARE(folimere::ProjectStore::digest(path), digest);
    }
    void characterIdentitiesAndLinksAreValidated()
    {
        auto p = folimere::Project::sample();
        QString error;
        QVERIFY(p.validate(error));
        const auto original = p;
        p.characters[0].name = " ";
        QVERIFY(!p.validate(error));
        p = original;
        p.characters[1].id = p.characters[0].id;
        QVERIFY(!p.validate(error));
        p = original;
        p.characters[0].id = p.scenes[0].id;
        QVERIFY(!p.validate(error));
        p = original;
        p.scenes[0].characters << p.characters[0].id;
        QVERIFY(!p.validate(error));
        p = original;
        p.scenes[0].characters << QUuid::createUuid();
        QVERIFY(!p.validate(error));
        p = original;
        const auto removed = p.characters[0].id;
        const auto html = p.scenes[0].html;
        p.removeCharacter(removed);
        QVERIFY(!p.character(removed));
        for (const auto &scene : p.scenes)
            QVERIFY(!scene.characters.contains(removed));
        QCOMPARE(p.scenes[0].html, html);
        QVERIFY(p.validate(error));
        p.removeScene(p.scenes[2].id);
        QCOMPARE(p.characters.size(), 1);
        QVERIFY(p.validate(error));
    }
    void charactersRoundTripAndMigrateV1WithPreviousFileBackup()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("characters.folimere");
        auto p = folimere::Project::sample();
        auto &character = p.characters[0];
        character.name = QString::fromUtf8("Mira — मीरा");
        character.aliases = "Traveler, M";
        character.group = "Northern Line";
        character.notes = "Private character note";
        QString error;
        QVERIFY(folimere::ProjectStore::save(path, p, {}, error));
        folimere::Project loaded;
        QVERIFY(folimere::ProjectStore::load(path, loaded, error));
        QCOMPARE(loaded.characters[0].id, character.id);
        QCOMPARE(loaded.characters[0].name, character.name);
        QCOMPARE(loaded.characters[0].aliases, character.aliases);
        QCOMPARE(loaded.characters[0].group, character.group);
        QCOMPARE(loaded.characters[0].pronouns, character.pronouns);
        QCOMPARE(loaded.characters[0].role, character.role);
        QCOMPARE(loaded.characters[0].description, character.description);
        QCOMPARE(loaded.characters[0].motivation, character.motivation);
        QCOMPARE(loaded.characters[0].notes, character.notes);
        QCOMPARE(loaded.scenes[2].characters, p.scenes[2].characters);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        QCOMPARE(root.value("version").toInt(), 2);
        root["version"] = 1;
        root.remove("characters");
        auto scenes = root.value("scenes").toArray();
        for (int i = 0; i < scenes.size(); ++i)
        {
            auto scene = scenes[i].toObject();
            scene.remove("characters");
            scenes[i] = scene;
        }
        root["scenes"] = scenes;
        const auto v1 = QJsonDocument(root).toJson();
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(v1);
        file.close();
        const auto digest = folimere::ProjectStore::digest(path);
        QVERIFY(folimere::ProjectStore::load(path, loaded, error));
        QVERIFY(loaded.characters.isEmpty());
        QVERIFY(loaded.scenes[2].characters.isEmpty());
        QCOMPARE(folimere::ProjectStore::digest(path), digest);
        loaded.characters << character;
        loaded.scenes[0].characters << character.id;
        QVERIFY(folimere::ProjectStore::save(path, loaded, digest, error));
        QFile backup(path + ".bak");
        QVERIFY(backup.open(QIODevice::ReadOnly));
        QCOMPARE(backup.readAll(), v1);
        QVERIFY(folimere::ProjectStore::load(path, loaded, error));
        QCOMPARE(loaded.scenes[0].characters.first(), character.id);
    }
    void malformedCharacterFilesCannotBeLoadedOrOverwritten()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("characters.folimere");
        const auto p = folimere::Project::sample();
        QString error;
        QVERIFY(folimere::ProjectStore::save(path, p, {}, error));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto valid = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        for (int variant = 0; variant < 7; ++variant)
        {
            auto root = valid;
            auto characters = root.value("characters").toArray();
            auto character = characters[0].toObject();
            if (variant == 0)
                root.remove("characters");
            if (variant == 1)
                character["notes"] = 42;
            if (variant == 2)
                character["name"] = " ";
            if (variant == 3)
                character["id"] = characters[1].toObject()["id"];
            if (variant >= 1 && variant <= 3)
            {
                characters[0] = character;
                root["characters"] = characters;
            }
            if (variant >= 4)
            {
                auto scenes = root.value("scenes").toArray();
                auto scene = scenes[0].toObject();
                if (variant == 4)
                    scene["characters"] = "invalid";
                if (variant == 5)
                    scene["characters"] = QJsonArray{"missing-character"};
                if (variant == 6)
                    scene["characters"] = QJsonArray{character["id"], character["id"]};
                scenes[0] = scene;
                root["scenes"] = scenes;
            }
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write(QJsonDocument(root).toJson());
            file.close();
            const auto digest = folimere::ProjectStore::digest(path);
            auto destination = p;
            QVERIFY(!folimere::ProjectStore::load(path, destination, error));
            QCOMPARE(destination.characters[0].name, p.characters[0].name);
            QVERIFY(!folimere::ProjectStore::save(path, p, digest, error));
            QCOMPARE(folimere::ProjectStore::digest(path), digest);
            QVERIFY(!QFile::exists(path + ".bak"));
        }
    }
    void sampleAndSharedScenes()
    {
        auto p = folimere::Project::sample();
        QString error;
        QVERIFY2(p.validate(error), qPrintable(error));
        QCOMPARE(p.paths.size(), 2);
        QCOMPARE(p.memberships(p.scenes[1].id).size(), 2);
        p.scenes[1].notes = "Shared note";
        QCOMPARE(p.scene(p.paths[1].scenes[1].scene)->notes, QString("Shared note"));
        const auto id = p.alternate(p.paths[0].id, p.scenes[1].id, "Third route", "A different encounter");
        QVERIFY(!id.isNull());
        QVERIFY2(p.validate(error), qPrintable(error));
        QCOMPARE(p.path(id)->scenes[3].scene, p.paths[0].scenes[2].scene); // Rejoins next original scene.
    }
    void orderIsTransactional()
    {
        auto p = folimere::Project::sample();
        QString error;
        const auto original = p.paths[0].scenes;
        QVERIFY(
            !p.moveScene(p.paths[0].id, p.scenes[2].id, -1, error)); // Contradicts the other shared route.
        QCOMPARE(p.paths[0].scenes[1].scene, original[1].scene);
        p.paths.removeLast();
        QVERIFY(p.moveScene(p.paths[0].id, p.scenes[2].id, -1, error));
        QCOMPARE(p.paths[0].scenes[1].scene, p.scenes[2].id);
    }
    void removingFromOnePathKeepsSharedContent()
    {
        auto p = folimere::Project::sample();
        QString error;
        const auto id = p.scenes[1].id;
        QVERIFY(p.removeFromPath(p.paths[1].id, id, error));
        QVERIFY(p.scene(id));
        QCOMPARE(p.memberships(id).size(), 1);
        QVERIFY(p.includeScene(p.paths[1].id, p.scenes[0].id, id, error));
        QCOMPARE(p.memberships(id).size(), 2);
        QVERIFY(!p.includeScene(p.paths[1].id, p.scenes[0].id, id, error));
    }
    void rejectsBrokenReferencesAndCycles()
    {
        auto p = folimere::Project::sample();
        QString error;
        p.paths[0].scenes[0].chapter = QUuid::createUuid();
        QVERIFY(!p.validate(error));
        p = folimere::Project::sample();
        p.paths[0].scenes << p.paths[0].scenes.first();
        QVERIFY(!p.validate(error));
        p = folimere::Project::sample();
        p.scenes[1].id = p.scenes[0].id;
        QVERIFY(!p.validate(error));
    }
    void roundTripBackupAndConflict()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("project.folimere");
        auto p = folimere::Project::sample();
        QString error;
        QVERIFY2(folimere::ProjectStore::save(path, p, {}, error), qPrintable(error));
        auto digest = folimere::ProjectStore::digest(path);
        p.title = "Second title";
        QVERIFY(folimere::ProjectStore::save(path, p, digest, error));
        folimere::Project loaded;
        QVERIFY(folimere::ProjectStore::load(path, loaded, error));
        QCOMPARE(loaded.title, p.title);
        QCOMPARE(loaded.scenes[1].html, p.scenes[1].html);
        QCOMPARE(loaded.paths[1].scenes[4].scene, p.paths[1].scenes[4].scene);
        QVERIFY(folimere::ProjectStore::load(path + ".bak", loaded, error));
        QCOMPARE(loaded.title, QString("The Last Train North"));
        QVERIFY(!folimere::ProjectStore::save(path, p, digest, error)); // Stale expected content.
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{broken");
        file.close();
        const auto corruptDigest = folimere::ProjectStore::digest(path);
        QVERIFY(!folimere::ProjectStore::save(path, p, corruptDigest, error));
        QCOMPARE(folimere::ProjectStore::digest(path), corruptDigest);
    }
    void futureFormatDoesNotMutateDestination()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("future.folimere");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{\"format\":\"folimere-project\",\"version\":99}");
        file.close();
        auto p = folimere::Project::blank();
        const auto id = p.id;
        QString error;
        QVERIFY(!folimere::ProjectStore::load(path, p, error));
        QCOMPARE(p.id, id);
    }
    void backupFailurePreservesProject()
    {
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("project.folimere");
        auto p = folimere::Project::blank();
        QString error;
        QVERIFY(folimere::ProjectStore::save(path, p, {}, error));
        auto digest = folimere::ProjectStore::digest(path);
        QVERIFY(QDir().mkdir(path + ".bak"));
        p.title = "Edited";
        QVERIFY(!folimere::ProjectStore::save(path, p, digest, error));
        QCOMPARE(folimere::ProjectStore::digest(path), digest);
    }
};
QTEST_GUILESS_MAIN(ProjectTests)
#include "project_tests.moc"
