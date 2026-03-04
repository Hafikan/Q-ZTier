#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "zerotierapi.h"
#include "joinnetwork.h"
#include "networkinfo.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QMessageBox>
#include <QProcess>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_api(new ZeroTierApi(this))
    , m_refreshTimer(new QTimer(this))
    , m_serviceTimer(new QTimer(this))
{
    ui->setupUi(this);
    setWindowTitle("Q-ZTier");
    resize(850, 550);

    // --- Table setup ---
    ui->networkTable->horizontalHeader()->setStretchLastSection(true);
    ui->networkTable->setColumnWidth(0, 160);
    ui->networkTable->setColumnWidth(1, 140);
    ui->networkTable->setColumnWidth(2, 80);
    ui->networkTable->setColumnWidth(3, 70);

    ui->peersTable->horizontalHeader()->setStretchLastSection(true);
    ui->peersTable->setColumnWidth(0, 140);
    ui->peersTable->setColumnWidth(1, 100);
    ui->peersTable->setColumnWidth(2, 80);

    // --- Sidebar navigation ---
    connect(ui->btnPageNetworks, &QPushButton::clicked, this, &MainWindow::showNetworksPage);
    connect(ui->btnPagePeers, &QPushButton::clicked, this, &MainWindow::showPeersPage);
    connect(ui->btnPageAbout, &QPushButton::clicked, this, &MainWindow::showAboutPage);

    // --- Networks page ---
    connect(ui->btnRefresh, &QPushButton::clicked, this, &MainWindow::refreshNetworks);
    connect(ui->btnJoinNetwork, &QPushButton::clicked, this, &MainWindow::onJoinNetwork);
    connect(ui->btnLeave, &QPushButton::clicked, this, &MainWindow::onLeaveNetwork);
    connect(ui->btnNetworkInfo, &QPushButton::clicked, this, &MainWindow::onShowNetworkInfo);
    connect(ui->networkTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onNetworkDoubleClicked);

    // --- Peers page ---
    connect(ui->btnRefreshPeers, &QPushButton::clicked, this, &MainWindow::refreshPeers);
    connect(ui->peersTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onPeerDoubleClicked);

    // --- Service ---
    connect(ui->btnToggleService, &QPushButton::clicked, this, &MainWindow::onToggleService);

    // --- API signals ---
    connect(m_api, &ZeroTierApi::networksReceived, this, &MainWindow::onNetworksReceived);
    connect(m_api, &ZeroTierApi::peersReceived, this, &MainWindow::onPeersReceived);
    connect(m_api, &ZeroTierApi::statusReceived, this, &MainWindow::onStatusReceived);
    connect(m_api, &ZeroTierApi::apiError, this, &MainWindow::onApiError);
    connect(m_api, &ZeroTierApi::networkLeft, this, [this](const QString &, bool ok) {
        if (ok) refreshNetworks();
    });
    connect(m_api, &ZeroTierApi::networkJoined, this, [this](const QString &, bool ok) {
        if (ok) refreshNetworks();
    });

    // --- Timers ---
    connect(m_refreshTimer, &QTimer::timeout, this, &MainWindow::refreshNetworks);
    m_refreshTimer->start(10000);

    connect(m_serviceTimer, &QTimer::timeout, this, &MainWindow::checkServiceStatus);
    m_serviceTimer->start(5000);

    // --- Initial load ---
    ui->stackedWidget->setCurrentIndex(0);

    if (!m_api->isAuthenticated()) {
        QMessageBox::warning(this, tr("Authentication Error"), m_api->authError());
    } else {
        refreshNetworks();
        m_api->getStatus();
    }
    checkServiceStatus();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---- Navigation ----

void MainWindow::showNetworksPage()
{
    ui->stackedWidget->setCurrentIndex(0);
    refreshNetworks();
}

void MainWindow::showPeersPage()
{
    ui->stackedWidget->setCurrentIndex(1);
    refreshPeers();
}

void MainWindow::showAboutPage()
{
    ui->stackedWidget->setCurrentIndex(2);
    m_api->getStatus();
}

// ---- Networks ----

QString MainWindow::selectedNetworkId() const
{
    int row = ui->networkTable->currentRow();
    if (row < 0) return {};
    return ui->networkTable->item(row, 0)->text();
}

void MainWindow::refreshNetworks()
{
    if (m_api->isAuthenticated())
        m_api->getNetworks();
}

void MainWindow::onNetworksReceived(const QJsonArray &networks)
{
    ui->networkTable->setRowCount(0);

    for (const QJsonValue &val : networks) {
        QJsonObject net = val.toObject();
        int row = ui->networkTable->rowCount();
        ui->networkTable->insertRow(row);

        ui->networkTable->setItem(row, 0, new QTableWidgetItem(net["id"].toString()));
        ui->networkTable->setItem(row, 1, new QTableWidgetItem(net["name"].toString()));
        ui->networkTable->setItem(row, 2, new QTableWidgetItem(net["status"].toString()));
        ui->networkTable->setItem(row, 3, new QTableWidgetItem(net["type"].toString()));

        QJsonArray addrs = net["assignedAddresses"].toArray();
        QStringList addrList;
        for (const QJsonValue &a : addrs)
            addrList << a.toString();
        ui->networkTable->setItem(row, 4, new QTableWidgetItem(addrList.join(", ")));
    }
}

void MainWindow::onJoinNetwork()
{
    JoinNetwork dialog(m_api, this);
    dialog.exec();
}

void MainWindow::onLeaveNetwork()
{
    QString id = selectedNetworkId();
    if (id.isEmpty()) {
        QMessageBox::information(this, tr("Leave Network"), tr("Please select a network first."));
        return;
    }
    if (QMessageBox::question(this, tr("Leave Network"), tr("Leave network %1?").arg(id)) == QMessageBox::Yes)
        m_api->leaveNetwork(id);
}

void MainWindow::onShowNetworkInfo()
{
    QString id = selectedNetworkId();
    if (id.isEmpty()) {
        QMessageBox::information(this, tr("Network Info"), tr("Please select a network first."));
        return;
    }
    NetworkInfo dialog(m_api, id, this);
    dialog.exec();
}

void MainWindow::onNetworkDoubleClicked(int row, int)
{
    QString id = ui->networkTable->item(row, 0)->text();
    NetworkInfo dialog(m_api, id, this);
    dialog.exec();
}

// ---- Peers ----

void MainWindow::refreshPeers()
{
    if (m_api->isAuthenticated())
        m_api->getPeers();
}

void MainWindow::onPeersReceived(const QJsonArray &peers)
{
    m_peers = peers;
    ui->peersTable->setRowCount(0);

    for (const QJsonValue &val : peers) {
        QJsonObject peer = val.toObject();
        int row = ui->peersTable->rowCount();
        ui->peersTable->insertRow(row);

        ui->peersTable->setItem(row, 0, new QTableWidgetItem(peer["address"].toString()));

        QString version;
        int major = peer["versionMajor"].toInt(-1);
        if (major >= 0)
            version = QString("%1.%2.%3").arg(major).arg(peer["versionMinor"].toInt()).arg(peer["versionRev"].toInt());
        ui->peersTable->setItem(row, 1, new QTableWidgetItem(version));
        ui->peersTable->setItem(row, 2, new QTableWidgetItem(peer["role"].toString()));
        ui->peersTable->setItem(row, 3, new QTableWidgetItem(QString::number(peer["latency"].toInt())));
    }
}

void MainWindow::onPeerDoubleClicked(int row, int)
{
    if (row < 0 || row >= m_peers.size()) return;

    QJsonObject peer = m_peers[row].toObject();
    QJsonArray paths = peer["paths"].toArray();

    ui->pathsList->clear();
    for (const QJsonValue &p : paths) {
        QJsonObject path = p.toObject();
        QString text = QString("%1 (active: %2, preferred: %3)")
                           .arg(path["address"].toString())
                           .arg(path["active"].toBool() ? "yes" : "no")
                           .arg(path["preferred"].toBool() ? "yes" : "no");
        ui->pathsList->addItem(text);
    }
    if (paths.isEmpty())
        ui->pathsList->addItem(tr("No paths available"));
}

// ---- About ----

void MainWindow::onStatusReceived(const QJsonObject &status)
{
    QString nodeAddr = status["address"].toString();
    ui->lblNodeId->setText(QString("Node: %1").arg(nodeAddr.left(10)));
    ui->lblNodeAddress->setText(nodeAddr);
    ui->lblNodeVersion->setText(status["version"].toString());

    bool online = status["online"].toBool();
    ui->lblNodeOnline->setText(online ? tr("Online") : tr("Offline"));
    ui->lblNodeOnline->setStyleSheet(online ? "color: #2ecc71; font-weight: bold;"
                                            : "color: #cc575d; font-weight: bold;");
}

// ---- Service ----

void MainWindow::onToggleService()
{
    QString action = m_serviceRunning ? "stop" : "start";
    auto *proc = new QProcess(this);
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
                proc->deleteLater();
                if (exitCode != 0)
                    QMessageBox::warning(this, tr("Service Error"),
                                         tr("Failed to toggle service. Try with appropriate permissions."));
                checkServiceStatus();
            });
    proc->start("systemctl", {action, "zerotier-one"});
}

void MainWindow::checkServiceStatus()
{
    auto *proc = new QProcess(this);
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
                QString output = proc->readAllStandardOutput();
                proc->deleteLater();
                m_serviceRunning = output.contains("ActiveState=active");
                if (m_serviceRunning) {
                    ui->lblServiceStatus->setText(tr("Service: Running"));
                    ui->lblServiceStatus->setStyleSheet("color: #2ecc71; font-weight: bold;");
                    ui->btnToggleService->setText(tr("Stop Service"));
                } else {
                    ui->lblServiceStatus->setText(tr("Service: Stopped"));
                    ui->lblServiceStatus->setStyleSheet("color: #cc575d; font-weight: bold;");
                    ui->btnToggleService->setText(tr("Start Service"));
                }
            });
    proc->start("systemctl", {"show", "zerotier-one", "--property=ActiveState"});
}

// ---- Error ----

void MainWindow::onApiError(const QString &error)
{
    statusBar()->showMessage(tr("API Error: %1").arg(error), 5000);
}
