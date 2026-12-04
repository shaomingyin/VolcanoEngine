//
//
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QThread>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/RegisterTypes.h>

#include <Volcano/Physics/System.h>

VOLCANO_PHYSICS_BEGIN

namespace {

static_assert(static_cast<JPH::EMotionType>(System::MotionType::Static) == JPH::EMotionType::Static);
static_assert(static_cast<JPH::EMotionType>(System::MotionType::Kinematic) == JPH::EMotionType::Kinematic);
static_assert(static_cast<JPH::EMotionType>(System::MotionType::Dynamic) == JPH::EMotionType::Dynamic);
static_assert(static_cast<JPH::EMotionQuality>(System::MotionQuality::Discrete) == JPH::EMotionQuality::Discrete);
static_assert(static_cast<JPH::EMotionQuality>(System::MotionQuality::LinearCast) == JPH::EMotionQuality::LinearCast);

namespace ObjectLayers {
constexpr JPH::ObjectLayer Static = 0;
constexpr JPH::ObjectLayer Moving = 1;
constexpr JPH::uint NumLayers = 2;
}

namespace BroadPhaseLayers {
constexpr JPH::BroadPhaseLayer Static(0);
constexpr JPH::BroadPhaseLayer Moving(1);
constexpr JPH::uint NumLayers = 2;
}

JPH::Vec3 toJoltVector(const QVector3D& vector) noexcept {
    return JPH::Vec3(vector.x(), vector.y(), vector.z());
}

bool isFinite(const QVector3D& vector) noexcept {
    return std::isfinite(vector.x()) && std::isfinite(vector.y()) && std::isfinite(vector.z());
}

JPH::ShapeRefC createShape(const System::ShapeDesc& desc) {
    JPH::ShapeSettings::ShapeResult result;
    switch (desc.type) {
    case System::ShapeType::Box:
        if (!isFinite(desc.halfExtents) || desc.halfExtents.x() <= 0.0f || desc.halfExtents.y() <= 0.0f
            || desc.halfExtents.z() <= 0.0f || !std::isfinite(desc.convexRadius) || desc.convexRadius < 0.0f) {
            throw std::invalid_argument("Invalid box collision shape configuration");
        }
        result = JPH::BoxShapeSettings(toJoltVector(desc.halfExtents), desc.convexRadius).Create();
        break;
    case System::ShapeType::Sphere:
        if (!std::isfinite(desc.radius) || desc.radius <= 0.0f) {
            throw std::invalid_argument("Invalid sphere collision shape configuration");
        }
        result = JPH::SphereShapeSettings(desc.radius).Create();
        break;
    case System::ShapeType::Capsule:
        if (!std::isfinite(desc.halfHeight) || desc.halfHeight <= 0.0f
            || !std::isfinite(desc.radius) || desc.radius <= 0.0f) {
            throw std::invalid_argument("Invalid capsule collision shape configuration");
        }
        result = JPH::CapsuleShapeSettings(desc.halfHeight, desc.radius).Create();
        break;
    }

    if (!result.IsValid()) {
        throw std::runtime_error(result.HasError() ? result.GetError().c_str() : "Jolt did not create a collision shape");
    }
    return result.Get();
}

QMutex joltMutex;
qsizetype joltInstanceCount = 0;
bool ownsJoltFactory = false;

} // namespace

void System::ContactListener::OnContactAdded(const JPH::Body& first, const JPH::Body& second,
                                              const JPH::ContactManifold&, JPH::ContactSettings&) {
    const std::lock_guard lock(mutex_);
    events_.push_back({first.GetID(), second.GetID(), true});
}

void System::ContactListener::OnContactRemoved(const JPH::SubShapeIDPair& pair) {
    const std::lock_guard lock(mutex_);
    events_.push_back({pair.GetBody1ID(), pair.GetBody2ID(), false});
}

std::vector<System::ContactEvent> System::ContactListener::take() {
    const std::lock_guard lock(mutex_);
    return std::exchange(events_, {});
}

System::JoltRegistration::JoltRegistration() {
    QMutexLocker locker(&joltMutex);
    if (joltInstanceCount++ != 0) {
        return;
    }

    JPH::RegisterDefaultAllocator();
    if (JPH::Factory::sInstance == nullptr) {
        JPH::Factory::sInstance = new JPH::Factory();
        ownsJoltFactory = true;
    }
    JPH::RegisterTypes();
}

