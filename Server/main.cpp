#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QThread>
#include <QCoreApplication>
#include <QMetaObject>

#include "ServerWorker.h"
#include "ClientModel.h"
#include "DataModel.h"

class LogModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
public:
    explicit LogModel(QObject* parent = nullptr) : QObject(parent) {}

    QString text() const { return text_; }

public slots:
    void append(const QString& line) {
        text_ += line;
        text_ += "\n";
        emit textChanged();
    }
    void clear() {
        text_.clear();
        emit textChanged();
    }

signals:
    void textChanged();
private:
    QString text_;
};

class ServerApi : public QObject {
    Q_OBJECT
public:
    explicit ServerApi(ServerWorker* worker, QObject* parent = nullptr)
        : QObject(parent), worker_(worker) {}

    Q_INVOKABLE void startListen(int port = 12345) {
        if (!worker_) return;
        QMetaObject::invokeMethod(worker_, "StartListen",
                                  Qt::QueuedConnection,
                                  Q_ARG(quint16, static_cast<quint16>(port)));
    }

    Q_INVOKABLE void stopListen() {
        if (!worker_) return;
        QMetaObject::invokeMethod(worker_, "StopListen", Qt::QueuedConnection);
    }

    Q_INVOKABLE void sendStartToAll() {
        if (!worker_) return;
        QMetaObject::invokeMethod(worker_, "SendStartToAll", Qt::QueuedConnection);
    }

    Q_INVOKABLE void sendStopToAll() {
        if (!worker_) return;
        QMetaObject::invokeMethod(worker_, "SendStopToAll", Qt::QueuedConnection);
    }

    Q_INVOKABLE void setThresholds(double cpuCrit, double latCritMs, double lossCrit) {
        if(!worker_) return;

        Thresholds t;
        t.cpu_usage_crit = cpuCrit;
        t.latency_crit = latCritMs;
        t.packet_loss_crit = lossCrit;

        QMetaObject::invokeMethod(worker_, "UpdateThresholds",
                                  Qt::QueuedConnection,
                                  Q_ARG(Thresholds, t));
    }

private:
    ServerWorker* worker_ = nullptr;
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    qRegisterMetaType<Thresholds>("Thresholds");

    ClientModel clientModel;
    DataModel dataModel;
    LogModel logModel;

    QThread netThread;
    ServerWorker* worker = new ServerWorker();
    worker->moveToThread(&netThread);

    QObject::connect(&netThread, &QThread::finished, worker, &QObject::deleteLater);
    netThread.start();

    QObject::connect(worker, &ServerWorker::ClientUp,
                     &clientModel, &ClientModel::clientUp,
                     Qt::QueuedConnection);

    QObject::connect(worker, &ServerWorker::ClientDown,
                     &clientModel, &ClientModel::clientDown,
                     Qt::QueuedConnection);

    QObject::connect(worker, &ServerWorker::DataUp,
                     &dataModel, &DataModel::appendRow,
                     Qt::QueuedConnection);

    QObject::connect(worker, &ServerWorker::Log,
                     &logModel, &LogModel::append,
                     Qt::QueuedConnection);

    ServerApi serverApi(worker);

    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("server", &serverApi);
    engine.rootContext()->setContextProperty("clientModel", &clientModel);
    engine.rootContext()->setContextProperty("dataModel", &dataModel);
    engine.rootContext()->setContextProperty("logModel", &logModel);

    QObject::connect(
            &engine,
            &QQmlApplicationEngine::objectCreationFailed,
            &app,
            [&]() {
                netThread.quit();
                netThread.wait();
                QCoreApplication::exit(-1);
            },
            Qt::QueuedConnection);

    engine.loadFromModule("untitled", "Main");
    if(engine.rootObjects().isEmpty()) {
        netThread.quit();
        netThread.wait();
        return -1;
    }

    const int rc = app.exec();

    QMetaObject::invokeMethod(worker, "StopListen", Qt::QueuedConnection);
    netThread.quit();
    netThread.wait();

    return rc;
}

#include "main.moc"
