#ifndef EXPORTIMPORT_H
#define EXPORTIMPORT_H

#include <QString>

class DiaryManager;

// Отдельная функция пользователя: экспорт/импорт в произвольный файл.
// Не путать с внутренним бэкендом DiaryStorage (diary_history.json).
// Ходит только по публичному API моделей → JSON и XML используют один обход,
// roundtrip гарантирован.
class ExportImport
{
public:
    static bool exportToJson(const DiaryManager &manager, const QString &filePath);
    static bool exportToXml(const DiaryManager &manager, const QString &filePath);

    static bool importFromJson(DiaryManager &manager, const QString &filePath);
    static bool importFromXml(DiaryManager &manager, const QString &filePath);

private:
    ExportImport() = default;
};

#endif
