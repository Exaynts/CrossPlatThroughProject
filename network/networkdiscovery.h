#ifndef NETWORKDISCOVERY_H
#define NETWORKDISCOVERY_H

#include <QObject>
#include <QUdpSocket>

class NetworkDiscovery : public QObject
{
    Q_OBJECT

public:
    explicit NetworkDiscovery(QObject *parent = nullptr);

    // Отправить broadcast в локальную сеть
    void discoverDevices();

signals:
    void deviceFound(const QString &deviceId, const QHostAddress &address);

private slots:
    void onReadyRead();

private:
    QUdpSocket *m_socket;
    static constexpr quint16 kPort = 45454;
};

#endif
