#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QTcpServer>
#include <QMap>
#include <QSet>
#include "clientsession.h"

struct Thresholds {
    int cpu_usage_crit = 85;
    double latency_crit = 100.0;
    double packet_loss_crit = 0.05;
};

Q_DECLARE_METATYPE(Thresholds)

class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(QObject *parent = nullptr);

public slots:
    void StartListen(quint16 port = 12345);
    void StopListen();
    void SendStartToAll();
    void SendStopToAll();
    void UpdateThresholds(Thresholds t);

signals:
    void Log(QString text);
    void ClientUp(QString client_id, QString ip);
    void ClientDown(QString client_id);
    void DataUp(QString client_id, QString type, QString content, QString time_ico);

private slots:
    void OnNewConnection();
    void OnJson(ClientSession* session, QJsonObject obj);
    void OnDisc(ClientSession* session);
    void OnErr(ClientSession* session, QString message);

private:
    void SendConfig(ClientSession* session);

    QTcpServer* server_ = nullptr;
    QList<ClientSession*> sessions_;
    QSet<ClientSession*> pending_;
    Thresholds thresholds_;

};

#endif // SERVERWORKER_H
