#ifndef TEST_DIARYSTORAGE_H
#define TEST_DIARYSTORAGE_H

#include <QObject>

class TestDiaryStorage : public QObject
{
    Q_OBJECT
private slots:
    void saveLoad_roundtrip();
    void saveLoad_preservesUserName();
    void saveLoad_preservesNorms();
};

#endif
