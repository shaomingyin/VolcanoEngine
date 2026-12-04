//
//
#include <QDir>
#include <QGuiApplication>
#include <QUrl>

#include <Volcano/Launcher/Window.h>
#include <Volcano/World/Scene.h>

int main(int argc, char* argv[]) {
    QGuiApplication application(argc, argv);
    application.setOrganizationName("VolcanoEngine");
    application.setApplicationName("VolcanoLauncher");
    application.setApplicationVersion(Volcano::version.toString());
    Volcano::World::Scene::registerQmlTypes();
    if (application.arguments().size() != 2) {
        qWarning("Usage: VolcanoLauncher <scene.qml>");
        return 1;
    }

    const QUrl source = QUrl::fromUserInput(application.arguments().at(1), QDir::currentPath(), QUrl::AssumeLocalFile);
    Volcano::Launcher::Window window(source);
    window.show();
    window.start();
    const int result = application.exec();
    window.stop();
    return window.exitCode() != 0 ? window.exitCode() : result;
}
