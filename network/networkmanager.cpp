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
    // FIX: uniform initialization вместо QNetworkRequest request(QUrl(url))
    // чтобы избежать most vexing parse
    const QUrl qurl(url);
    QNetworkRequest request(qurl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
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
            emit loadError(QStringLiteral("Неверный формат JSON"));
        }
    } else {
        emit loadError(reply->errorString());
    }

    reply->deleteLater();
}
