#ifndef PEERSWINDOW_H
#define PEERSWINDOW_H

#include <QDialog>
#include <QJsonArray>

class ZeroTierApi;

QT_BEGIN_NAMESPACE
namespace Ui {
class PeersWindow;
}
QT_END_NAMESPACE

class PeersWindow : public QDialog
{
    Q_OBJECT

public:
    explicit PeersWindow(ZeroTierApi *api, QWidget *parent = nullptr);
    ~PeersWindow();

private slots:
    void onPeersReceived(const QJsonArray &peers);
    void onPeerDoubleClicked(int row, int column);
    void refreshPeers();

private:
    Ui::PeersWindow *ui;
    ZeroTierApi *m_api;
    QJsonArray m_peers;
};

#endif // PEERSWINDOW_H
