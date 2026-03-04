#ifndef NETWORKINFO_H
#define NETWORKINFO_H

#include <QDialog>
#include <QJsonObject>

class ZeroTierApi;

QT_BEGIN_NAMESPACE
namespace Ui {
class NetworkInfo;
}
QT_END_NAMESPACE

class NetworkInfo : public QDialog
{
    Q_OBJECT

public:
    explicit NetworkInfo(ZeroTierApi *api, const QString &networkId, QWidget *parent = nullptr);
    ~NetworkInfo();

private slots:
    void onNetworkInfoReceived(const QJsonObject &info);
    void onApplySettings();
    void onScanNetwork();

private:
    Ui::NetworkInfo *ui;
    ZeroTierApi *m_api;
    QString m_networkId;
    QJsonObject m_networkData;
};

#endif // NETWORKINFO_H
