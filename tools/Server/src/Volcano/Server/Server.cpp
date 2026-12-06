#include <Volcano/Server/Server.h>

#include <utility>

VOLCANO_SERVER_BEGIN

Server::Server(const QUrl& source, std::uint16_t port, UpdateHandler updateHandler, QObject* parent)
    : Simulation::Gameplay(source, std::move(updateHandler), parent)
    , port_(port) {
}

Server::~Server() {
    stopServer();
}

std::uint16_t Server::port() const noexcept {
    return port_;
}

void Server::initialize() {
    Simulation::Gameplay::initialize();
    startServer();
}

void Server::tick() {
    pollClients();
    Simulation::Gameplay::tick();
    broadcastState();
}

void Server::startServer() {
    // TODO: Initialize network host on port_ and listen for client connections.
}

void Server::stopServer() {
    // TODO: Disconnect clients and shut down the network host.
}

void Server::pollClients() {
    // TODO: Receive client packets and enqueue inputs or connection updates.
}

void Server::broadcastState() {
    // TODO: Replicate authoritative world state snapshots to connected clients.
}

VOLCANO_SERVER_END
