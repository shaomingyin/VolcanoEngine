#include <cstdint>
#include <stdexcept>

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QUrl>

#include <Volcano/Server/Server.h>
#include <Volcano/Simulation/Gameplay.h>

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);
    application.setOrganizationName("VolcanoEngine");
    application.setApplicationName("Server");
    application.setApplicationVersion(Volcano::version.toString());
    Volcano::Simulation::Gameplay::registerQmlTypes();

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption portOption(QStringList{QStringLiteral("p"), QStringLiteral("port")},
                                        QStringLiteral("Port to listen on."), QStringLiteral("port"),
                                        QStringLiteral("7777"));
    parser.addOption(portOption);
    parser.addPositionalArgument(QStringLiteral("scene"), QStringLiteral("Path or URL to the scene QML file."));
    parser.process(application);

    const QStringList arguments = parser.positionalArguments();
    if (arguments.size() != 1) {
        throw std::invalid_argument("Usage: VolcanoServer [--port <port>] <scene.qml>");
    }

    bool portOk = false;
    const unsigned int parsedPort = parser.value(portOption).toUInt(&portOk);
    if (!portOk || parsedPort == 0 || parsedPort > 65535) {
        throw std::invalid_argument("Invalid server port");
    }

    const QUrl source = QUrl::fromUserInput(arguments.at(0), QDir::currentPath(), QUrl::AssumeLocalFile);
    Volcano::Server::Server server(source, static_cast<std::uint16_t>(parsedPort));
    QObject::connect(&server, &Volcano::Server::Server::failed, &application, [](const QString& message) {
        qWarning().noquote() << message;
        QCoreApplication::exit(1);
    });
    QObject::connect(&server, &Volcano::Server::Server::quitRequested, &application, &QCoreApplication::quit);
    return application.exec();
}
