#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonArray>
#include <QTimer>

class ZeroTierApi;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Navigation
    void showNetworksPage();
    void showPeersPage();
    void showAboutPage();

    // Networks
    void refreshNetworks();
    void onNetworksReceived(const QJsonArray &networks);
    void onJoinNetwork();
    void onLeaveNetwork();
    void onShowNetworkInfo();
    void onNetworkDoubleClicked(int row, int column);

    // Peers
    void refreshPeers();
    void onPeersReceived(const QJsonArray &peers);
    void onPeerDoubleClicked(int row, int column);

    // About
    void onStatusReceived(const QJsonObject &status);

    // Service
    void onToggleService();
    void checkServiceStatus();

    // Error
    void onApiError(const QString &error);

private:
    QString selectedNetworkId() const;

    Ui::MainWindow *ui;
    ZeroTierApi *m_api;
    QTimer *m_refreshTimer;
    QTimer *m_serviceTimer;
    QJsonArray m_peers;
    bool m_serviceRunning = false;
};

#endif // MAINWINDOW_H
