#include "networkdiscovery.h"
#include <QNetworkDatagram>
#include <QDebug>

NetworkDiscovery::NetworkDiscovery(QObject *parent)
    : QObject(parent)
    , m_socket(new QUdpSocket(this))
{
    // Привязываемся к порту для приёма ответов
    if (m_socket->bind(QHostAddress::AnyIPv4, kPort, QUdpSocket::ShareAddress)) {
        connect(m_socket, &QUdpSocket::readyRead, this, &NetworkDiscovery::onReadyRead);
        qDebug() << "[NETWORK] UDP порт" << kPort << "открыт";
    } else {
        qWarning() << "[NETWORK] Не удалось открыть UDP порт:" << m_socket->errorString();
    }
}

void NetworkDiscovery::discoverDevices()
{
    // Отправляем broadcast-запрос
    QByteArray datagram = "NutritionDiary:discover";
    qint64 sent = m_socket->writeDatagram(datagram, QHostAddress::Broadcast, kPort);

    if (sent > 0) {
        qDebug() << "[NETWORK] Broadcast отправлен";
    } else {
        qWarning() << "[NETWORK] Ошибка отправки broadcast:" << m_socket->errorString();
    }
}

void NetworkDiscovery::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram datagram = m_socket->receiveDatagram();
        QByteArray data = datagram.data();
        QHostAddress sender = datagram.senderAddress();

        // Парсим ответ: "NutritionDiary:device:<deviceId>"
        if (data.startsWith("NutritionDiary:device:")) {
            QString deviceId = QString::fromUtf8(data).mid(22); // после "NutritionDiary:device:"
            qDebug() << "[NETWORK] Найдено устройство:" << deviceId << "по адресу" << sender.toString();
            emit deviceFound(deviceId, sender);
        }
    }
}
