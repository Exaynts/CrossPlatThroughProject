#ifndef TEST_DIARYMANAGER_H
#define TEST_DIARYMANAGER_H

#include <QObject>

class TestDiaryManager : public QObject
{
    Q_OBJECT
private slots:
    void getDiary_createsNewOnFirstAccess();
    void getDiary_returnsSameOnSecondAccess();
    void datesWithRecords_listsOnlyFilledDates();
    void hasRecords_trueForFilledDate();
    void userName_roundtrip();
};

#endif
