#include "joinnetwork.h"
#include "ui_joinnetwork.h"
#include "zerotierapi.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStandardPaths>

JoinNetwork::JoinNetwork(ZeroTierApi *api, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::JoinNetwork)
    , m_api(api)
{
    ui->setupUi(this);

    connect(ui->btnJoin, &QPushButton::clicked, this, &JoinNetwork::onJoin);
    connect(ui->btnJoinSelected, &QPushButton::clicked, this, &JoinNetwork::onJoinSelected);
    connect(ui->btnRemoveHistory, &QPushButton::clicked, this, &JoinNetwork::onRemoveHistory);
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::close);

    connect(ui->historyList, &QListWidget::itemDoubleClicked, this, &JoinNetwork::onJoinSelected);

    loadHistory();
}

JoinNetwork::~JoinNetwork()
{
    delete ui;
}

bool JoinNetwork::isValidNetworkId(const QString &id) const
{
    static QRegularExpression re("^[0-9a-fA-F]{16}$");
    return re.match(id).hasMatch();
}

QString JoinNetwork::historyFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/network_history.json";
}

void JoinNetwork::loadHistory()
{
    ui->historyList->clear();
    QFile file(historyFilePath());
    if (file.open(QIODevice::ReadOnly)) {
        m_history = QJsonDocument::fromJson(file.readAll()).array();
        file.close();
    }
    for (const QJsonValue &val : std::as_const(m_history)) {
        ui->historyList->addItem(val.toString());
    }
}

void JoinNetwork::saveHistory()
{
    QFile file(historyFilePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(m_history).toJson());
        file.close();
    }
}

void JoinNetwork::addToHistory(const QString &networkId)
{
    // Remove if already exists, then prepend
    QJsonArray newArr;
    newArr.append(networkId);
    for (const QJsonValue &val : std::as_const(m_history)) {
        if (val.toString() != networkId)
            newArr.append(val);
    }
    m_history = newArr;
    saveHistory();
    loadHistory();
}

void JoinNetwork::onJoin()
{
    QString id = ui->editNetworkId->text().trimmed();
    if (!isValidNetworkId(id)) {
        QMessageBox::warning(this, tr("Invalid ID"),
                             tr("Network ID must be exactly 16 hexadecimal characters."));
        return;
    }
    m_api->joinNetwork(id);
    addToHistory(id);
    QMessageBox::information(this, tr("Join Network"), tr("Join request sent for %1").arg(id));
}

void JoinNetwork::onJoinSelected()
{
    auto *item = ui->historyList->currentItem();
    if (!item) return;
    QString id = item->text();
    m_api->joinNetwork(id);
    addToHistory(id);
    QMessageBox::information(this, tr("Join Network"), tr("Join request sent for %1").arg(id));
}

void JoinNetwork::onRemoveHistory()
{
    int row = ui->historyList->currentRow();
    if (row < 0) return;
    m_history.removeAt(row);
    saveHistory();
    loadHistory();
}
