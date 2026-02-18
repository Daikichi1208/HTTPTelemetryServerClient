#include "clientsession.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>
#include "jsonframer.h"

ClientSession::ClientSession(QTcpSocket* socket, QObject* parent)
    : QObject{parent},
    socket_(socket) {
    Q_ASSERT(socket_ != nullptr);

    ip_ = socket_->peerAddress().toString();

    socket_->setParent(this);

    connect(socket_, &QTcpSocket::readyRead,
            this, &ClientSession::OnReadyRead);

    connect(socket_, &QTcpSocket::disconnected,
            this, &ClientSession::OnDisconnected);

    connect(socket_, &QTcpSocket::errorOccurred,
            this, &ClientSession::OnError);
}

void ClientSession::SendJson(const QJsonObject& obj) {
    if(!socket_ || socket_->state() != QAbstractSocket::ConnectedState) {
        emit Error(this, "SendJson: socket not connected");
        return;
    }

    const QByteArray frame = JsonFramer::Encode(obj);
    const qint64 written = socket_->write(frame);

    if (written < 0) {
        emit Error(this, "SendJson: write failed: " + socket_->errorString());
    }
}

void ClientSession::OnReadyRead() {
    if (!socket_) return;

    buffer_.append(socket_->readAll());

    bool ok = true;
    const QList<QJsonObject> messages = JsonFramer::Decode(&buffer_, &ok);
    if(!ok) {
        emit Error(this, "OnReadyRead: bad frame/json received");
    }

    for(const QJsonObject& obj : messages) {
        emit JsonReceived(this, obj);
    }
}

void ClientSession::OnDisconnected() {
    emit Disconnected(this);
}

void ClientSession::OnError(QAbstractSocket::SocketError) {
    if(!socket_) {
        emit Error(this, "Socket error: unknown (socket is null)");
        return;
    }
    emit Error(this, socket_->errorString());
}
