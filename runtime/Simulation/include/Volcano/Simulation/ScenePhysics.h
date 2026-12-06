#ifndef VOLCANO_SIMULATION_SCENEPHYSICS_H
#define VOLCANO_SIMULATION_SCENEPHYSICS_H

#include <unordered_map>
#include <vector>

#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QVariantMap>
#include <QVector3D>

#include <Volcano/Physics/System.h>
#include <Volcano/Simulation/Common.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/RigidBody.h>
#include <Volcano/World/Scene.h>

VOLCANO_SIMULATION_BEGIN

class ScenePhysics: public QObject {
    Q_OBJECT

public:
    explicit ScenePhysics(World::Scene& scene, QObject* parent = nullptr);
    ~ScenePhysics() override;

public:
    struct RayHit {
        QPointer<World::RigidBody> body;
        QVector3D position;
        float fraction;
    };

    void update(World::Clock::duration deltaTime, int collisionSteps = 1);
    bool castRay(const QVector3D& origin, const QVector3D& displacement, RayHit& hit) const;
    bool setLinearVelocity(World::RigidBody& body, const QVector3D& velocity);
    bool addForce(World::RigidBody& body, const QVector3D& force);
    bool addImpulse(World::RigidBody& body, const QVector3D& impulse);
    Q_INVOKABLE bool setLinearVelocity(World::RigidBody* body, const QVector3D& velocity);
    Q_INVOKABLE bool addForce(World::RigidBody* body, const QVector3D& force);
    Q_INVOKABLE bool addImpulse(World::RigidBody* body, const QVector3D& impulse);
    Q_INVOKABLE QVariantMap raycast(const QVector3D& origin, const QVector3D& displacement) const;

signals:
    void contactStarted(World::RigidBody* first, World::RigidBody* second);
    void contactEnded(World::RigidBody* first, World::RigidBody* second);

private:
    struct Binding {
        Physics::System::BodyId id;
        QMetaObject::Connection onDestroyed;
    };

    struct ContactPair {
        Physics::System::BodyId first;
        Physics::System::BodyId second;
        bool added;
    };

    void attachSceneBody(const World::Entity& entity, QObject& component);
    void detachSceneBody(QObject& component);
    void syncSceneTransforms();
    World::RigidBody* findBody(Physics::System::BodyId id) const;

private:
    World::Scene& scene_;
    Physics::System system_;
    std::unordered_map<World::RigidBody*, Binding> bindings_;
    std::unordered_map<Physics::System::BodyId, QPointer<World::RigidBody>> bodyLookup_;
    std::vector<ContactPair> pendingContacts_;
};

VOLCANO_SIMULATION_END

#endif // VOLCANO_SIMULATION_SCENEPHYSICS_H
