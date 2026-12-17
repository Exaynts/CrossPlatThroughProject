#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>

struct DishInfo {
    QString name;
    double calories;
};

class NetworkManager : public QObject
{
    Q_OBJECT

public:
    explicit NetworkManager(QObject *parent = nullptr);

    // Загрузка справочника блюд с сервера (HTTP GET)
    void loadDishesCatalog(const QString &url);

signals:
    void catalogLoaded(const QList<DishInfo> &dishes);
    void loadError(const QString &error);

private slots:
    void onReplyFinished();

private:
    QNetworkAccessManager *m_networkManager;
};

#endif
