#include "test_diarydatabase.h"
#include "diarymanager.h"
#include "diarydatabase.h"
#include "diarystorage.h"
#include <QDate>
#include <QFile>
#include <QTest>

static QString tempDbPath()
{
    return QDir::tempPath() + "/test_diary_" +
           QString::number(QDateTime::currentMSecsSinceEpoch()) + ".db";
}

void TestDiaryDatabase::saveLoad_roundtrip()
{
    const QString path = tempDbPath();

    DiaryManager original;
    original.setUserName("Сидоров");
    QDate d = QDate(2026, 12, 18);
    NutritionDiary *diary = original.getDiary(d);
    diary->setMinNorm(1700);
    diary->setMaxNorm(2300);
    diary->mealAt(0)->addDish("Каша", 250);
    diary->mealAt(1)->addDish("Суп", 400);
    diary->addMeal("Перекус")->addDish("Фрукт", 80);

    QVERIFY(DiaryDatabase::save(original, path));

    DiaryManager restored;
    QVERIFY(DiaryDatabase::load(restored, path));

    QCOMPARE(restored.userName(), QString("Сидоров"));
    QVERIFY(restored.hasRecords(d));
    NutritionDiary *r = restored.getDiary(d);
    QCOMPARE(r->minNorm(), 1700.0);
    QCOMPARE(r->maxNorm(), 2300.0);
    QCOMPARE(r->dailyTotal(), 730.0);
    QCOMPARE(r->mealCount(), 4);

    QFile::remove(path);
}

void TestDiaryDatabase::saveLoad_idempotent()
{
    // Два сохранения подряд не должны дублировать данные
    const QString path = tempDbPath();

    DiaryManager m;
    QDate d = QDate(2026, 1, 1);
    m.getDiary(d)->mealAt(0)->addDish("A", 100);
    DiaryDatabase::save(m, path);
    DiaryDatabase::save(m, path);

    DiaryManager r;
    DiaryDatabase::load(r, path);
    QCOMPARE(r.getDiary(d)->dailyTotal(), 100.0);

    QFile::remove(path);
}

void TestDiaryDatabase::migrateFromJsonIfEmpty()
{
    const QString dbPath = tempDbPath();
    const QString jsonPath = QDir::tempPath() + "/test_migrate.json";
    QFile::remove(dbPath);
    QFile::remove(jsonPath);

    // 1. Создаём JSON с данными
    DiaryManager src;
    src.setUserName("Мигрант");
    QDate d = QDate(2026, 3, 3);
    src.getDiary(d)->mealAt(0)->addDish("Мигрированное блюдо", 500);
    QVERIFY(DiaryStorage::save(src, jsonPath));

    // 2. Миграция: пустая БД + существующий JSON
    DiaryManager target;
    bool migrated = DiaryDatabase::migrateFromJsonIfEmpty(target, dbPath, jsonPath);
    QVERIFY(migrated);
    QCOMPARE(target.userName(), QString("Мигрант"));
    QVERIFY(target.hasRecords(d));

    // 3. Повторный вызов — миграция не должна срабатывать (БД уже не пуста)
    DiaryManager target2;
    bool migratedAgain = DiaryDatabase::migrateFromJsonIfEmpty(target2, dbPath, jsonPath);
    QVERIFY(!migratedAgain);

    QFile::remove(dbPath);
    QFile::remove(jsonPath);
}
