#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H

#include <QDialog>

class ZeroTierApi;

QT_BEGIN_NAMESPACE
namespace Ui {
class AboutDialog;
}
QT_END_NAMESPACE

class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(ZeroTierApi *api, QWidget *parent = nullptr);
    ~AboutDialog();

private slots:
    void onStatusReceived(const QJsonObject &status);

private:
    Ui::AboutDialog *ui;
    ZeroTierApi *m_api;
};

#endif // ABOUTDIALOG_H
