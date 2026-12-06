#ifndef VOLCANO_SERVER_SERVER_H
#define VOLCANO_SERVER_SERVER_H

#include <cstdint>

#include <QObject>
#include <QUrl>

#include <Volcano/Server/Common.h>
#include <Volcano/Simulation/Gameplay.h>

VOLCANO_SERVER_BEGIN

class Server: public Simulation::Gameplay {
    Q_OBJECT

public:
    explicit Server(const QUrl& source, std::uint16_t port = 7777, UpdateHandler updateHandler = {},
                    QObject* parent = nullptr);
    ~Server() override;

public:
    std::uint16_t port() const noexcept;

protected:
    void initialize() override;
    void tick() override;

private:
    void startServer();
    void stopServer();
    void pollClients();
    void broadcastState();

private:
    std::uint16_t port_;
};

VOLCANO_SERVER_END

#endif // VOLCANO_SERVER_SERVER_H
