#include "application/Search.h"
#include <QSet>
#include <QtTest>
class SearchTests : public QObject
{
    Q_OBJECT
  private slots:
    void characterSearchIncludesAliasesAndPrivateNotesWithoutDuplicateHits()
    {
        folimere::Character character;
        character.name = "Mira";
        character.aliases = "The traveler";
        character.notes = QString::fromUtf8("Café secret");
        character.motivation = "Find the traveler";
        const QVector<folimere::Character> entries{character, character};
        const auto hits = folimere::searchCharacters({character}, "TRAVELER");
        QCOMPARE(hits.size(), 1);
        QCOMPARE(hits[0].field, QString("Aliases"));
        QCOMPARE(hits[0].id, character.id);
        QCOMPARE(folimere::searchCharacters({character}, "CAFÉ")[0].field, QString("Notes"));
        QVERIFY(folimere::searchCharacters(entries, "a").isEmpty());
        QVERIFY(folimere::searchCharacters(entries, "Mira", 0).isEmpty());
        QCOMPARE(folimere::searchCharacters(entries, "Mira", 1).size(), 1);
    }
    void literalUnicodeSearchAndFieldPriority()
    {
        const auto id = QUuid::createUuid();
        const QVector<folimere::SearchEntry> entries{
            {id, "A letter", "Mira crossed the river [draft].", "A quiet scene", "Café note"}};
        QCOMPARE(folimere::searchScenes(entries, "LETTER").first().field, QString("Title"));
        QCOMPARE(folimere::searchScenes(entries, "[draft]").first().field, QString("Manuscript"));
        QCOMPARE(folimere::searchScenes(entries, "CAFÉ").first().field, QString("Notes"));
        QCOMPARE(folimere::searchScenes(entries, "quiet").first().id, id);
        QVERIFY(folimere::searchScenes(entries, "missing").isEmpty());
        QVERIFY(folimere::searchScenes(entries, " ").isEmpty());
        QVERIFY(folimere::searchScenes(entries, "a").isEmpty());
    }
    void resultsAreBoundedAndUniquePerScene()
    {
        QVector<folimere::SearchEntry> entries;
        for (int i = 0; i < 80; ++i)
            entries << folimere::SearchEntry{QUuid::createUuid(), "Match title", "Match prose",
                                             "Match synopsis", "Match note"};
        const auto hits = folimere::searchScenes(entries, "match", 12);
        QCOMPARE(hits.size(), 12);
        QSet<QUuid> ids;
        for (const auto &hit : hits)
            ids.insert(hit.id);
        QCOMPARE(ids.size(), 12);
    }
    void excerptsKeepWholeUnicodeGraphemes()
    {
        const auto emoji = QString::fromUtf8("🚂");
        const auto accent = QString::fromUtf8("é");
        for (const auto &cluster : {emoji, accent})
        {
            const auto prefix = QString(10, 'x') + cluster + QString(34, 'x');
            const auto input = prefix + "needle" + QString(150, 'x');
            const folimere::SearchEntry entry{QUuid::createUuid(), "Title", input, {}, {}};
            const auto hit = folimere::searchScenes({entry}, "needle").first();
            QVERIFY2(hit.excerpt.startsWith(QString::fromUtf8("…") + cluster),
                     "The excerpt must include the base/surrogate preceding its nominal start.");
            folimere::Character character;
            character.name = "Name";
            character.notes = input;
            QCOMPARE(folimere::searchCharacters({character}, "needle").first().excerpt, hit.excerpt);
        }
        const auto input = "needle" + QString(123, 'x') + emoji + "after";
        const folimere::SearchEntry entry{QUuid::createUuid(), "Title", input, {}, {}};
        QVERIFY(folimere::searchScenes({entry}, "needle").first().excerpt.endsWith(emoji));
    }
};
QTEST_GUILESS_MAIN(SearchTests)
#include "search_tests.moc"
