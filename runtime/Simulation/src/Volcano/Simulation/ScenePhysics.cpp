#include <Volcano/Simulation/ScenePhysics.h>

#include <stdexcept>
#include <utility>

#include <QDebug>
#include <QQuaternion>
#include <QScopeGuard>
#include <QThread>

#include <Volcano/World/BoxCollisionShape.h>
#include <Volcano/World/CapsuleCollisionShape.h>
#include <Volcano/World/SphereCollisionShape.h>

VOLCANO_SIMULATION_BEGIN

namespace {

Physics::System::ShapeDesc toShapeDesc(const World::CollisionShape& shape) {
    if (!shape.isValid()) {
        throw std::invalid_argument("Invalid collision shape configuration");
    }
    Physics::System::ShapeDesc desc;
    if (const auto* box = qobject_cast<const World::BoxCollisionShape*>(&shape)) {
        desc.type = Physics::System::ShapeType::Box;
        desc.halfExtents = box->size() * 0.5f;
        desc.convexRadius = box->convexRadius();
        return desc;
    }
    if (const auto* sphere = qobject_cast<const World::SphereCollisionShape*>(&shape)) {
        desc.type = Physics::System::ShapeType::Sphere;
        desc.radius = sphere->radius();
        return desc;
    }
    if (const auto* capsule = qobject_cast<const World::CapsuleCollisionShape*>(&shape)) {
        desc.type = Physics::System::ShapeType::Capsule;
        desc.halfHeight = capsule->cylinderHeight() * 0.5f;
        desc.radius = capsule->radius();
        return desc;
    }
    throw std::invalid_argument("Collision shape is not supported by Physics");
}

} // namespace

ScenePhysics::ScenePhysics(World::Scene& scene, QObject* parent)
    : QObject(parent)
    , scene_(scene)
    , system_()
    , bindings_()
    , bodyLookup_()
    , pendingContacts_() {
    Q_ASSERT(scene_.thread() == thread());
    system_.setGravity(scene_.gravity());
    connect(&system_, &Physics::System::contactStarted, this,
            [this](Physics::System::BodyId first, Physics::System::BodyId second) {
                pendingContacts_.push_back({first, second, true});
            });
    connect(&system_, &Physics::System::contactEnded, this,
            [this](Physics::System::BodyId first, Physics::System::BodyId second) {
                pendingContacts_.push_back({first, second, false});
            });
    connect(&scene_, &World::Scene::componentAdded, this, [this](World::Entity* entity, QObject* component) {
        if (entity && component) {
            attachSceneBody(*entity, *component);
        }
    });
    connect(&scene_, &World::Scene::componentRemoved, this, [this](World::Entity*, QObject* component) {
        if (component) {
            detachSceneBody(*component);
        }
    });
    connect(&scene_, &World::Scene::gravityChanged, this, [this](const QVector3D& gravity) {
        system_.setGravity(gravity);
    });
    scene_.visitComponents([this](const World::Entity& entity, QObject& component) {
        attachSceneBody(entity, component);
    });
}

ScenePhysics::~ScenePhysics() {
    disconnect(&scene_, nullptr, this, nullptr);
    for (const auto& [body, binding]: bindings_) {
        disconnect(binding.onDestroyed);
        system_.destroyBody(binding.id);
    }
    bindings_.clear();
    bodyLookup_.clear();
}

void ScenePhysics::attachSceneBody(const World::Entity& entity, QObject& component) {
    auto* body = qobject_cast<World::RigidBody*>(&component);
    if (!body || bindings_.contains(body)) {
        return;
    }

    try {
        const auto* shape = body->shape();
        if (!shape) {
            throw std::invalid_argument("RigidBody requires a collision shape");
        }
        const auto& transform = entity.transform();
        Physics::System::BodyDesc desc;
        desc.shape = toShapeDesc(*shape);
        desc.position = transform.translation();
        desc.rotation = transform.rotation();
        desc.motionType = static_cast<Physics::System::MotionType>(body->motionType());
        desc.motionQuality = static_cast<Physics::System::MotionQuality>(body->motionQuality());
        desc.objectLayer = static_cast<std::uint16_t>(body->objectLayer());
        desc.isSensor = body->isSensor();
        desc.friction = body->friction();
        desc.restitution = body->restitution();
        desc.gravityFactor = body->gravityFactor();

        const auto id = system_.createBody(desc);
        auto rollback = qScopeGuard([this, id] {
            system_.destroyBody(id);
        });
        const auto onDestroyed = connect(body, &QObject::destroyed, this, [this, body, id] {
            bindings_.erase(body);
            bodyLookup_.erase(id);
            system_.destroyBody(id);
        });
        bindings_.emplace(body, Binding{id, onDestroyed});
        bodyLookup_.emplace(id, body);
        rollback.dismiss();
    } catch (const std::exception& error) {
        qWarning() << "Could not attach a scene rigid body:" << error.what();
    }
}

