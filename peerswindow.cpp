#include "peerswindow.h"
#include "ui_peerswindow.h"
#include "zerotierapi.h"

#include <QJsonObject>
#include <QJsonArray>

PeersWindow::PeersWindow(ZeroTierApi *api, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PeersWindow)
    , m_api(api)
{
    ui->setupUi(this);

    ui->peersTable->horizontalHeader()->setStretchLastSection(true);
    ui->peersTable->setColumnWidth(0, 150);
    ui->peersTable->setColumnWidth(1, 100);
    ui->peersTable->setColumnWidth(2, 80);

    connect(m_api, &ZeroTierApi::peersReceived, this, &PeersWindow::onPeersReceived);
    connect(ui->peersTable, &QTableWidget::cellDoubleClicked, this, &PeersWindow::onPeerDoubleClicked);
    connect(ui->btnRefresh, &QPushButton::clicked, this, &PeersWindow::refreshPeers);
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::close);

    refreshPeers();
}

PeersWindow::~PeersWindow()
{
    delete ui;
}

void PeersWindow::refreshPeers()
{
    m_api->getPeers();
}

void PeersWindow::onPeersReceived(const QJsonArray &peers)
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
        if (major >= 0) {
            version = QString("%1.%2.%3")
                          .arg(major)
                          .arg(peer["versionMinor"].toInt())
                          .arg(peer["versionRev"].toInt());
        }
        ui->peersTable->setItem(row, 1, new QTableWidgetItem(version));
        ui->peersTable->setItem(row, 2, new QTableWidgetItem(peer["role"].toString()));
        ui->peersTable->setItem(row, 3, new QTableWidgetItem(QString::number(peer["latency"].toInt())));
    }
}

void PeersWindow::onPeerDoubleClicked(int row, int)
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
