#include "aboutdialog.h"
#include "ui_aboutdialog.h"
#include "zerotierapi.h"

#include <QJsonObject>

AboutDialog::AboutDialog(ZeroTierApi *api, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AboutDialog)
    , m_api(api)
{
    ui->setupUi(this);

    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::close);
    connect(m_api, &ZeroTierApi::statusReceived, this, &AboutDialog::onStatusReceived);

    m_api->getStatus();
}

AboutDialog::~AboutDialog()
{
    delete ui;
}

void AboutDialog::onStatusReceived(const QJsonObject &status)
{
    ui->lblNodeAddress->setText(status["address"].toString());
    ui->lblNodeVersion->setText(status["version"].toString());

    bool online = status["online"].toBool();
    ui->lblNodeStatus->setText(online ? tr("Online") : tr("Offline"));
    ui->lblNodeStatus->setStyleSheet(online ? "color: green; font-weight: bold;"
                                            : "color: red; font-weight: bold;");
}