System::JoltRegistration::~JoltRegistration() {
    QMutexLocker locker(&joltMutex);
    Q_ASSERT(joltInstanceCount > 0);
    if (--joltInstanceCount != 0) {
        return;
    }

    JPH::UnregisterTypes();
    if (ownsJoltFactory) {
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
        ownsJoltFactory = false;
    }
}

JPH::uint System::BroadPhaseLayerInterface::GetNumBroadPhaseLayers() const noexcept {
    return BroadPhaseLayers::NumLayers;
}

JPH::BroadPhaseLayer System::BroadPhaseLayerInterface::GetBroadPhaseLayer(JPH::ObjectLayer layer) const noexcept {
    Q_ASSERT(layer < ObjectLayers::NumLayers);
    return layer == ObjectLayers::Static ? BroadPhaseLayers::Static : BroadPhaseLayers::Moving;
}

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
const char* System::BroadPhaseLayerInterface::GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const noexcept {
    return layer == BroadPhaseLayers::Static ? "STATIC" : "MOVING";
}
#endif

bool System::ObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer first, JPH::ObjectLayer second) const noexcept {
    return first == ObjectLayers::Moving || second == ObjectLayers::Moving;
}

bool System::ObjectVsBroadPhaseLayerFilter::ShouldCollide(JPH::ObjectLayer objectLayer,
                                                         JPH::BroadPhaseLayer broadPhaseLayer) const noexcept {
    if (objectLayer == ObjectLayers::Static) {
        return broadPhaseLayer == BroadPhaseLayers::Moving;
    }
    return true;
}

System::System(QObject* parent)
    : QObject(parent)
    , tempAllocator_(10 * 1024 * 1024)
    , jobSystem_(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers) {
    physicsSystem_.Init(10240, 0, 65536, 10240,
                        broadPhaseLayerInterface_, objectVsBroadPhaseLayerFilter_, objectLayerPairFilter_);
    physicsSystem_.SetContactListener(&contactListener_);
}

System::~System() = default;

void System::setGravity(const QVector3D& gravity) {
    if (isFinite(gravity)) {
        physicsSystem_.SetGravity(toJoltVector(gravity));
    }
}

System::BodyId System::createBody(const BodyDesc& desc) {
    Q_ASSERT(thread() == QThread::currentThread());
    if (desc.objectLayer >= ObjectLayers::NumLayers) {
        throw std::invalid_argument("RigidBody object layer is not supported by Physics");
    }
    const float rotationLength = desc.rotation.lengthSquared();
    if (!isFinite(desc.position) || !std::isfinite(rotationLength) || qFuzzyIsNull(rotationLength)) {
        throw std::invalid_argument("Invalid rigid body pose");
    }

    const auto nativeShape = createShape(desc.shape);
    const auto normalized = desc.rotation.normalized();
    JPH::BodyCreationSettings settings(
        nativeShape.GetPtr(),
        JPH::RVec3(desc.position.x(), desc.position.y(), desc.position.z()),
        JPH::Quat(normalized.x(), normalized.y(), normalized.z(), normalized.scalar()),
        static_cast<JPH::EMotionType>(desc.motionType),
        static_cast<JPH::ObjectLayer>(desc.objectLayer));
    settings.mMotionQuality = static_cast<JPH::EMotionQuality>(desc.motionQuality);
    settings.mIsSensor = desc.isSensor;
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    settings.mGravityFactor = desc.gravityFactor;

    auto& bodies = physicsSystem_.GetBodyInterface();
    const auto id = bodies.CreateAndAddBody(settings, JPH::EActivation::Activate);
    if (id.IsInvalid()) {
        throw std::runtime_error("Jolt could not allocate a rigid body");
    }
    return id.GetIndexAndSequenceNumber();
}

void System::destroyBody(BodyId id) {
    if (id == invalidBodyId) {
        return;
    }
    const JPH::BodyID nativeId(id);
    auto& bodies = physicsSystem_.GetBodyInterface();
    if (bodies.IsAdded(nativeId)) {
        bodies.RemoveBody(nativeId);
    }
    bodies.DestroyBody(nativeId);
}

bool System::bodyTransform(BodyId id, QVector3D& position, QQuaternion& rotation) const {
    if (id == invalidBodyId) {
        return false;
    }
    const JPH::BodyID nativeId(id);
    const auto& bodies = physicsSystem_.GetBodyInterface();
    if (!bodies.IsAdded(nativeId)) {
        return false;
    }
    JPH::RVec3 joltPos;
    JPH::Quat joltRot;
    bodies.GetPositionAndRotation(nativeId, joltPos, joltRot);
    position = QVector3D(static_cast<float>(joltPos.GetX()), static_cast<float>(joltPos.GetY()),
                         static_cast<float>(joltPos.GetZ()));
    rotation = QQuaternion(joltRot.GetW(), joltRot.GetX(), joltRot.GetY(), joltRot.GetZ());
    return true;
}

