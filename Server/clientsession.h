#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QHostAddress>
#include <QJsonObject>

class ClientSession : public QObject
{
    Q_OBJECT
public:
    explicit ClientSession(QTcpSocket* socket, QObject* parent = nullptr);

    QString client_id() const {return client_id_;}
    QString ip() const {return ip_;}

    void SendJson(const QJsonObject& obj);
    void SetClientId(const QString& id) {client_id_ = id; }
signals:
    void JsonReceived(ClientSession* session, QJsonObject obj);
    void Disconnected(ClientSession* session);
    void Error(ClientSession* session, QString message);

private slots:
    void OnReadyRead();
    void OnDisconnected();
    void OnError(QAbstractSocket::SocketError);

private:
    QTcpSocket* socket_;
    QByteArray buffer_;
    QString client_id_;
    QString ip_;
};

#endif // CLIENTSESSION_H
