//
//
#include <memory>
#include <stdexcept>
#include <utility>

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QQuickItem>
#include <QUrl>

#include <Volcano/Launcher/Client.h>
#include <Volcano/Launcher/Window.h>
#include <Volcano/Simulation/Gameplay.h>

int main(int argc, char* argv[]) {
    QGuiApplication application(argc, argv);
    application.setOrganizationName("VolcanoEngine");
    application.setApplicationName("Launcher");
    application.setApplicationVersion(Volcano::version.toString());
    (void)QQuickItem::staticMetaObject;
    Volcano::Simulation::Gameplay::registerQmlTypes();

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption clientOption(QStringList{QStringLiteral("c"), QStringLiteral("client")},
                                          QStringLiteral("Run as a networked client."));
    parser.addOption(clientOption);
    parser.addPositionalArgument(QStringLiteral("scene"), QStringLiteral("Path or URL to the scene QML file."));
    parser.process(application);

    const QStringList arguments = parser.positionalArguments();
    if (arguments.size() != 1) {
        throw std::invalid_argument("Usage: VolcanoLauncher [--client] <scene.qml>");
    }

    const bool clientMode = parser.isSet(clientOption);
    const QUrl source = QUrl::fromUserInput(arguments.at(0), QDir::currentPath(), QUrl::AssumeLocalFile);
    Volcano::Launcher::Window window(
        source, [clientMode](const QUrl& sceneSource, Volcano::Simulation::Gameplay::UpdateHandler updateHandler)
            -> std::unique_ptr<Volcano::Simulation::Gameplay> {
            if (clientMode) {
                return std::make_unique<Volcano::Launcher::Client>(sceneSource, std::move(updateHandler));
            }
            return std::make_unique<Volcano::Simulation::Gameplay>(sceneSource, std::move(updateHandler));
        });
    window.show();
    return application.exec();
}
