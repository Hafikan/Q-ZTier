#include "networkinfo.h"
#include "ui_networkinfo.h"
#include "zerotierapi.h"
#include "networkscan.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QMessageBox>

NetworkInfo::NetworkInfo(ZeroTierApi *api, const QString &networkId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::NetworkInfo)
    , m_api(api)
    , m_networkId(networkId)
{
    ui->setupUi(this);
    setWindowTitle(tr("Network Info - %1").arg(networkId));

    connect(m_api, &ZeroTierApi::networkInfoReceived, this, &NetworkInfo::onNetworkInfoReceived);
    connect(ui->btnApply, &QPushButton::clicked, this, &NetworkInfo::onApplySettings);
    connect(ui->btnScanNetwork, &QPushButton::clicked, this, &NetworkInfo::onScanNetwork);
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::close);

    m_api->getNetworkInfo(networkId);
}

NetworkInfo::~NetworkInfo()
{
    delete ui;
}

void NetworkInfo::onNetworkInfoReceived(const QJsonObject &info)
{
    if (info["id"].toString() != m_networkId)
        return;

    m_networkData = info;

    ui->lblName->setText(info["name"].toString());
    ui->lblId->setText(info["id"].toString());
    ui->lblStatus->setText(info["status"].toString());
    ui->lblType->setText(info["type"].toString());
    ui->lblMac->setText(info["mac"].toString());
    ui->lblMtu->setText(QString::number(info["mtu"].toInt()));
    ui->lblDevice->setText(info["portDeviceName"].toString());

    QJsonArray addrs = info["assignedAddresses"].toArray();
    QStringList addrList;
    for (const QJsonValue &a : addrs)
        addrList << a.toString();
    ui->lblAddresses->setText(addrList.join("\n"));

    ui->chkAllowDefault->setChecked(info["allowDefault"].toBool());
    ui->chkAllowGlobal->setChecked(info["allowGlobal"].toBool());
    ui->chkAllowManaged->setChecked(info["allowManaged"].toBool());
    ui->chkAllowDNS->setChecked(info["allowDNS"].toBool());

    ui->routesList->clear();
    QJsonArray routes = info["routes"].toArray();
    for (const QJsonValue &r : routes) {
        QJsonObject route = r.toObject();
        QString target = route["target"].toString();
        QString via = route["via"].toString();
        QString text = via.isEmpty() ? target : target + " via " + via;
        ui->routesList->addItem(text);
    }
}

void NetworkInfo::onApplySettings()
{
    QJsonObject config;
    config["allowDefault"] = ui->chkAllowDefault->isChecked();
    config["allowGlobal"] = ui->chkAllowGlobal->isChecked();
    config["allowManaged"] = ui->chkAllowManaged->isChecked();
    config["allowDNS"] = ui->chkAllowDNS->isChecked();
    m_api->setNetworkConfig(m_networkId, config);
}

void NetworkInfo::onScanNetwork()
{
    QJsonArray routes = m_networkData["routes"].toArray();
    QString subnet;
    for (const QJsonValue &r : routes) {
        QJsonObject route = r.toObject();
        if (route["via"].isNull() || route["via"].toString().isEmpty()) {
            subnet = route["target"].toString();
            break;
        }
    }

    if (subnet.isEmpty()) {
        QMessageBox::warning(this, tr("No Route"),
            tr("No managed route found for this network. Cannot determine subnet to scan."));
        return;
    }

    // Extract own IP from assignedAddresses (first IPv4 address without CIDR)
    QString ownIp;
    QJsonArray addrs = m_networkData["assignedAddresses"].toArray();
    for (const QJsonValue &a : addrs) {
        QString addr = a.toString();
        if (addr.contains('.')) { // IPv4
            ownIp = addr.split('/').first();
            break;
        }
    }

    auto *scan = new NetworkScan(subnet, ownIp, this);
    scan->setAttribute(Qt::WA_DeleteOnClose);
    scan->exec();
}
