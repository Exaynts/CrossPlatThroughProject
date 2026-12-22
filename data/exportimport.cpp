#include "exportimport.h"
#include "diarymanager.h"
#include "nutritiondiary.h"
#include "meal.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QXmlStreamWriter>
#include <QXmlStreamReader>
#include <QDate>
#include <QDebug>

// ─────────────────────────────────────────────────────────────────────────────
// Экспорт в JSON
// ─────────────────────────────────────────────────────────────────────────────
bool ExportImport::exportToJson(const DiaryManager &manager, const QString &filePath)
{
    QJsonObject root;
    root["version"] = "1.0";
    root["userName"] = manager.userName();

    QJsonArray daysArr;
    for (const QDate &date : manager.datesWithRecords()) {
        NutritionDiary *diary = manager.allDiaries().value(date, nullptr);
        if (!diary) continue;

        QJsonObject dayObj;
        dayObj["date"] = date.toString(Qt::ISODate);
        dayObj["minNorm"] = diary->minNorm();
        dayObj["maxNorm"] = diary->maxNorm();

        QJsonArray mealsArr;
        for (Meal *meal : diary->meals()) {
            QJsonObject mealObj;
            mealObj["name"] = meal->name();

            QJsonArray dishesArr;
            DishModel *model = meal->model();
            for (int i = 0; i < model->rowCount(); ++i) {
                QModelIndex idx = model->index(i, 0);
                QJsonObject dishObj;
                dishObj["name"] = model->data(idx, DishModel::NameRole).toString();
                dishObj["calories"] = model->data(idx, DishModel::CaloriesRole).toDouble();
                dishesArr.append(dishObj);
            }
            mealObj["dishes"] = dishesArr;
            mealsArr.append(mealObj);
        }
        dayObj["meals"] = mealsArr;
        daysArr.append(dayObj);
    }
    root["days"] = daysArr;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[EXPORT] Не удалось открыть для записи:" << filePath;
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();

    qDebug() << "[EXPORT] JSON экспортирован в" << filePath
             << "(" << daysArr.size() << "дней)";
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Экспорт в XML
// ─────────────────────────────────────────────────────────────────────────────
bool ExportImport::exportToXml(const DiaryManager &manager, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[EXPORT] Не удалось открыть для записи:" << filePath;
        return false;
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement("diary");
    xml.writeAttribute("version", "1.0");

    xml.writeStartElement("profile");
    xml.writeAttribute("userName", manager.userName());
    xml.writeEndElement();

    for (const QDate &date : manager.datesWithRecords()) {
        NutritionDiary *diary = manager.allDiaries().value(date, nullptr);
        if (!diary) continue;

        xml.writeStartElement("day");
        xml.writeAttribute("date", date.toString(Qt::ISODate));
        xml.writeAttribute("minNorm", QString::number(diary->minNorm()));
        xml.writeAttribute("maxNorm", QString::number(diary->maxNorm()));

        for (Meal *meal : diary->meals()) {
            xml.writeStartElement("meal");
            xml.writeAttribute("name", meal->name());

            DishModel *model = meal->model();
            for (int i = 0; i < model->rowCount(); ++i) {
                QModelIndex idx = model->index(i, 0);
                xml.writeStartElement("dish");
                xml.writeAttribute("name", model->data(idx, DishModel::NameRole).toString());
                xml.writeAttribute("calories",
                                   QString::number(model->data(idx, DishModel::CaloriesRole).toDouble()));
                xml.writeEndElement();
            }
            xml.writeEndElement(); // meal
        }
        xml.writeEndElement(); // day
    }

    xml.writeEndElement(); // diary
    xml.writeEndDocument();
    file.close();

    qDebug() << "[EXPORT] XML экспортирован в" << filePath;
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Импорт из JSON (полная замена)
// ─────────────────────────────────────────────────────────────────────────────
bool ExportImport::importFromJson(DiaryManager &manager, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[IMPORT] Не удалось открыть:" << filePath;
        return false;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    file.close();

    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "[IMPORT] Ошибка парсинга JSON:" << err.errorString();
        return false;
    }

    QJsonObject root = doc.object();
    manager.clear();
    manager.setUserName(root["userName"].toString());

    for (const QJsonValue &dayVal : root["days"].toArray()) {
        QJsonObject dayObj = dayVal.toObject();
        QDate date = QDate::fromString(dayObj["date"].toString(), Qt::ISODate);
        if (!date.isValid()) continue;

        NutritionDiary *diary = manager.getDiary(date);
        diary->setMinNorm(dayObj["minNorm"].toDouble());
        diary->setMaxNorm(dayObj["maxNorm"].toDouble());

        // Убираем дефолтные приёмы пищи, чтобы не было дублей
        for (Meal *m : diary->meals()) {
            diary->removeMeal(m);
        }

        for (const QJsonValue &mealVal : dayObj["meals"].toArray()) {
            QJsonObject mealObj = mealVal.toObject();
            Meal *meal = diary->addMeal(mealObj["name"].toString());
            for (const QJsonValue &dishVal : mealObj["dishes"].toArray()) {
                QJsonObject dishObj = dishVal.toObject();
                meal->addDish(dishObj["name"].toString(),
                              dishObj["calories"].toDouble());
            }
        }
    }

    qDebug() << "[IMPORT] JSON импортирован из" << filePath
             << "(" << manager.datesWithRecords().size() << "дней)";
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Импорт из XML (полная замена)
// ─────────────────────────────────────────────────────────────────────────────
bool ExportImport::importFromXml(DiaryManager &manager, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[IMPORT] Не удалось открыть:" << filePath;
        return false;
    }

    QXmlStreamReader xml(&file);
    manager.clear();

    NutritionDiary *currentDiary = nullptr;
    Meal *currentMeal = nullptr;
    bool hadError = false;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();
        if (token != QXmlStreamReader::StartElement) continue;

        const QString name = xml.name().toString();
        const QXmlStreamAttributes attrs = xml.attributes();

        if (name == "profile") {
            manager.setUserName(attrs.value("userName").toString());
        }
        else if (name == "day") {
            QDate date = QDate::fromString(attrs.value("date").toString(), Qt::ISODate);
            if (!date.isValid()) continue;
            currentDiary = manager.getDiary(date);
            currentDiary->setMinNorm(attrs.value("minNorm").toDouble());
            currentDiary->setMaxNorm(attrs.value("maxNorm").toDouble());
            for (Meal *m : currentDiary->meals()) {
                currentDiary->removeMeal(m);
            }
        }
        else if (name == "meal" && currentDiary) {
            currentMeal = currentDiary->addMeal(attrs.value("name").toString());
        }
        else if (name == "dish" && currentMeal) {
            currentMeal->addDish(attrs.value("name").toString(),
                                 attrs.value("calories").toDouble());
        }
    }

    if (xml.hasError()) {
        qWarning() << "[IMPORT] Ошибка парсинга XML:" << xml.errorString();
        hadError = true;
    }
    file.close();

    qDebug() << "[IMPORT] XML импортирован из" << filePath
             << "(" << manager.datesWithRecords().size() << "дней)";
    return !hadError;
}
