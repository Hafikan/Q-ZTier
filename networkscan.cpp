#include "networkscan.h"
#include "ui_networkscan.h"

#include <QMessageBox>
#include <QTableWidgetItem>

NetworkScan::NetworkScan(const QString &subnet, const QString &ownAddress, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::NetworkScan)
    , m_ownAddress(ownAddress)
{
    ui->setupUi(this);
    setWindowTitle(tr("Network Scan - %1").arg(subnet));

    ui->lblSubnet->setText(subnet);
    ui->resultsTable->horizontalHeader()->setStretchLastSection(true);
    ui->resultsTable->setColumnWidth(0, 130);
    ui->resultsTable->setColumnWidth(1, 80);
    ui->resultsTable->setSortingEnabled(false);

    connect(ui->btnScan, &QPushButton::clicked, this, &NetworkScan::onScanClicked);
    connect(ui->btnStop, &QPushButton::clicked, this, &NetworkScan::onStopClicked);
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::close);
}

NetworkScan::~NetworkScan()
{
    onStopClicked();
    delete ui;
}

void NetworkScan::parseCidr(const QString &cidr, QHostAddress &network, int &prefix)
{
    QStringList parts = cidr.split('/');
    network = QHostAddress(parts.at(0));
    prefix = parts.size() > 1 ? parts.at(1).toInt() : 24;
}

QList<QHostAddress> NetworkScan::enumerateHosts(const QHostAddress &network, int prefix)
{
    QList<QHostAddress> hosts;
    quint32 netAddr = network.toIPv4Address();
    quint32 mask = 0xFFFFFFFF << (32 - prefix);
    quint32 base = netAddr & mask;
    quint32 count = ~mask; // broadcast - base

    // Skip network address (i=0) and broadcast (i=count)
    for (quint32 i = 1; i < count; ++i)
        hosts.append(QHostAddress(base + i));

    return hosts;
}

void NetworkScan::onScanClicked()
{
    QString cidr = ui->lblSubnet->text();
    QHostAddress network;
    int prefix = 0;
    parseCidr(cidr, network, prefix);

    if (network.protocol() != QAbstractSocket::IPv4Protocol) {
        QMessageBox::warning(this, tr("Unsupported"), tr("Only IPv4 subnets are supported."));
        return;
    }

    if (prefix < 20) {
        QMessageBox::warning(this, tr("Subnet Too Large"),
            tr("Subnets larger than /20 (4094 hosts) are not supported."));
        return;
    }

    m_hosts = enumerateHosts(network, prefix);
    if (m_hosts.isEmpty()) {
        QMessageBox::warning(this, tr("No Hosts"), tr("No hosts to scan in this subnet."));
        return;
    }

    // Reset state
    m_nextIndex = 0;
    m_completed = 0;
    m_onlineCount = 0;
    m_active = 0;
    m_scanning = true;

    ui->resultsTable->setSortingEnabled(false);
    ui->resultsTable->setRowCount(0);
    ui->progressBar->setMaximum(m_hosts.size());
    ui->progressBar->setValue(0);
    ui->btnScan->setEnabled(false);
    ui->btnStop->setEnabled(true);

    updateStatus();
    launchNextPings();
}

void NetworkScan::onStopClicked()
{
    m_scanning = false;
    ui->btnStop->setEnabled(false);
    ui->btnScan->setEnabled(true);

    // Kill active processes
    for (auto it = m_processIpMap.begin(); it != m_processIpMap.end(); ++it) {
        QProcess *proc = it.key();
        proc->kill();
        proc->deleteLater();
    }
    m_processIpMap.clear();
    m_active = 0;

    updateStatus();
}

void NetworkScan::launchNextPings()
{
    while (m_scanning && m_active < MAX_CONCURRENT && m_nextIndex < m_hosts.size()) {
        QString ip = m_hosts.at(m_nextIndex).toString();
        ++m_nextIndex;

        auto *proc = new QProcess(this);
        m_processIpMap.insert(proc, ip);
        ++m_active;

        connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, &NetworkScan::onPingFinished);

        proc->start("ping", {"-c", "1", "-W", "1", ip});
    }
}

void NetworkScan::onPingFinished(int exitCode, QProcess::ExitStatus /*exitStatus*/)
{
    auto *proc = qobject_cast<QProcess*>(sender());
    if (!proc)
        return;

    QString ip = m_processIpMap.take(proc);
    proc->deleteLater();
    --m_active;
    ++m_completed;

    bool online = (exitCode == 0);

    if (online) {
        ++m_onlineCount;

        // Check if it's our own address
        if (ip == m_ownAddress) {
            addResult(ip, true, tr("(you)"));
        } else {
            // Start reverse DNS lookup
            int lookupId = QHostInfo::lookupHost(ip, this, SLOT(onHostLookedUp(QHostInfo)));
            m_dnsLookupMap.insert(lookupId, ip);
            addResult(ip, true, tr("resolving..."));
        }
    }

    ui->progressBar->setValue(m_completed);
    updateStatus();

    if (m_scanning)
        launchNextPings();

    if (m_completed == m_hosts.size()) {
        m_scanning = false;
        ui->btnStop->setEnabled(false);
        ui->btnScan->setEnabled(true);
        ui->resultsTable->setSortingEnabled(true);
        updateStatus();
    }
}

void NetworkScan::onHostLookedUp(const QHostInfo &hostInfo)
{
    QString ip = m_dnsLookupMap.take(hostInfo.lookupId());
    if (ip.isEmpty())
        return;

    QString hostname;
    if (hostInfo.error() == QHostInfo::NoError)
        hostname = hostInfo.hostName();
    else
        hostname = QString();

    // Don't overwrite if the hostname is just the IP itself
    if (hostname == ip)
        hostname.clear();

    // Find the row for this IP and update hostname
    for (int row = 0; row < ui->resultsTable->rowCount(); ++row) {
        if (ui->resultsTable->item(row, 0)->text() == ip) {
            ui->resultsTable->item(row, 2)->setText(hostname);
            break;
        }
    }
}

void NetworkScan::updateStatus()
{
    if (!m_scanning && m_completed == 0) {
        ui->lblStatus->setText(tr("Ready"));
    } else if (m_scanning) {
        ui->lblStatus->setText(tr("Scanning... %1/%2 complete, %3 online")
            .arg(m_completed).arg(m_hosts.size()).arg(m_onlineCount));
    } else {
        ui->lblStatus->setText(tr("Done. %1/%2 scanned, %3 online")
            .arg(m_completed).arg(m_hosts.size()).arg(m_onlineCount));
    }
}

void NetworkScan::addResult(const QString &ip, bool online, const QString &hostname)
{
    int row = ui->resultsTable->rowCount();
    ui->resultsTable->insertRow(row);

    // IP column - use a sortable item that sorts by the raw IP numeric value
    auto *ipItem = new QTableWidgetItem(ip);
    // Store numeric IP for proper sorting
    QHostAddress addr(ip);
    ipItem->setData(Qt::UserRole, addr.toIPv4Address());
    ui->resultsTable->setItem(row, 0, ipItem);

    // Status column
    auto *statusItem = new QTableWidgetItem(online ? tr("Online") : tr("Offline"));
    QColor color = online ? QColor("#2ecc71") : QColor("#cc575d");
    statusItem->setForeground(color);
    statusItem->setData(Qt::UserRole, online ? 1 : 0);
    ui->resultsTable->setItem(row, 1, statusItem);

    // Hostname column
    auto *hostItem = new QTableWidgetItem(hostname);
    ui->resultsTable->setItem(row, 2, hostItem);
}
