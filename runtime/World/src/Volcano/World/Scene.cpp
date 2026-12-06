//
//
#include <Volcano/World/Scene.h>

VOLCANO_WORLD_BEGIN

Scene::Scene(QObject* parent)
    : QObject(parent)
    , gravity_(0.0f, -9.81f, 0.0f)
    , camera_()
    , environment_()
    , entities_() {
}

Scene::~Scene() {
    emit aboutToBeDestroyed();
    clearEntities();
}

const QVector3D& Scene::gravity() const noexcept {
    return gravity_;
}

void Scene::setGravity(const QVector3D& gravity) {
    if (gravity_ != gravity) {
        gravity_ = gravity;
        emit gravityChanged(gravity_);
    }
}

Camera* Scene::camera() const noexcept {
    return camera_;
}

void Scene::setCamera(Camera* camera) {
    if (camera_ == camera) {
        return;
    }
    if (camera_) {
        disconnect(camera_, &QObject::destroyed, this, nullptr);
    }
    camera_ = camera;
    if (camera_) {
        connect(camera_, &QObject::destroyed, this, [this] { emit cameraChanged(nullptr); });
    }
    emit cameraChanged(camera_);
}

Environment* Scene::environment() const noexcept {
    return environment_;
}

void Scene::setEnvironment(Environment* environment) {
    if (environment_ == environment) {
        return;
    }
    if (environment_) {
        disconnect(environment_, &QObject::destroyed, this, nullptr);
    }
    environment_ = environment;
    if (environment_) {
        connect(environment_, &QObject::destroyed, this, [this] { emit environmentChanged(nullptr); });
    }
    emit environmentChanged(environment_);
}

const EntityList& Scene::entities() const noexcept {
    return entities_;
}

void Scene::visitComponents(const std::function<void(const Entity&, QObject&)>& handler) const {
    for (auto* entity: entities_) {
        for (auto* component: entity->components()) {
            if (component) {
                handler(*entity, *component);
            }
        }
    }
}

void Scene::appendEntity(Entity* p) {
    entities_.append(p);
    handleEntityAdded(p);
}

Entity* Scene::entityAt(qsizetype i) {
    return entities_.at(i);
}

void Scene::clearEntities() {
    for (Entity* p: entities_) {
        handleEntityRemoved(p);
    }
    entities_.clear();
}

qsizetype Scene::entityCount() noexcept {
    return entities_.count();
}

void Scene::removeLastEntity() {
    if (!entities_.isEmpty()) {
        handleEntityRemoved(entities_.last());
        entities_.removeLast();
    }
}

void Scene::replaceEntity(qsizetype i, Entity* p) {
    if (0 <= i && i < entities_.count()) {
        handleEntityRemoved(entities_.at(i));
        entities_.replace(i, p);
        handleEntityAdded(p);
    }
}

QQmlListProperty<Entity> Scene::qmlEntities() {
    return { this, this,
        [](QQmlListProperty<Entity>* prop, Entity* p) { reinterpret_cast<Scene*>(prop->data)->appendEntity(p); },
        [](QQmlListProperty<Entity>* prop) { return reinterpret_cast<Scene*>(prop->data)->entityCount(); },
        [](QQmlListProperty<Entity>* prop, qsizetype i) { return reinterpret_cast<Scene*>(prop->data)->entityAt(i); },
        [](QQmlListProperty<Entity>* prop) { reinterpret_cast<Scene*>(prop->data)->clearEntities(); },
        [](QQmlListProperty<Entity>* prop, qsizetype i, Entity* p) { reinterpret_cast<Scene*>(prop->data)->replaceEntity(i, p); },
        [](QQmlListProperty<Entity>* prop) { reinterpret_cast<Scene*>(prop->data)->removeLastEntity(); }
    };
}

void Scene::handleEntityAdded(Entity* entity) {
    auto& components = entity->components();
    for (auto& component: components) {
        emit componentAdded(entity, component);
    }
    connect(entity, &Entity::componentAdded, this, [this, entity](QObject* component) {
        handleComponentAdded(entity, component);
    });
    connect(entity, &Entity::componentRemoved, this, [this, entity](QObject* component) {
        handleComponentRemoved(entity, component);
    });
    connect(entity, &QObject::destroyed, this, [this, entity] {
        entities_.removeAll(entity);
    });
    emit entityAdded(entity);
}

void Scene::handleComponentAdded(Entity* entity, QObject* component) {
    emit componentAdded(entity, component);
}

void Scene::handleEntityRemoved(Entity* entity) {
    disconnect(entity, &Entity::componentAdded, this, nullptr);
    disconnect(entity, &Entity::componentRemoved, this, nullptr);
    disconnect(entity, &QObject::destroyed, this, nullptr);
    auto& components = entity->components();
    for (auto& component: components) {
        emit componentRemoved(entity, component);
    }
    emit entityRemoved(entity);
}

void Scene::handleComponentRemoved(Entity* entity, QObject* component) {
    emit componentRemoved(entity, component);
}

VOLCANO_WORLD_END
