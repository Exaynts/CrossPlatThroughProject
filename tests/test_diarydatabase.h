#ifndef TEST_DIARYDATABASE_H
#define TEST_DIARYDATABASE_H

#include <QObject>

class TestDiaryDatabase : public QObject
{
    Q_OBJECT
private slots:
    void saveLoad_roundtrip();
    void saveLoad_idempotent();
    void migrateFromJsonIfEmpty();
};

#endif
