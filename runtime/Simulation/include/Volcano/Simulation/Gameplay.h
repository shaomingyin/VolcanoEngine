#ifndef VOLCANO_SIMULATION_GAMEPLAY_H
#define VOLCANO_SIMULATION_GAMEPLAY_H

#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include <QQmlEngine>
#include <QTimer>
#include <QUrl>

#include <Volcano/Simulation/Common.h>
#include <Volcano/Simulation/Input.h>
#include <Volcano/Simulation/ScenePhysics.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/Common.h>
#include <Volcano/World/Scene.h>

VOLCANO_SIMULATION_BEGIN

class Gameplay: public QQmlEngine {
    Q_OBJECT

public:
    using UpdateHandler = std::function<void(const World::Scene&, const World::Camera*)>;

    explicit Gameplay(const QUrl& source, UpdateHandler updateHandler = {}, QObject* parent = nullptr);
    ~Gameplay() override;

    static void registerQmlTypes();

public:
    void postInput(const Input::Event& event);

signals:
    void failed(const QString& message);
    void quitRequested();

protected:
    virtual void initialize();
    virtual void tick();

private:
    void drainInputs(std::vector<Input::Event>& events);

private:
    QUrl source_;
    UpdateHandler updateHandler_;
    std::mutex mutex_;
    std::vector<Input::Event> inputEvents_;
    std::unique_ptr<Input> input_;
    std::unique_ptr<QObject> sceneObject_;
    World::Scene* scene_;
    std::unique_ptr<ScenePhysics> physics_;
    std::unique_ptr<QTimer> timer_;
    World::Clock::time_point lastFrame_;
    World::Clock::duration accumulatedTime_;
};

VOLCANO_SIMULATION_END

#endif // VOLCANO_SIMULATION_GAMEPLAY_H
