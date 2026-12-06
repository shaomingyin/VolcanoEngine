#include <Volcano/Launcher/Client.h>

#include <utility>

VOLCANO_LAUNCHER_BEGIN

Client::Client(const QUrl& source, UpdateHandler updateHandler, QObject* parent)
    : Simulation::Gameplay(source, std::move(updateHandler), parent) {
}

Client::~Client() {
    disconnectFromServer();
}

void Client::initialize() {
    Simulation::Gameplay::initialize();
    connectToServer();
}

void Client::tick() {
    syncWithServer();
    Simulation::Gameplay::tick();
}

void Client::connectToServer() {
    // TODO: Establish connection to the game server.
}

void Client::disconnectFromServer() {
    // TODO: Gracefully close the server connection.
}

void Client::syncWithServer() {
    // TODO: Send local inputs and reconcile replicated state from the server.
}

VOLCANO_LAUNCHER_END