void ScenePhysics::detachSceneBody(QObject& component) {
    auto* body = qobject_cast<World::RigidBody*>(&component);
    if (!body) {
        return;
    }
    const auto found = bindings_.find(body);
    if (found == bindings_.end()) {
        return;
    }
    disconnect(found->second.onDestroyed);
    bodyLookup_.erase(found->second.id);
    system_.destroyBody(found->second.id);
    bindings_.erase(found);
}

void ScenePhysics::update(World::Clock::duration deltaTime, int collisionSteps) {
    Q_ASSERT(scene_.thread() == QThread::currentThread());
    pendingContacts_.clear();
    system_.update(deltaTime, collisionSteps);
    const auto contacts = std::exchange(pendingContacts_, {});
    const QPointer<ScenePhysics> guard(this);
    syncSceneTransforms();
    if (!guard) {
        return;
    }
    for (const auto& contact: contacts) {
        auto* first = findBody(contact.first);
        auto* second = findBody(contact.second);
        if (first && second) {
            if (contact.added) {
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

bool ScenePhysics::castRay(const QVector3D& origin, const QVector3D& displacement, RayHit& hit) const {
    Q_ASSERT(scene_.thread() == QThread::currentThread());
    Physics::System::RayHit nativeHit;
    if (!system_.castRay(origin, displacement, nativeHit)) {
        return false;
    }
    QPointer<World::RigidBody> hitBody = findBody(nativeHit.body);
    if (!hitBody) {
        return false;
    }
    hit = RayHit{hitBody, nativeHit.position, nativeHit.fraction};
    return true;
}

bool ScenePhysics::setLinearVelocity(World::RigidBody& body, const QVector3D& velocity) {
    Q_ASSERT(scene_.thread() == QThread::currentThread());
    const auto found = bindings_.find(&body);
    return found != bindings_.end() && system_.setLinearVelocity(found->second.id, velocity);
}

bool ScenePhysics::addForce(World::RigidBody& body, const QVector3D& force) {
    Q_ASSERT(scene_.thread() == QThread::currentThread());
    const auto found = bindings_.find(&body);
    return found != bindings_.end() && system_.addForce(found->second.id, force);
}

bool ScenePhysics::addImpulse(World::RigidBody& body, const QVector3D& impulse) {
    Q_ASSERT(scene_.thread() == QThread::currentThread());
    const auto found = bindings_.find(&body);
    return found != bindings_.end() && system_.addImpulse(found->second.id, impulse);
}

bool ScenePhysics::setLinearVelocity(World::RigidBody* body, const QVector3D& velocity) {
    return body && setLinearVelocity(*body, velocity);
}

bool ScenePhysics::addForce(World::RigidBody* body, const QVector3D& force) {
    return body && addForce(*body, force);
}

bool ScenePhysics::addImpulse(World::RigidBody* body, const QVector3D& impulse) {
    return body && addImpulse(*body, impulse);
}

QVariantMap ScenePhysics::raycast(const QVector3D& origin, const QVector3D& displacement) const {
    RayHit hit;
    if (!castRay(origin, displacement, hit)) {
        return {};
    }
    return {{QStringLiteral("body"), QVariant::fromValue(hit.body.data())},
            {QStringLiteral("position"), QVariant::fromValue(hit.position)},
            {QStringLiteral("fraction"), hit.fraction}};
}

void ScenePhysics::syncSceneTransforms() {
    struct TransformUpdate {
        QPointer<World::Entity> entity;
        QPointer<World::RigidBody> body;
        Physics::System::BodyId id;
        QVector3D translation;
        QQuaternion rotation;
    };

    std::vector<TransformUpdate> updates;
    for (auto* entity: scene_.entities()) {
        const auto& transform = entity->transform();
        for (auto* component: entity->components()) {
            auto* body = qobject_cast<World::RigidBody*>(component);
            if (!body) {
                continue;
            }
            const auto found = bindings_.find(body);
            if (found == bindings_.end() || !system_.isDynamicBody(found->second.id)) {
                continue;
            }
            QVector3D translation;
            QQuaternion rotation;
            if (!system_.bodyTransform(found->second.id, translation, rotation)) {
                continue;
            }
            if (transform.translation() != translation || transform.rotation() != rotation) {
                updates.push_back({entity, body, found->second.id, translation, rotation});
            }
            break;
        }
    }

    const auto isStillBound = [self = QPointer(this)](const TransformUpdate& update) {
        if (!self || !update.entity || !update.body) {
            return false;
        }
        const auto found = self->bindings_.find(update.body.data());
        return found != self->bindings_.end() && found->second.id == update.id
            && update.body->parent() == update.entity.data()
            && update.entity->parent() == &self->scene_;
    };

    for (const auto& update: updates) {
        if (!isStillBound(update)) {
            continue;
        }
        auto& transform = update.entity->transform();
        transform.setTranslation(update.translation);
        if (!isStillBound(update)) {
            continue;
        }
        transform.setRotation(update.rotation);
    }
}

World::RigidBody* ScenePhysics::findBody(Physics::System::BodyId id) const {
    const auto found = bodyLookup_.find(id);
    return found != bodyLookup_.end() ? found->second.data() : nullptr;
}

VOLCANO_SIMULATION_END
