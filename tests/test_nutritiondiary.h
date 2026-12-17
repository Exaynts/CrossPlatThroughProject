#ifndef TEST_NUTRITIONDIARY_H
#define TEST_NUTRITIONDIARY_H

#include <QObject>
#include <QJsonObject>

class TestNutritionDiary : public QObject
{
    Q_OBJECT
private slots:
    void defaultHasThreeMeals();
    void addAndRemoveMeal();
    void dailyTotal_sumsAllMeals();
    void normStatus_belowNorm();
    void normStatus_inRange();
    void normStatus_aboveNorm();
    void resetDay_clearsAllMeals();
    void json_roundtrip();
};

#endif
