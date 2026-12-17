#ifndef TEST_MEAL_H
#define TEST_MEAL_H

#include <QObject>
#include <QJsonObject>

class TestMeal : public QObject
{
    Q_OBJECT
private slots:
    void creation_setsName();
    void addDish_updatesTotal();
    void totalChanged_signal_emitted();
    void clear_resetsTotal();
    void json_roundtrip();
};

#endif
