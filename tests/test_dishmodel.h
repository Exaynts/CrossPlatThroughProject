#ifndef TEST_DISHMODEL_H
#define TEST_DISHMODEL_H

#include <QObject>

class TestDishModel : public QObject
{
    Q_OBJECT
private slots:
    void init();
    void cleanup();

    void addDish_increasesRowCount();
    void addDish_storesNameAndCalories();
    void addDish_ignoresEmptyName();
    void addDish_ignoresNegativeCalories();
    void removeDish_decreasesRowCount();
    void clear_resetsToZero();
    void totalCalories_sumsCorrectly();
    void signals_dataChanged_emitted();
};

#endif
