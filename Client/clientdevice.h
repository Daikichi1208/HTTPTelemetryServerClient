#ifndef CLIENTDEVICE_H
#define CLIENTDEVICE_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QElapsedTimer>
#include <QByteArray>
#include <QJsonObject>

class ClientDevice : public QObject
{
    Q_OBJECT
public:
    explicit ClientDevice(QString client_id, QObject *parent = nullptr);

    void Start();

private slots:
    void TryConnect();
    void OnConnected();
    void OnReadyRead();
    void OnDisconnected();
    void OnError(QAbstractSocket::SocketError);

    void SendNext();

private:
    void SendHello();
    void HandleIncoming(const QJsonObject& obj);

    QJsonObject MakeNetworkMetrics() const;
    QJsonObject MakeDeviceStatus() const;
    QJsonObject MakeLog() const;

    QString RandomText(int len) const;

private:
    QString client_id_;
    QTcpSocket socket_;
    QByteArray buffer_;

    QTimer reconnect_timer_;
    QTimer send_timer_;
    QElapsedTimer uptime_;

    bool hello_acked_ = false;
    bool running_ = false;
    bool warn_logs_enabled_ = false;

    int cpu_usage_crit_ = 85;
    double latency_crit_ = 100.0;
    double packet_loss_crit_ = 0.05;
};

#endif // CLIENTDEVICE_H
