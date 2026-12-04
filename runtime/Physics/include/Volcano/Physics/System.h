//
//
#ifndef VOLCANO_PHYSICS_SYSTEM_H
#define VOLCANO_PHYSICS_SYSTEM_H

#include <chrono>
#include <cstdint>
#include <mutex>
#include <vector>

#include <QObject>
#include <QQuaternion>
#include <QVector3D>

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <Volcano/Physics/Common.h>

VOLCANO_PHYSICS_BEGIN

class System: public QObject {
    Q_OBJECT

public:
    using BodyId = std::uint32_t;
    static constexpr BodyId invalidBodyId = JPH::BodyID::cInvalidBodyID;

    enum class MotionType {
        Static,
        Kinematic,
        Dynamic,
    };

    enum class MotionQuality {
        Discrete,
        LinearCast,
    };

    enum class ShapeType {
        Box,
        Sphere,
        Capsule,
    };

    struct ShapeDesc {
        ShapeType type = ShapeType::Box;
        QVector3D halfExtents = QVector3D(0.5f, 0.5f, 0.5f);
        float radius = 0.5f;
        float halfHeight = 0.5f;
        float convexRadius = 0.05f;
    };

    struct BodyDesc {
        ShapeDesc shape;
        QVector3D position = QVector3D();
        QQuaternion rotation = QQuaternion();
        MotionType motionType = MotionType::Dynamic;
        MotionQuality motionQuality = MotionQuality::Discrete;
        std::uint16_t objectLayer = 1;
        bool isSensor = false;
        float friction = 0.2f;
        float restitution = 0.0f;
        float gravityFactor = 1.0f;
    };

    struct RayHit {
        BodyId body = invalidBodyId;
        QVector3D position = QVector3D();
        float fraction = 0.0f;
    };

public:
    explicit System(QObject* parent = nullptr);
    ~System() override;

public:
    void setGravity(const QVector3D& gravity);
    BodyId createBody(const BodyDesc& desc);
    void destroyBody(BodyId id);
    bool bodyTransform(BodyId id, QVector3D& position, QQuaternion& rotation) const;
    bool isDynamicBody(BodyId id) const;
    bool setLinearVelocity(BodyId id, const QVector3D& velocity);
    bool addForce(BodyId id, const QVector3D& force);
    bool addImpulse(BodyId id, const QVector3D& impulse);
    bool castRay(const QVector3D& origin, const QVector3D& displacement, RayHit& hit) const;
    void update(std::chrono::steady_clock::duration deltaTime, int collisionSteps = 1);

signals:
    void contactStarted(Volcano::Physics::System::BodyId first, Volcano::Physics::System::BodyId second);
    void contactEnded(Volcano::Physics::System::BodyId first, Volcano::Physics::System::BodyId second);

private:
    struct ContactEvent {
        JPH::BodyID first;
        JPH::BodyID second;
        bool added;
    };

    class ContactListener final: public JPH::ContactListener {
    public:
        void OnContactAdded(const JPH::Body& first, const JPH::Body& second,
                            const JPH::ContactManifold& manifold, JPH::ContactSettings& settings) override;
        void OnContactRemoved(const JPH::SubShapeIDPair& pair) override;
        std::vector<ContactEvent> take();

    private:
        std::mutex mutex_;
        std::vector<ContactEvent> events_;
    };

    struct JoltRegistration {
        JoltRegistration();
        ~JoltRegistration();
    };

    class BroadPhaseLayerInterface final: public JPH::BroadPhaseLayerInterface {
    public:
        JPH::uint GetNumBroadPhaseLayers() const noexcept override;
        JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const noexcept override;
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const noexcept override;
#endif
    };

    class ObjectLayerPairFilter final: public JPH::ObjectLayerPairFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer first, JPH::ObjectLayer second) const noexcept override;
    };

    class ObjectVsBroadPhaseLayerFilter final: public JPH::ObjectVsBroadPhaseLayerFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer objectLayer, JPH::BroadPhaseLayer broadPhaseLayer) const noexcept override;
    };

private:
    // Keep Jolt registered until all simulation members have been destroyed.
    JoltRegistration joltRegistration_;
    JPH::TempAllocatorImpl tempAllocator_;
    JPH::JobSystemThreadPool jobSystem_;
    BroadPhaseLayerInterface broadPhaseLayerInterface_;
    ObjectLayerPairFilter objectLayerPairFilter_;
    ObjectVsBroadPhaseLayerFilter objectVsBroadPhaseLayerFilter_;
    ContactListener contactListener_;
    JPH::PhysicsSystem physicsSystem_;
};

VOLCANO_PHYSICS_END

#endif // VOLCANO_PHYSICS_SYSTEM_H
