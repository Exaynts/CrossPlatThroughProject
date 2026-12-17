#include "test_meal.h"
#include "meal.h"
#include <QSignalSpy>
#include <QTest>

void TestMeal::creation_setsName()
{
    Meal meal("Завтрак");
    QCOMPARE(meal.name(), QString("Завтрак"));
    QCOMPARE(meal.totalCalories(), 0.0);
}

void TestMeal::addDish_updatesTotal()
{
    Meal meal("Обед");
    meal.addDish("Суп", 200);
    meal.addDish("Хлеб", 100);
    QCOMPARE(meal.totalCalories(), 300.0);
}

void TestMeal::totalChanged_signal_emitted()
{
    Meal meal("Ужин");
    QSignalSpy spy(&meal, &Meal::totalChanged);
    meal.addDish("Каша", 150);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toDouble(), 150.0);
}

void TestMeal::clear_resetsTotal()
{
    Meal meal("Полдник");
    meal.addDish("Чай", 0);
    meal.addDish("Печенье", 120);
    meal.clear();
    QCOMPARE(meal.totalCalories(), 0.0);
}

void TestMeal::json_roundtrip()
{
    Meal original("Завтрак");
    original.addDish("Овсянка", 150);
    original.addDish("Молоко", 80);

    QJsonObject json = original.toJson();
    Meal restored("");
    restored.fromJson(json);

    QCOMPARE(restored.name(), QString("Завтрак"));
    QCOMPARE(restored.totalCalories(), 230.0);
    QCOMPARE(restored.model()->rowCount(), 2);
}
