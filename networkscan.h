#ifndef NETWORKSCAN_H
#define NETWORKSCAN_H

#include <QDialog>
#include <QProcess>
#include <QHostAddress>
#include <QHostInfo>
#include <QList>

QT_BEGIN_NAMESPACE
namespace Ui {
class NetworkScan;
}
QT_END_NAMESPACE

class NetworkScan : public QDialog
{
    Q_OBJECT

public:
    explicit NetworkScan(const QString &subnet, const QString &ownAddress, QWidget *parent = nullptr);
    ~NetworkScan();

private slots:
    void onScanClicked();
    void onStopClicked();
    void onPingFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onHostLookedUp(const QHostInfo &hostInfo);

private:
    void parseCidr(const QString &cidr, QHostAddress &network, int &prefix);
    QList<QHostAddress> enumerateHosts(const QHostAddress &network, int prefix);
    void launchNextPings();
    void updateStatus();
    void addResult(const QString &ip, bool online, const QString &hostname);

    Ui::NetworkScan *ui;
    QString m_ownAddress;

    QList<QHostAddress> m_hosts;
    int m_nextIndex = 0;
    int m_completed = 0;
    int m_onlineCount = 0;
    bool m_scanning = false;

    static constexpr int MAX_CONCURRENT = 32;
    int m_active = 0;

    QMap<QProcess*, QString> m_processIpMap;
    QMap<int, QString> m_dnsLookupMap; // lookupId -> ip
};

#endif // NETWORKSCAN_H
