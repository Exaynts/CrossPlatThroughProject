#include <QApplication>
#include <QTest>

#include "test_dishmodel.h"
#include "test_meal.h"
#include "test_nutritiondiary.h"
#include "test_diarymanager.h"
#include "test_diarystorage.h"
#include "test_diarydatabase.h"
#include "test_diarydatabase.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    int status = 0;

    auto run = [&](QObject *test) {
        status |= QTest::qExec(test, argc, argv);
        delete test;
    };

    run(new TestDishModel);
    run(new TestMeal);
    run(new TestNutritionDiary);
    run(new TestDiaryManager);
    run(new TestDiaryStorage);
    run(new TestDiaryDatabase);

    return status;
}
