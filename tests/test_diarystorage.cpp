#include "test_diarystorage.h"
#include "diarymanager.h"
#include "diarystorage.h"
#include <QDate>
#include <QFile>
#include <QTest>

void TestDiaryStorage::saveLoad_roundtrip()
{
    const QString path = QDir::tempPath() + "/test_diary.json";
    QFile::remove(path);

    DiaryManager original;
    original.setUserName("Тест");
    QDate d = QDate(2026, 12, 18);
    NutritionDiary *diary = original.getDiary(d);
    diary->setMinNorm(1700);
    diary->setMaxNorm(2300);
    diary->mealAt(0)->addDish("Каша", 250);
    diary->mealAt(1)->addDish("Суп", 400);

    QVERIFY(DiaryStorage::save(original, path));

    DiaryManager restored;
    QVERIFY(DiaryStorage::load(restored, path));

    QCOMPARE(restored.userName(), QString("Тест"));
    QVERIFY(restored.hasRecords(d));
    NutritionDiary *r = restored.getDiary(d);
    QCOMPARE(r->minNorm(), 1700.0);
    QCOMPARE(r->maxNorm(), 2300.0);
    QCOMPARE(r->dailyTotal(), 650.0);

    QFile::remove(path);
}

void TestDiaryStorage::saveLoad_preservesUserName()
{
    const QString path = QDir::tempPath() + "/test_user.json";
    QFile::remove(path);

    DiaryManager m;
    m.setUserName("Петров");
    DiaryStorage::save(m, path);

    DiaryManager m2;
    DiaryStorage::load(m2, path);
    QCOMPARE(m2.userName(), QString("Петров"));

    QFile::remove(path);
}

void TestDiaryStorage::saveLoad_preservesNorms()
{
    const QString path = QDir::tempPath() + "/test_norms.json";
    QFile::remove(path);

    DiaryManager m;
    QDate d = QDate(2026, 6, 15);
    NutritionDiary *diary = m.getDiary(d);
    diary->setMinNorm(1800);
    diary->setMaxNorm(2600);
    DiaryStorage::save(m, path);

    DiaryManager m2;
    DiaryStorage::load(m2, path);
    NutritionDiary *r = m2.getDiary(d);
    QCOMPARE(r->minNorm(), 1800.0);
    QCOMPARE(r->maxNorm(), 2600.0);

    QFile::remove(path);
}
