#include <QCoreApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>

#include "clientdevice.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("telemtry_client");
    app.setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Telemetry Client Emulator (Qt 6.5.2)");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption idOpt({"i", "id"}, "Client ID", "id", "dev-001");
    parser.addOption(idOpt);

    parser.process(app);

    const QString clientId = parser.value(idOpt);

    ClientDevice device(clientId);
    device.Start();

    return app.exec();
}
