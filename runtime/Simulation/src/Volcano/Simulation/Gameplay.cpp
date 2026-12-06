#include <Volcano/Simulation/Gameplay.h>

#include <algorithm>
#include <chrono>
#include <utility>

#include <QMetaObject>
#include <QQmlComponent>
#include <QQmlContext>
#include <QtQml/qqml.h>

#include <Volcano/World/BoxCollisionShape.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/CapsuleCollisionShape.h>
#include <Volcano/World/CollisionShape.h>
#include <Volcano/World/ColorEnvironment.h>
#include <Volcano/World/DirectionalLight.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/Environment.h>
#include <Volcano/World/Light.h>
#include <Volcano/World/Model.h>
#include <Volcano/World/PointLight.h>
#include <Volcano/World/RigidBody.h>
#include <Volcano/World/SkyboxEnvironment.h>
#include <Volcano/World/SphereCollisionShape.h>
#include <Volcano/World/SpotLight.h>

VOLCANO_SIMULATION_BEGIN

namespace {

constexpr auto kPhysicsStep = std::chrono::duration_cast<World::Clock::duration>(std::chrono::nanoseconds(16666667));
constexpr auto kMaxFrameElapsed = std::chrono::duration_cast<World::Clock::duration>(std::chrono::milliseconds(250));
constexpr int kTickIntervalMs = 15;

const World::Camera* resolvePrimaryCamera(const World::Scene& scene) {
    if (const World::Camera* camera = scene.camera()) {
        return camera;
    }
    const World::Camera* camera = nullptr;
    scene.visitComponents([&camera](const World::Entity&, QObject& item) {
        if (!camera) {
            camera = qobject_cast<World::Camera*>(&item);
        }
    });
    return camera;
}

} // namespace

Gameplay::Gameplay(const QUrl& source, UpdateHandler updateHandler, QObject* parent)
    : QQmlEngine(parent)
    , source_(source)
    , updateHandler_(std::move(updateHandler))
    , mutex_()
    , inputEvents_()
    , input_()
    , sceneObject_()
    , scene_(nullptr)
    , physics_()
    , timer_()
    , lastFrame_()
    , accumulatedTime_(World::Clock::duration::zero()) {
    QMetaObject::invokeMethod(this, &Gameplay::initialize, Qt::QueuedConnection);
}

Gameplay::~Gameplay() {
    if (timer_) {
        timer_->stop();
        timer_.reset();
    }
    rootContext()->setContextProperty(QStringLiteral("physics"), static_cast<QObject*>(nullptr));
    rootContext()->setContextProperty(QStringLiteral("input"), static_cast<QObject*>(nullptr));
    physics_.reset();
    scene_ = nullptr;
    sceneObject_.reset();
    input_.reset();
}

void Gameplay::registerQmlTypes() {
    qmlRegisterType<World::Scene>("Volcano.World", 1, 0, "Scene");
    qmlRegisterType<World::Entity>("Volcano.World", 1, 0, "Entity");
    qmlRegisterType<World::Model>("Volcano.World", 1, 0, "Model");
    qmlRegisterType<World::Camera>("Volcano.World", 1, 0, "Camera");
    qmlRegisterUncreatableType<World::Environment>(
        "Volcano.World", 1, 0, "Environment", QStringLiteral("Use a concrete environment type."));
    qmlRegisterType<World::ColorEnvironment>("Volcano.World", 1, 0, "ColorEnvironment");
    qmlRegisterType<World::SkyboxEnvironment>("Volcano.World", 1, 0, "SkyboxEnvironment");
    qmlRegisterUncreatableType<World::Light>(
        "Volcano.World", 1, 0, "Light", QStringLiteral("Use a concrete light type."));
    qmlRegisterType<World::DirectionalLight>("Volcano.World", 1, 0, "DirectionalLight");
    qmlRegisterType<World::PointLight>("Volcano.World", 1, 0, "PointLight");
    qmlRegisterType<World::SpotLight>("Volcano.World", 1, 0, "SpotLight");
    qmlRegisterType<World::RigidBody>("Volcano.World", 1, 0, "RigidBody");
    qmlRegisterUncreatableType<World::CollisionShape>(
        "Volcano.World", 1, 0, "CollisionShape", QStringLiteral("Use a concrete collision shape."));
    qmlRegisterType<World::BoxCollisionShape>("Volcano.World", 1, 0, "BoxCollisionShape");
    qmlRegisterType<World::CapsuleCollisionShape>("Volcano.World", 1, 0, "CapsuleCollisionShape");
    qmlRegisterType<World::SphereCollisionShape>("Volcano.World", 1, 0, "SphereCollisionShape");
}

void Gameplay::initialize() {
    if (timer_) {
        return;
    }
    connect(this, &QQmlEngine::quit, this, [this] {
        emit quitRequested();
    });
    input_ = std::make_unique<Input>();
    rootContext()->setContextProperty(QStringLiteral("input"), input_.get());
    rootContext()->setContextProperty(QStringLiteral("physics"), static_cast<QObject*>(nullptr));

    QQmlComponent component(this, source_);
    sceneObject_.reset(component.create());
    if (!sceneObject_) {
        emit failed(component.errorString());
        return;
    }
    scene_ = qobject_cast<World::Scene*>(sceneObject_.get());
    if (!scene_) {
        emit failed(QStringLiteral("The QML root must be a Volcano.World Scene: %1").arg(source_.toString()));
        return;
    }

    physics_ = std::make_unique<ScenePhysics>(*scene_);
    rootContext()->setContextProperty(QStringLiteral("physics"), physics_.get());

    lastFrame_ = World::Clock::now();
    accumulatedTime_ = World::Clock::duration::zero();

    timer_ = std::make_unique<QTimer>();
    timer_->setTimerType(Qt::PreciseTimer);
    timer_->setInterval(kTickIntervalMs);
    connect(timer_.get(), &QTimer::timeout, this, &Gameplay::tick);
    timer_->start();
}

void Gameplay::tick() {
    if (!scene_ || !physics_ || !input_) {
        return;
    }
    std::vector<Input::Event> events;
    drainInputs(events);
    for (const auto& event: events) {
        input_->handle(event);
    }

    const auto now = World::Clock::now();
    // shortcut: intervals above 250 ms are dropped, revisit when pause/resume behavior is defined.
    accumulatedTime_ += std::min(now - lastFrame_, kMaxFrameElapsed);
    lastFrame_ = now;
    while (accumulatedTime_ >= kPhysicsStep) {
        physics_->update(kPhysicsStep);
        accumulatedTime_ -= kPhysicsStep;
    }

    if (updateHandler_) {
        updateHandler_(*scene_, resolvePrimaryCamera(*scene_));
    }
}

void Gameplay::postInput(const Input::Event& event) {
    const std::lock_guard lock(mutex_);
    if (event.type == Input::Event::Type::MouseMove && !inputEvents_.empty()
        && inputEvents_.back().type == Input::Event::Type::MouseMove) {
        inputEvents_.back() = event;
    } else {
        inputEvents_.push_back(event);
    }
}

void Gameplay::drainInputs(std::vector<Input::Event>& events) {
    const std::lock_guard lock(mutex_);
    events.swap(inputEvents_);
}

VOLCANO_SIMULATION_END
