#ifndef DIARYDATABASE_H
#define DIARYDATABASE_H

#include <QString>

class DiaryManager;

// Бэкенд хранения на SQLite. Повторяет API DiaryStorage,
// поэтому в UI переключение JSON <-> SQLite = одна строка.
class DiaryDatabase
{
public:
    static QString defaultFilePath();

    static bool save(const DiaryManager &manager, const QString &filePath = QString());
    static bool load(DiaryManager &manager, const QString &filePath = QString());

    // Миграция: если в БД пусто, а JSON есть — загружаем JSON в память
    // и перекладываем в БД. Вызывать один раз при старте.
    static bool migrateFromJsonIfEmpty(DiaryManager &manager,
                                       const QString &dbPath = QString(),
                                       const QString &jsonPath = QString());

private:
    static bool ensureSchema(const QString &filePath);
};

#endif // DIARYDATABASE_H
