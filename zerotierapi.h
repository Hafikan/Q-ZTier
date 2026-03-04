#ifndef ZEROTIERAPI_H
#define ZEROTIERAPI_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QJsonArray>

class ZeroTierApi : public QObject
{
    Q_OBJECT

public:
    explicit ZeroTierApi(QObject *parent = nullptr);

    bool isAuthenticated() const;
    QString authError() const;

    void getStatus();
    void getNetworks();
    void getNetworkInfo(const QString &networkId);
    void joinNetwork(const QString &networkId);
    void leaveNetwork(const QString &networkId);
    void setNetworkConfig(const QString &networkId, const QJsonObject &config);
    void getPeers();

signals:
    void statusReceived(const QJsonObject &status);
    void networksReceived(const QJsonArray &networks);
    void networkInfoReceived(const QJsonObject &info);
    void networkJoined(const QString &networkId, bool success);
    void networkLeft(const QString &networkId, bool success);
    void networkConfigSet(const QString &networkId, bool success);
    void peersReceived(const QJsonArray &peers);
    void apiError(const QString &error);

private:
    void sendGet(const QString &endpoint, std::function<void(const QByteArray &)> callback);
    void sendPost(const QString &endpoint, const QByteArray &body, std::function<void(const QByteArray &)> callback);
    void sendDelete(const QString &endpoint, std::function<void(const QByteArray &)> callback);
    bool readAuthToken();

    QNetworkAccessManager *m_manager;
    QString m_authToken;
    QString m_authError;
    QString m_baseUrl;
};

#endif // ZEROTIERAPI_H
