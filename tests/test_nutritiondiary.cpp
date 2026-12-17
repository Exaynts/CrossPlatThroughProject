#include "test_nutritiondiary.h"
#include "nutritiondiary.h"
#include <QTest>

void TestNutritionDiary::defaultHasThreeMeals()
{
    NutritionDiary d;
    QCOMPARE(d.mealCount(), 3);
    QCOMPARE(d.mealAt(0)->name(), QString("Завтрак"));
    QCOMPARE(d.mealAt(1)->name(), QString("Обед"));
    QCOMPARE(d.mealAt(2)->name(), QString("Ужин"));
}

void TestNutritionDiary::addAndRemoveMeal()
{
    NutritionDiary d;
    Meal *snack = d.addMeal("Перекус");
    QCOMPARE(d.mealCount(), 4);
    d.removeMeal(snack);
    QCOMPARE(d.mealCount(), 3);
}

void TestNutritionDiary::dailyTotal_sumsAllMeals()
{
    NutritionDiary d;
    d.mealAt(0)->addDish("Каша", 200);
    d.mealAt(1)->addDish("Суп", 300);
    d.mealAt(2)->addDish("Салат", 100);
    QCOMPARE(d.dailyTotal(), 600.0);
}

void TestNutritionDiary::normStatus_belowNorm()
{
    NutritionDiary d;
    d.setMinNorm(1500);
    d.setMinNorm(1500); // idempotent
    d.setMaxNorm(2500);
    d.mealAt(0)->addDish("Яблоко", 100);
    QCOMPARE(d.normStatus(), NutritionDiary::BelowNorm);
}

void TestNutritionDiary::normStatus_inRange()
{
    NutritionDiary d;
    d.setMinNorm(1500);
    d.setMaxNorm(2500);
    d.mealAt(0)->addDish("Большой обед", 2000);
    QCOMPARE(d.normStatus(), NutritionDiary::InRange);
}

void TestNutritionDiary::normStatus_aboveNorm()
{
    NutritionDiary d;
    d.setMinNorm(1500);
    d.setMaxNorm(2500);
    d.mealAt(0)->addDish("Праздник", 3000);
    QCOMPARE(d.normStatus(), NutritionDiary::AboveNorm);
}

void TestNutritionDiary::resetDay_clearsAllMeals()
{
    NutritionDiary d;
    d.mealAt(0)->addDish("A", 100);
    d.mealAt(1)->addDish("B", 200);
    d.resetDay();
    QCOMPARE(d.dailyTotal(), 0.0);
    // Приёмы пищи остались, но блюда очищены
    QCOMPARE(d.mealCount(), 3);
}

void TestNutritionDiary::json_roundtrip()
{
    NutritionDiary original;
    original.setMinNorm(1600);
    original.setMaxNorm(2400);
    original.mealAt(0)->addDish("Каша", 200);
    original.mealAt(1)->addDish("Суп", 400);
    original.addMeal("Перекус")->addDish("Фрукт", 80);

    QJsonObject json = original.toJson();
    NutritionDiary restored;
    restored.fromJson(json);

    QCOMPARE(restored.minNorm(), 1600.0);
    QCOMPARE(restored.maxNorm(), 2400.0);
    QCOMPARE(restored.mealCount(), 4);
    QCOMPARE(restored.dailyTotal(), 680.0);
}
