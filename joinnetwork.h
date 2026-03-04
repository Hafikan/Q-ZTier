#ifndef JOINNETWORK_H
#define JOINNETWORK_H

#include <QDialog>
#include <QJsonArray>

class ZeroTierApi;

QT_BEGIN_NAMESPACE
namespace Ui {
class JoinNetwork;
}
QT_END_NAMESPACE

class JoinNetwork : public QDialog
{
    Q_OBJECT

public:
    explicit JoinNetwork(ZeroTierApi *api, QWidget *parent = nullptr);
    ~JoinNetwork();

private slots:
    void onJoin();
    void onJoinSelected();
    void onRemoveHistory();

private:
    void loadHistory();
    void saveHistory();
    void addToHistory(const QString &networkId);
    bool isValidNetworkId(const QString &id) const;
    QString historyFilePath() const;

    Ui::JoinNetwork *ui;
    ZeroTierApi *m_api;
    QJsonArray m_history;
};

#endif // JOINNETWORK_H
