#include "serverworker.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonObject>

namespace {
QString NowIsoUtc() {
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

QString SafeClientId(const ClientSession* s){
    const QString id = s ? s->client_id() : QString();
    return id.isEmpty() ? QStringLiteral("unknown") : id;
}
}

ServerWorker::ServerWorker(QObject* parent)
    : QObject{parent} {
}

void ServerWorker::StartListen(quint16 port) {
    if (!server_) {
        server_ = new QTcpServer(this);
        connect(server_, &QTcpServer::newConnection, this, &ServerWorker::OnNewConnection);
    }

    if(!server_->listen(QHostAddress::AnyIPv4, port)){
        emit Log("Listen failed: " + server_->errorString());
        return;
    }

    emit Log(QString("Listening on port %1").arg(port));
}

void ServerWorker::StopListen() {
    for(ClientSession* s : sessions_) {
        if(!s) continue;
        s->deleteLater();
    }
    sessions_.clear();

    if(server_->isListening()) {
        server_->close();
    }

    emit Log("Server stopped");
}

void ServerWorker::SendStartToAll() {
    QJsonObject cmd;
    cmd["type"] = "Command";
    cmd["name"] = "Start";

    for (ClientSession* s : sessions_) {
        if(s) s->SendJson(cmd);
    }

    emit Log("Send Command(Start) to all clients");
}

void ServerWorker::SendStopToAll() {
    QJsonObject cmd;
    cmd["type"] = "Command";
    cmd["name"] = "Stop";

    for (ClientSession* s : sessions_) {
        if (s) s->SendJson(cmd);
    }

    emit Log("Send Command(Stop) to all clients");
}

void ServerWorker::UpdateThresholds(Thresholds t) {
    thresholds_ = t;
    emit Log(QString("Thresholds updated: cpu>%1 lat>%2ms loss>%3")
             .arg(thresholds_.cpu_usage_crit)
             .arg(thresholds_.latency_crit, 0, 'f', 1)
             .arg(thresholds_.packet_loss_crit, 0, 'f', 3));

    for (ClientSession* s : sessions_) {
        if (s) SendConfig(s);
    }
}

void ServerWorker::OnNewConnection() {
    while (server_->hasPendingConnections()) {
        QTcpSocket* sock = server_->nextPendingConnection();
        if (!sock) continue;

        ClientSession* session = new ClientSession(sock);
        session->moveToThread(thread());

        sessions_.append(session);

        connect(session, &ClientSession::JsonReceived,
                this, &ServerWorker::OnJson);
        connect(session, &ClientSession::Disconnected,
                this, &ServerWorker::OnDisc);
        connect(session, &ClientSession::Error,
                this, &ServerWorker::OnErr);

        emit Log("Client connected, ip="+session->ip());
    }
}

void ServerWorker::OnJson(ClientSession* session, QJsonObject obj) {
    if (!session) return;

    const QString type = obj.value("type").toString();

    if(type == "Hello") {
        const QString cid = obj.value("client_id").toString().trimmed();
        if(!cid.isEmpty()) {}

        const QString finalId = cid.isEmpty() ? QStringLiteral("unknown") : cid;

        QJsonObject ack;
        ack["type"] = "HelloAck";
        ack["ok"] = true;
        ack["assigned_id"] = finalId;
        session->SendJson(ack);
        session->SetClientId(finalId);

        SendConfig(session);

        emit ClientUp(finalId, session->ip());
        emit Log("Hello from client_id=" + finalId + " ip=" + session->ip());

        return;
    }

    const QString cid = SafeClientId(session);
    const QString timeIso = NowIsoUtc();

    if (type == "NetworkMetrics") {
        const double bandwidth = obj.value("bandwidth").toDouble();
        const double latency = obj.value("latency").toDouble();
        const double loss = obj.value("packet_loss").toDouble();

        const QString content = QString("bandwidth=%1 Mbps, latency=%2 ms, loss=%3")
                                    .arg(bandwidth, 0, 'f', 2)
                                    .arg(latency, 0, 'f', 2)
                                    .arg(loss, 0, 'f', 5);

        emit DataUp(cid, type, content, timeIso);

        if (latency > thresholds_.latency_crit || loss > thresholds_.packet_loss_crit) {
            QJsonObject cfg;
            cfg["type"] = "Config";
            cfg["warn_logs_enabled"] = true;
            cfg["reason"] = "network_threshold_exceeded";
            session->SendJson(cfg);

            emit Log(QString("WARN client=%1 network threshold exceeded: %2").arg(cid, content));
        }

        return;
    }

    if(type == "DeviceStatus") {
        const double uptime = obj.value("uptime").toDouble();
        const int cpu = obj.value("cpu_usage").toInt();
        const int mem = obj.value("memory_usage").toInt();

        const QString content =
            QString("uptime=%1s, cpu=%2%%, mem=%3%%")
                                    .arg(uptime,0,'f',0)
                                    .arg(cpu)
                                    .arg(mem);

        emit DataUp(cid, type, content, timeIso);

        if(cpu > thresholds_.cpu_usage_crit) {
            QJsonObject cfg;
            cfg["type"] = "Config";
            cfg["warn_logs_enabled"] = true;
            cfg["reason"] = "cpu_threshold_exceeded";
            session->SendJson(cfg);

            emit Log(QString("WARN client=%1 cpu threshold exceeded: %2").arg(cid, content));
        }

        return;
    }

    if (type == "Log") {
        const QString msg = obj.value("message").toString();
        const QString sev = obj.value("severity").toString();
        const QString content = QString("[%1] %2").arg(sev,msg);

        emit DataUp(cid, type, content, timeIso);
        return;
    }

    emit Log(QString("Unknown message type from clien=%1: %2").arg(cid, type));

    QJsonObject nack;
    nack["type"] = "Error";
    nack["message"] = "Unknown message type: " + type;
    session->SendJson(nack);
}

void ServerWorker::OnDisc(ClientSession* session) {
    if (!session) return;

    const QString cid = SafeClientId(session);
    emit Log("Client disconnected: " + cid);
    emit ClientDown(cid);

    sessions_.removeOne(session);
    session->deleteLater();
}

void ServerWorker::OnErr(ClientSession* session, QString message) {
    const QString cid = SafeClientId(session);
    emit Log(QString("Socket error client=%1: %2").arg(cid,message));
}

void ServerWorker::SendConfig(ClientSession* session) {
    if (!session) return;

    QJsonObject cfg;
    cfg["type"] = "Config";

    cfg["cpu_usage_crit"] = thresholds_.cpu_usage_crit;
    cfg["latency_crit"] = thresholds_.latency_crit;
    cfg["packet_loss_crit"] = thresholds_.packet_loss_crit;

    cfg["warn_logs_enabled"] = false;

    session->SendJson(cfg);

    emit Log("Config sent to ip=" + session->ip());
}
