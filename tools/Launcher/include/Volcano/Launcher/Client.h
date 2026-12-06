#ifndef VOLCANO_LAUNCHER_CLIENT_H
#define VOLCANO_LAUNCHER_CLIENT_H

#include <QObject>
#include <QUrl>

#include <Volcano/Launcher/Common.h>
#include <Volcano/Simulation/Gameplay.h>

VOLCANO_LAUNCHER_BEGIN

class Client: public Simulation::Gameplay {
    Q_OBJECT

public:
    explicit Client(const QUrl& source, UpdateHandler updateHandler = {}, QObject* parent = nullptr);
    ~Client() override;

protected:
    void initialize() override;
    void tick() override;

private:
    void connectToServer();
    void disconnectFromServer();
    void syncWithServer();
};

VOLCANO_LAUNCHER_END

#endif // VOLCANO_LAUNCHER_CLIENT_H
