#include "clientdevice.h"

#include <QJsonDocument>
#include <QRandomGenerator>
#include <QDateTime>
#include <QDebug>

#include "jsonframer.h"

ClientDevice::ClientDevice(QString client_id, QObject *parent)
    : QObject{parent},
      client_id_(std::move(client_id))
{
    connect(&socket_, &QTcpSocket::connected, this, &ClientDevice::OnConnected);
    connect(&socket_, &QTcpSocket::readyRead, this, &ClientDevice::OnReadyRead);
    connect(&socket_, &QTcpSocket::disconnected, this, &ClientDevice::OnDisconnected);
    connect(&socket_, &QTcpSocket::errorOccurred, this, &ClientDevice::OnError);

    reconnect_timer_.setInterval(5000);
    reconnect_timer_.setSingleShot(false);
    connect(&reconnect_timer_, &QTimer::timeout, this, &ClientDevice::TryConnect);

    send_timer_.setSingleShot(true);
    connect(&send_timer_, &QTimer::timeout, this, &ClientDevice::SendNext);
}

void ClientDevice::Start() {
    uptime_.start();
    TryConnect();
    reconnect_timer_.start();
}

void ClientDevice::TryConnect() {
    if (socket_.state() == QAbstractSocket::ConnectedState ||
        socket_.state() == QAbstractSocket::ConnectingState) {
        return;
    }

    qInfo() << "Connecting to localhost:12345 ...";
    socket_.connectToHost("127.0.0.1", 12345);
}
void ClientDevice::OnConnected() {
    qInfo() << "Connected.";
    buffer_.clear();

    hello_acked_ = false;
    running_ = false;
    warn_logs_enabled_ = false;

    SendHello();
}

void ClientDevice::SendHello() {
    QJsonObject hello;
    hello["type"] = "Hello";
    hello["client_id"] = client_id_;

    socket_.write(JsonFramer::Encode(hello));
    qInfo() << "Hello sent:" << QJsonDocument(hello).toJson(QJsonDocument::Compact);
}

void ClientDevice::OnReadyRead() {
    buffer_.append(socket_.readAll());

    bool ok = true;
    const auto msgs = JsonFramer::Decode(&buffer_, &ok);
    if(!ok) {
        qWarning() << "Bad frame/json received";
    }

    for (const auto& obj : msgs) {
        HandleIncoming(obj);
    }
}

void ClientDevice::HandleIncoming(const QJsonObject& obj) {
    const QString type = obj.value("type").toString();

    if (type == "HelloAck") {
        hello_acked_ = obj.value("ok").toBool(false);
        qInfo() << "HelloAck:" << QJsonDocument(obj).toJson(QJsonDocument::Compact);
        return;
    }

    if (type == "Command") {
        const QString name = obj.value("name").toString();

        qInfo() << "Command:" << name;

        if (name == "Start") {
            if (!hello_acked_) {
                qWarning() << "Start received before HelloAck - ignoring";
                return;
            }
            running_ = true;
            SendNext();
        } else if (name == "Stop") {
            running_ = false;
            send_timer_.stop();
        }
        return;
    }

    if (type == "Config") {
        if (obj.contains("warn_logs_enabled"))
            warn_logs_enabled_ = obj.value("warn_logs_enbaled").toBool(false);

        if (obj.contains("cpu_usage_crit"))
            cpu_usage_crit_ = obj.value("cpu_usage_crit").toInt(cpu_usage_crit_);

        if (obj.contains("latency_crit"))
            latency_crit_ = obj.value("latency_crit").toDouble(latency_crit_);

        if (obj.contains("packet_loss_crit"))
            packet_loss_crit_ = obj.value("packet_loss_crit").toDouble(packet_loss_crit_);

        qInfo() << "Config: " << QJsonDocument(obj).toJson(QJsonDocument::Compact);
        return;
    }

    if (type == "Error") {
        qWarning() << "Server error:" << QJsonDocument(obj).toJson(QJsonDocument::Compact);
        return;
    }

    qInfo() << "Unknown incoming:" << QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

void ClientDevice::SendNext() {
    if (!running_) return;
    if (socket_.state() != QAbstractSocket::ConnectedState) return;

    const int r = QRandomGenerator::global()->bounded(100);
    QJsonObject msg;

    if (r < 40) {
        msg = MakeNetworkMetrics();
    } else if (r < 75) {
        msg = MakeDeviceStatus();
    } else {
        msg = MakeLog();
    }

    socket_.write(JsonFramer::Encode(msg));

    const int delay_ms = QRandomGenerator::global()->bounded(10, 101);
    send_timer_.start(delay_ms);
}

QJsonObject ClientDevice::MakeNetworkMetrics() const {
    QRandomGenerator* rng = QRandomGenerator::global();

    const double bandwidth = 10.0 + rng->generateDouble() * (1000.0 - 10.0);
    const double latency = 1.0 + rng->generateDouble() * (250.0 - 1.0);
    const double loss = rng->generateDouble() * 0.1;

    QJsonObject data;
    data["type"] = "NetworkMetrics";
    data["bandwidth"] = bandwidth;
    data["latency"] = latency;
    data["packet_loss"] = loss;
    return data;
}

QJsonObject ClientDevice::MakeDeviceStatus() const {
    const quint64 up = uptime_.elapsed() / 1000;

    const int cpu = QRandomGenerator::global()->bounded(1, 100);
    const int mem = QRandomGenerator::global()->bounded(1, 100);

    QJsonObject data;
    data["type"] = "DeviceStatus";
    data["uptime"] = static_cast<double>(up);
    data["cpu_usage"] = cpu;
    data["memory_usgae"] = mem;
    return data;
}

QString ClientDevice::RandomText(int len) const {
    static const char alphabet[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.,;:/()[]{}";
    QString text;
    text.reserve(len);
    for (int i = 0; i< len; ++i) {
        const int idx = QRandomGenerator::global()->bounded(int(sizeof(alphabet) - 1));
        text.append(QChar(alphabet[idx]));
    }
    return text;
}

QJsonObject ClientDevice::MakeLog() const {
    int len = 0;
    const int r = QRandomGenerator::global()->bounded(100);

    if (warn_logs_enabled_) {
        if (r < 20) len = QRandomGenerator::global()->bounded(20, 50);
        else if (r < 50) len = QRandomGenerator::global()->bounded(50, 200);
        else len = QRandomGenerator::global()->bounded(200, 600);
    } else {
        if (r < 40) len = QRandomGenerator::global()->bounded(20, 50);
        else if (r < 85) len = QRandomGenerator::global()->bounded(50, 200);
        else len = QRandomGenerator::global()->bounded(200, 600);
    }

    QString sev = "INFO";
    if (warn_logs_enabled_) {
        sev = (QRandomGenerator::global()->bounded(100) < 70) ? "WARN" : "INFO";
    } else {
        const int x = QRandomGenerator::global()->bounded(100);
        sev = (x < 5) ? "ERROR" : ((x < 20) ? "WARN" : "INFO");
    }

    QJsonObject data;
    data["type"] = "Log";
    data["severity"] = sev;
    data["message"] = RandomText(len);
    return data;
}

void ClientDevice::OnDisconnected() {
    qWarning() << "Disconnected. Reconnecting...";
    running_ = false;
    hello_acked_ = false;
    send_timer_.stop();
}

void ClientDevice::OnError(QAbstractSocket::SocketError) {
    qWarning() << "Socket error:" << socket_.errorString();
}
