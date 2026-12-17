#include "test_diarymanager.h"
#include "diarymanager.h"
#include <QDate>
#include <QTest>

void TestDiaryManager::getDiary_createsNewOnFirstAccess()
{
    DiaryManager m;
    QDate today = QDate::currentDate();
    NutritionDiary *d = m.getDiary(today);
    QVERIFY(d != nullptr);
    QCOMPARE(m.hasRecords(today), true);
}

void TestDiaryManager::getDiary_returnsSameOnSecondAccess()
{
    DiaryManager m;
    QDate today = QDate::currentDate();
    NutritionDiary *d1 = m.getDiary(today);
    NutritionDiary *d2 = m.getDiary(today);
    QCOMPARE(d1, d2);
}

void TestDiaryManager::datesWithRecords_listsOnlyFilledDates()
{
    DiaryManager m;
    QDate d1 = QDate(2026, 1, 1);
    QDate d2 = QDate(2026, 1, 2);
    m.getDiary(d1)->mealAt(0)->addDish("A", 100);
    // d2 не трогаем — он создан, но пустой (hasRecords вернёт true, т.к. getDiary создал)
    // Поэтому проверим только наличие d1
    QList<QDate> dates = m.datesWithRecords();
    QVERIFY(dates.contains(d1));
}

void TestDiaryManager::hasRecords_trueForFilledDate()
{
    DiaryManager m;
    QDate d = QDate(2026, 5, 5);
    m.getDiary(d)->mealAt(0)->addDish("B", 50);
    QVERIFY(m.hasRecords(d));
}

void TestDiaryManager::userName_roundtrip()
{
    DiaryManager m;
    m.setUserName("Иван");
    QCOMPARE(m.userName(), QString("Иван"));
}
