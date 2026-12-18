#include "test_dishmodel.h"
#include "dishmodel.h"
#include <QSignalSpy>
#include <QTest>

void TestDishModel::init() {}
void TestDishModel::cleanup() {}

void TestDishModel::addDish_increasesRowCount()
{
    DishModel m;
    QCOMPARE(m.rowCount(), 0);
    m.addDish("Борщ", 120);
    QCOMPARE(m.rowCount(), 1);
    m.addDish("Хлеб", 80);
    QCOMPARE(m.rowCount(), 2);
}

void TestDishModel::addDish_storesNameAndCalories()
{
    DishModel m;
    m.addDish("Каша", 250);
    QModelIndex idx = m.index(0, 0);
    QCOMPARE(m.data(idx, DishModel::NameRole).toString(), QString("Каша"));
    QCOMPARE(m.data(idx, DishModel::CaloriesRole).toDouble(), 250.0);
}

void TestDishModel::addDish_ignoresEmptyName()
{
    DishModel m;
    m.addDish("", 100);
    QCOMPARE(m.rowCount(), 0);
}

void TestDishModel::addDish_ignoresNegativeCalories()
{
    DishModel m;
    m.addDish("Суп", -50);
    QCOMPARE(m.rowCount(), 0);
}

void TestDishModel::removeDish_decreasesRowCount()
{
    DishModel m;
    m.addDish("A", 10);
    m.addDish("B", 20);
    m.removeDish(0);
    QCOMPARE(m.rowCount(), 1);
    QCOMPARE(m.data(m.index(0, 0), DishModel::NameRole).toString(), QString("B"));
}

void TestDishModel::clear_resetsToZero()
{
    DishModel m;
    m.addDish("A", 10);
    m.addDish("B", 20);
    m.clear();
    QCOMPARE(m.rowCount(), 0);
    QCOMPARE(m.totalCalories(), 0.0);
}

void TestDishModel::totalCalories_sumsCorrectly()
{
    DishModel m;
    m.addDish("A", 100);
    m.addDish("B", 250.5);
    m.addDish("C", 49.5);
    QCOMPARE(m.totalCalories(), 400.0);
}

void TestDishModel::signals_dataChanged_emitted()
{
    DishModel m;
    QSignalSpy rowsInsertedSpy(&m, &QAbstractItemModel::rowsInserted);
    QSignalSpy dataChangedSpy(&m, &QAbstractItemModel::dataChanged);

    m.addDish("X", 50);

    // addDish эмитит rowsInserted, а не dataChanged
    QCOMPARE(rowsInsertedSpy.count(), 1);
    // dataChanged не эмитится при добавлении новой строки
    QCOMPARE(dataChangedSpy.count(), 0);
}
