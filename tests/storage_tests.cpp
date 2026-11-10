#include "storage/FileLimits.h"
#include "storage/ProjectStore.h"
#include "storage/SceneStore.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextDocument>
#include <QtTest>

class StorageTests : public QObject
{
    Q_OBJECT
  private slots:
    void boundedReadKeepsDestinationOnFailure_data()
    {
        QTest::addColumn<int>("size");
        QTest::newRow("below") << 31;
        QTest::newRow("exact") << 32;
        QTest::newRow("above") << 33;
    }
    void boundedReadKeepsDestinationOnFailure()
    {
        QFETCH(int, size);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile file(directory.filePath("input"));
        QVERIFY(file.open(QIODevice::ReadWrite));
        const QByteArray content(size, 'x');
        QCOMPARE(file.write(content), content.size());
        QVERIFY(file.seek(0));
        QByteArray output("unchanged");
        QString error;
        QCOMPARE(folimere::readBoundedFile(file, 32, output, error), size <= 32);
        if (size <= 32)
            QCOMPARE(output, content);
        else
        {
            QCOMPARE(output, QByteArray("unchanged"));
            QVERIFY(!error.isEmpty());
        }
    }
    void oversizedFilesNeverReplaceLoadedRecordsOrDiskData()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("oversized.folimere");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.resize(folimere::maximumProjectBytes + 1));
        file.close();
        folimere::Scene scene;
        scene.title = "Retained scene";
        folimere::Project project = folimere::Project::blank();
        const QUuid projectId = project.id;
        QString error;
        QVERIFY(!folimere::SceneStore::load(path, scene, error));
        QCOMPARE(scene.title, QString("Retained scene"));
        QVERIFY(error.contains("safety limit"));
        QVERIFY(!folimere::ProjectStore::load(path, project, error));
        QCOMPARE(project.id, projectId);
        QVERIFY(error.contains("safety limit"));
        QVERIFY(!folimere::SceneStore::save(path, scene, error));
        QVERIFY(!folimere::ProjectStore::save(path, project, folimere::ProjectStore::digest(path), error));
        QCOMPARE(QFileInfo(path).size(), folimere::maximumProjectBytes + 1);
        QVERIFY(!QFileInfo::exists(path + ".bak"));
    }
    void invalidBackupNeverGetsReplaced_data()
    {
        QTest::addColumn<QByteArray>("backup");
        QTest::newRow("malformed") << QByteArray("{broken backup");
        QTest::newRow("unsupported") << QByteArray("{\"format\":\"folimere-scene\",\"version\":99}");
    }
    void invalidBackupNeverGetsReplaced()
    {
        QFETCH(QByteArray, backup);
        QTemporaryDir dir(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("scene.folimere");
        folimere::Scene scene;
        scene.html = "<p>Original synthetic prose.</p>";
        QString error;
        QVERIFY(folimere::SceneStore::save(path, scene, error));
        QFile original(path);
        QVERIFY(original.open(QIODevice::ReadOnly));
        const auto bytes = original.readAll();
        original.close();
        QFile file(path + ".bak");
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(backup), backup.size());
        file.close();
        scene.html = "<p>Unsaved replacement.</p>";
        QVERIFY(!folimere::SceneStore::save(path, scene, error));
        QVERIFY(error.contains("Save As"));
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), bytes);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), backup);
    }
    void richTextRoundTrip()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        folimere::Scene scene;
        scene.title = QString::fromUtf8("Café — दृश्य");
        QTextDocument document;
        document.setHtml(QString::fromUtf8("<p>Hello <b>world</b> — नमस्ते 日本語 مرحبا 🌙</p>"));
        scene.html = document.toHtml();
        QString error;
        const auto path = directory.filePath("scene.folimere");
        QVERIFY2(folimere::SceneStore::save(path, scene, error), qPrintable(error));
        folimere::Scene loaded;
        QVERIFY2(folimere::SceneStore::load(path, loaded, error), qPrintable(error));
        QCOMPARE(loaded.id, scene.id);
        QCOMPARE(loaded.title, scene.title);
        QCOMPARE(loaded.html, scene.html);
        QTextDocument reopened;
        reopened.setHtml(loaded.html);
        QCOMPARE(reopened.toPlainText(), document.toPlainText());
        auto cursor = reopened.find("world");
        QCOMPARE(cursor.charFormat().fontWeight(), int(QFont::Bold));
    }
    void backupPreservesPreviousSave()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("scene.folimere");
        folimere::Scene scene;
        scene.html = "<p>Before</p>";
        QString error;
        QVERIFY(folimere::SceneStore::save(path, scene, error));
        scene.html = "<p>After</p>";
        QVERIFY(folimere::SceneStore::save(path, scene, error));
        folimere::Scene backup;
        QVERIFY(folimere::SceneStore::load(path + ".bak", backup, error));
        QCOMPARE(backup.html, QString("<p>Before</p>"));
        folimere::Scene current;
        QVERIFY(folimere::SceneStore::load(path, current, error));
        QCOMPARE(current.html, scene.html);
    }
    void rejectsInvalidAndFutureFormats_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("malformed") << QByteArray("broken json");
        QTest::newRow("future") << QByteArray("{\"format\":\"folimere-scene\",\"version\":2}");
        QTest::newRow("missing-fields") << QByteArray("{\"format\":\"folimere-scene\",\"version\":1}");
    }
    void rejectsInvalidAndFutureFormats()
    {
        QFETCH(QByteArray, bytes);
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("scene.folimere");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(bytes), qint64(bytes.size()));
        file.close();
        folimere::Scene scene;
        scene.html = "Keep this";
        const auto id = scene.id;
        QString error;
        QVERIFY(!folimere::SceneStore::load(path, scene, error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(scene.html, QString("Keep this"));
        QCOMPARE(scene.id, id);
        QVERIFY(!folimere::SceneStore::save(path, scene, error));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), bytes);
    }
    void failedBackupLeavesOriginalIntact()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("scene.folimere");
        folimere::Scene scene;
        scene.html = "Before";
        QString error;
        QVERIFY(folimere::SceneStore::save(path, scene, error));
        QVERIFY(QDir().mkdir(path + ".bak")); // A directory cannot be replaced by the backup file.
        scene.html = "After";
        QVERIFY(!folimere::SceneStore::save(path, scene, error));
        folimere::Scene current;
        QVERIFY(folimere::SceneStore::load(path, current, error));
        QCOMPARE(current.html, QString("Before"));
    }
    void missingDestinationFails()
    {
        QTemporaryDir directory(QDir::tempPath() + "/folimere-check-XXXXXX");
        QVERIFY(directory.isValid());
        QString error;
        QVERIFY(!folimere::SceneStore::save(directory.filePath("missing/scene.folimere"), {}, error));
        QVERIFY(!error.isEmpty());
    }
};
QTEST_MAIN(StorageTests)
#include "storage_tests.moc"
