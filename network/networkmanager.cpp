#include "networkmanager.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
}

void NetworkManager::loadDishesCatalog(const QString &url)
{
    QNetworkRequest request(QUrl(url));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, true);

    QNetworkReply *reply = m_networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, &NetworkManager::onReplyFinished);

    qDebug() << "[NETWORK] Загрузка справочника блюд:" << url;
}

void NetworkManager::onReplyFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (doc.isArray()) {
            QList<DishInfo> dishes;
            QJsonArray arr = doc.array();
            for (const QJsonValue &val : arr) {
                QJsonObject obj = val.toObject();
                DishInfo dish;
                dish.name = obj["name"].toString();
                dish.calories = obj["calories"].toDouble();
                if (!dish.name.isEmpty() && dish.calories > 0) {
                    dishes.append(dish);
                }
            }
            qDebug() << "[NETWORK] Загружено блюд:" << dishes.size();
            emit catalogLoaded(dishes);
        } else {
            emit loadError("Неверный формат JSON");
        }
    } else {
        emit loadError(reply->errorString());
    }

    reply->deleteLater();
}
