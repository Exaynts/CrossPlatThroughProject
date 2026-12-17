#include "diarydatabase.h"
#include "diarymanager.h"
#include "nutritiondiary.h"
#include "meal.h"
#include "dishmodel.h"
#include "diarystorage.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QStandardPaths>

static const QString kConnName = QStringLiteral("DiarySqlite");

QString DiaryDatabase::defaultFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::currentPath();
    QDir().mkpath(dir);
    return dir + "/diary_history.db";
}

// ---------------------------------------------------------------------------
// Создание соединения + схемы. Возвращает true, если БД готова к работе.
// ---------------------------------------------------------------------------
bool DiaryDatabase::ensureSchema(const QString &filePath)
{
    if (QSqlDatabase::contains(kConnName))
        QSqlDatabase::removeDatabase(kConnName);

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnName);
    db.setDatabaseName(filePath);

    if (!db.open()) {
        qWarning() << "[DB] Не удалось открыть БД:" << db.lastError().text();
        return false;
    }

    // SQLite по умолчанию НЕ включает внешние ключи — включаем явно,
    // иначе ON DELETE CASCADE молча игнорируется.
    QSqlQuery pragma(db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));

    QSqlQuery q(db);
    const QStringList ddl = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS profile ("
            " id INTEGER PRIMARY KEY CHECK (id = 1),"
            " user_name TEXT NOT NULL DEFAULT '' );"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS diary_day ("
            " id INTEGER PRIMARY KEY,"
            " date TEXT UNIQUE NOT NULL,"
            " min_norm REAL NOT NULL DEFAULT 1500,"
            " max_norm REAL NOT NULL DEFAULT 2500 );"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS meal ("
            " id INTEGER PRIMARY KEY,"
            " day_id INTEGER NOT NULL REFERENCES diary_day(id) ON DELETE CASCADE,"
            " name TEXT NOT NULL,"
            " sort_order INTEGER NOT NULL DEFAULT 0 );"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS dish ("
            " id INTEGER PRIMARY KEY,"
            " meal_id INTEGER NOT NULL REFERENCES meal(id) ON DELETE CASCADE,"

            " name TEXT NOT NULL,"
            " calories REAL NOT NULL DEFAULT 0 );"),
    };
    for (const QString &sql : ddl) {
        if (!q.exec(sql)) {
            qWarning() << "[DB] DDL error:" << q.lastError().text() << "\n" << sql;
            return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// СОХРАНЕНИЕ: сериализуем весь DiaryManager в БД (полная перезапись).
// ---------------------------------------------------------------------------
bool DiaryDatabase::save(const DiaryManager &manager, const QString &filePath)
{
    const QString path = filePath.isEmpty() ? defaultFilePath() : filePath;

    // Блок scope: все QSqlQuery умрут ДО removeDatabase (иначе Qt ругается).
    bool ok = false;
    {
        if (!ensureSchema(path)) return false;

        QSqlDatabase db = QSqlDatabase::database(kConnName);
        if (!db.transaction()) {
            qWarning() << "[DB] Не удалось начать транзакцию:" << db.lastError().text();
            return false;
        }

        // 1. Профиль (одна строка id=1).
        QString name = manager.userName();
        if (name.isNull()) name.clear();          // null-QString -> пустая (но не NULL) строка

        QSqlQuery prof(db);
        prof.prepare(QStringLiteral(
            "INSERT INTO profile (id, user_name) VALUES (1, COALESCE(:name, '')) "
            "ON CONFLICT(id) DO UPDATE SET user_name = COALESCE(excluded.user_name, '');"));
        prof.bindValue(QStringLiteral(":name"), name);
        if (!prof.exec()) { qWarning() << "[DB] profile:" << prof.lastError().text(); db.rollback(); return false; }

        // 2. Чистим старые дни (CASCADE сам удалит meals и dishes).
        QSqlQuery del(db);
        if (!del.exec(QStringLiteral("DELETE FROM diary_day;"))) {
            qWarning() << "[DB] clear days:" << del.lastError().text(); db.rollback(); return false;
        }

        // 3. Вставляем дни -> приёмы пищи -> блюда.
        QSqlQuery insDay(db);
        insDay.prepare(QStringLiteral(
            "INSERT INTO diary_day (date, min_norm, max_norm) VALUES (:date, :min, :max);"));
        QSqlQuery insMeal(db);
        insMeal.prepare(QStringLiteral(
            "INSERT INTO meal (day_id, name, sort_order) VALUES (:day, :name, :ord);"));
        QSqlQuery insDish(db);
        insDish.prepare(QStringLiteral(
            "INSERT INTO dish (meal_id, name, calories) VALUES (:meal, :name, :cal);"));

        for (auto it = manager.allDiaries().begin(); it != manager.allDiaries().end(); ++it) {
            const QDate date = it.key();
            NutritionDiary *diary = it.value();

            insDay.bindValue(QStringLiteral(":date"), date.toString(Qt::ISODate));
            insDay.bindValue(QStringLiteral(":min"), diary->minNorm());
            insDay.bindValue(QStringLiteral(":max"), diary->maxNorm());
            if (!insDay.exec()) { qWarning() << "[DB] day:" << insDay.lastError().text(); db.rollback(); return false; }
            const int dayId = insDay.lastInsertId().toInt();

            int mealOrder = 0;
            for (Meal *meal : diary->meals()) {
                insMeal.bindValue(QStringLiteral(":day"), dayId);
                insMeal.bindValue(QStringLiteral(":name"), meal->name());
                insMeal.bindValue(QStringLiteral(":ord"), mealOrder++);
                if (!insMeal.exec()) { qWarning() << "[DB] meal:" << insMeal.lastError().text(); db.rollback(); return false; }
                const int mealId = insMeal.lastInsertId().toInt();

                DishModel *model = meal->model();
                for (int i = 0; i < model->rowCount(); ++i) {
                    const QModelIndex idx = model->index(i, 0);
                    insDish.bindValue(QStringLiteral(":meal"), mealId);
                    insDish.bindValue(QStringLiteral(":name"), model->data(idx, DishModel::NameRole).toString());
                    insDish.bindValue(QStringLiteral(":cal"),  model->data(idx, DishModel::CaloriesRole).toDouble());
                    if (!insDish.exec()) { qWarning() << "[DB] dish:" << insDish.lastError().text(); db.rollback(); return false; }
                }
            }
        }

        if (!db.commit()) { qWarning() << "[DB] commit:" << db.lastError().text(); db.rollback(); return false; }
        ok = true;
    } // QSqlQuery-деструкторы уже отработали
    QSqlDatabase::removeDatabase(kConnName);

    if (ok) qDebug() << "[DB] Сохранено в" << path;
    return ok;
}

// ---------------------------------------------------------------------------
// ЗАГРУЗКА: читаем БД и наполняем DiaryManager.
// ---------------------------------------------------------------------------
bool DiaryDatabase::load(DiaryManager &manager, const QString &filePath)
{
    const QString path = filePath.isEmpty() ? defaultFilePath() : filePath;
    if (!QFile::exists(path)) return false;

    bool ok = false;
    {
        if (!ensureSchema(path)) return false;
        QSqlDatabase db = QSqlDatabase::database(kConnName);

        // Профиль.
        QSqlQuery prof(db);
        if (prof.exec(QStringLiteral("SELECT user_name FROM profile WHERE id = 1;")) && prof.next())
            manager.setUserName(prof.value(0).toString());

        // Есть ли вообще дни?
        QSqlQuery cnt(db);
        cnt.exec(QStringLiteral("SELECT COUNT(*) FROM diary_day;"));
        if (!cnt.next() || cnt.value(0).toInt() == 0) { ok = false; }
        else {
            QSqlQuery days(db);
            days.prepare(QStringLiteral("SELECT id, date, min_norm, max_norm FROM diary_day ORDER BY date;"));
            if (!days.exec()) { qWarning() << "[DB] days:" << days.lastError().text(); return false; }

            while (days.next()) {
                const int   dayId = days.value(0).toInt();
                const QDate date  = QDate::fromString(days.value(1).toString(), Qt::ISODate);
                if (!date.isValid()) continue;

                NutritionDiary *diary = manager.getDiary(date);
                // getDiary создаёт 3 стандартных приёма пищи — чистим, чтобы не было дублей.
                diary->clearAllMeals();
                diary->setMinNorm(days.value(2).toDouble());
                diary->setMaxNorm(days.value(3).toDouble());

                QSqlQuery meals(db);
                meals.prepare(QStringLiteral("SELECT id, name FROM meal WHERE day_id = :d ORDER BY sort_order;"));
                meals.bindValue(QStringLiteral(":d"), dayId);
                if (!meals.exec()) continue;

                while (meals.next()) {
                    const int   mealId = meals.value(0).toInt();
                    Meal *meal = diary->addMeal(meals.value(1).toString());

                    QSqlQuery dishes(db);
                    dishes.prepare(QStringLiteral("SELECT name, calories FROM dish WHERE meal_id = :m;"));
                    dishes.bindValue(QStringLiteral(":m"), mealId);
                    if (!dishes.exec()) continue;
                    while (dishes.next())
                        meal->addDish(dishes.value(0).toString(), dishes.value(1).toDouble());
                }
            }
            ok = true;
        }
    }
    QSqlDatabase::removeDatabase(kConnName);

    if (ok) qDebug() << "[DB] Загружено из" << path;
    return ok;
}

// ---------------------------------------------------------------------------
// МИГРАЦИЯ JSON -> SQLite (один раз при первом запуске с БД).
// ---------------------------------------------------------------------------
bool DiaryDatabase::migrateFromJsonIfEmpty(DiaryManager &manager,
                                           const QString &dbPath,
                                           const QString &jsonPath)
{
    const QString db = dbPath.isEmpty() ? defaultFilePath() : dbPath;

    // Если в БД уже есть дни — миграция не нужна.
    if (QFile::exists(db)) {
        if (load(manager, db)) return false; // уже есть данные
    }

    const QString json = jsonPath.isEmpty() ? DiaryStorage::defaultFilePath() : jsonPath;
    if (!QFile::exists(json)) return false;  // нечего мигрировать

    qDebug() << "[DB] Пустая БД + найден JSON -> миграция";
    if (!DiaryStorage::load(manager, json)) return false; // читаем JSON в память
    return save(manager, db);                              // перекладываем в SQLite
}
