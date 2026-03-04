#include "zerotierapi.h"

#include <QFile>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>

ZeroTierApi::ZeroTierApi(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
    , m_baseUrl("http://localhost:9993")
{
    readAuthToken();
}

bool ZeroTierApi::isAuthenticated() const
{
    return !m_authToken.isEmpty();
}

QString ZeroTierApi::authError() const
{
    return m_authError;
}

bool ZeroTierApi::readAuthToken()
{
    QFile file("/var/lib/zerotier-one/authtoken.secret");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_authError = tr("Cannot read auth token: %1\n"
                         "Try running with sudo or add your user to the zerotier-one group.")
                          .arg(file.errorString());
        return false;
    }
    m_authToken = QString::fromUtf8(file.readAll()).trimmed();
    file.close();
    return true;
}

void ZeroTierApi::sendGet(const QString &endpoint, std::function<void(const QByteArray &)> callback)
{
    QNetworkRequest request(QUrl(m_baseUrl + endpoint));
    request.setRawHeader("X-ZT1-Auth", m_authToken.toUtf8());

    QNetworkReply *reply = m_manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit apiError(reply->errorString());
            return;
        }
        callback(reply->readAll());
    });
}

void ZeroTierApi::sendPost(const QString &endpoint, const QByteArray &body,
                           std::function<void(const QByteArray &)> callback)
{
    QNetworkRequest request(QUrl(m_baseUrl + endpoint));
    request.setRawHeader("X-ZT1-Auth", m_authToken.toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_manager->post(request, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit apiError(reply->errorString());
            return;
        }
        callback(reply->readAll());
    });
}

void ZeroTierApi::sendDelete(const QString &endpoint, std::function<void(const QByteArray &)> callback)
{
    QNetworkRequest request(QUrl(m_baseUrl + endpoint));
    request.setRawHeader("X-ZT1-Auth", m_authToken.toUtf8());

    QNetworkReply *reply = m_manager->deleteResource(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit apiError(reply->errorString());
            return;
        }
        callback(reply->readAll());
    });
}

void ZeroTierApi::getStatus()
{
    sendGet("/status", [this](const QByteArray &data) {
        QJsonObject obj = QJsonDocument::fromJson(data).object();
        emit statusReceived(obj);
    });
}

void ZeroTierApi::getNetworks()
{
    sendGet("/network", [this](const QByteArray &data) {
        QJsonArray arr = QJsonDocument::fromJson(data).array();
        emit networksReceived(arr);
    });
}

void ZeroTierApi::getNetworkInfo(const QString &networkId)
{
    sendGet("/network/" + networkId, [this](const QByteArray &data) {
        QJsonObject obj = QJsonDocument::fromJson(data).object();
        emit networkInfoReceived(obj);
    });
}

void ZeroTierApi::joinNetwork(const QString &networkId)
{
    sendPost("/network/" + networkId, "{}", [this, networkId](const QByteArray &) {
        emit networkJoined(networkId, true);
    });
}

void ZeroTierApi::leaveNetwork(const QString &networkId)
{
    sendDelete("/network/" + networkId, [this, networkId](const QByteArray &) {
        emit networkLeft(networkId, true);
    });
}

void ZeroTierApi::setNetworkConfig(const QString &networkId, const QJsonObject &config)
{
    QByteArray body = QJsonDocument(config).toJson(QJsonDocument::Compact);
    sendPost("/network/" + networkId, body, [this, networkId](const QByteArray &) {
        emit networkConfigSet(networkId, true);
    });
}

void ZeroTierApi::getPeers()
{
    sendGet("/peer", [this](const QByteArray &data) {
        QJsonArray arr = QJsonDocument::fromJson(data).array();
        emit peersReceived(arr);
    });
}