bool System::isDynamicBody(BodyId id) const {
    if (id == invalidBodyId) {
        return false;
    }
    const JPH::BodyID nativeId(id);
    const auto& bodies = physicsSystem_.GetBodyInterface();
    return bodies.IsAdded(nativeId) && bodies.GetMotionType(nativeId) == JPH::EMotionType::Dynamic;
}

bool System::setLinearVelocity(BodyId id, const QVector3D& velocity) {
    Q_ASSERT(thread() == QThread::currentThread());
    if (id == invalidBodyId || !isFinite(velocity)) {
        return false;
    }
    const JPH::BodyID nativeId(id);
    auto& bodies = physicsSystem_.GetBodyInterface();
    if (!bodies.IsAdded(nativeId) || bodies.GetMotionType(nativeId) == JPH::EMotionType::Static) {
        return false;
    }
    bodies.SetLinearVelocity(nativeId, toJoltVector(velocity));
    return true;
}

bool System::addForce(BodyId id, const QVector3D& force) {
    Q_ASSERT(thread() == QThread::currentThread());
    if (id == invalidBodyId || !isFinite(force)) {
        return false;
    }
    const JPH::BodyID nativeId(id);
    auto& bodies = physicsSystem_.GetBodyInterface();
    if (!bodies.IsAdded(nativeId) || bodies.GetMotionType(nativeId) != JPH::EMotionType::Dynamic) {
        return false;
    }
    bodies.AddForce(nativeId, toJoltVector(force));
    return true;
}

bool System::addImpulse(BodyId id, const QVector3D& impulse) {
    Q_ASSERT(thread() == QThread::currentThread());
    if (id == invalidBodyId || !isFinite(impulse)) {
        return false;
    }
    const JPH::BodyID nativeId(id);
    auto& bodies = physicsSystem_.GetBodyInterface();
    if (!bodies.IsAdded(nativeId) || bodies.GetMotionType(nativeId) != JPH::EMotionType::Dynamic) {
        return false;
    }
    bodies.AddImpulse(nativeId, toJoltVector(impulse));
    return true;
}

bool System::castRay(const QVector3D& origin, const QVector3D& displacement, RayHit& hit) const {
    Q_ASSERT(thread() == QThread::currentThread());
    if (!isFinite(origin) || !isFinite(displacement) || displacement.isNull()) {
        return false;
    }
    JPH::RayCastResult result;
    const JPH::RRayCast ray(JPH::RVec3(origin.x(), origin.y(), origin.z()), toJoltVector(displacement));
    if (!physicsSystem_.GetNarrowPhaseQuery().CastRay(ray, result) || result.mBodyID.IsInvalid()) {
        return false;
    }
    hit = RayHit{
        result.mBodyID.GetIndexAndSequenceNumber(),
        origin + result.mFraction * displacement,
        result.mFraction,
    };
    return true;
}

void System::update(std::chrono::steady_clock::duration deltaTime, int collisionSteps) {
    Q_ASSERT(thread() == QThread::currentThread());
    if (deltaTime < std::chrono::steady_clock::duration::zero() || collisionSteps < 1) {
        throw std::invalid_argument("Invalid physics update interval or step count");
    }
    const auto error = physicsSystem_.Update(std::chrono::duration<float>(deltaTime).count(), collisionSteps,
                                             &tempAllocator_, &jobSystem_);
    if (error != JPH::EPhysicsUpdateError::None) {
        throw std::runtime_error("Physics update failed with error flags " + std::to_string(static_cast<unsigned>(error)));
    }
    const auto events = contactListener_.take();
    const QPointer<System> guard(this);
    for (const auto& event: events) {
        if (!event.first.IsInvalid() && !event.second.IsInvalid()) {
            const BodyId first = event.first.GetIndexAndSequenceNumber();
            const BodyId second = event.second.GetIndexAndSequenceNumber();
            if (event.added) {
                emit contactStarted(first, second);
            } else {
                emit contactEnded(first, second);
            }
            if (!guard) {
                return;
            }
        }
    }
}

VOLCANO_PHYSICS_END
