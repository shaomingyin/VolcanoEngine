//
//
#ifndef VOLCANO_WORLD_SCENE_H
#define VOLCANO_WORLD_SCENE_H

#include <functional>

#include <QList>
#include <QQmlListProperty>
#include <QObject>
#include <QPointer>
#include <QVector3D>

#include <Volcano/World/Camera.h>
#include <Volcano/World/Common.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/Environment.h>

VOLCANO_WORLD_BEGIN

using EntityList = QList<Entity*>;

class Scene: public QObject {
    Q_OBJECT
    Q_PROPERTY(QVector3D gravity READ gravity WRITE setGravity NOTIFY gravityChanged)
    Q_PROPERTY(Camera* camera READ camera WRITE setCamera NOTIFY cameraChanged)
    Q_PROPERTY(Environment* environment READ environment WRITE setEnvironment NOTIFY environmentChanged)
    Q_PROPERTY(QQmlListProperty<Entity> entities READ qmlEntities)
    Q_CLASSINFO("DefaultProperty", "entities")

public:
    Scene(QObject* parent = nullptr);
    ~Scene() override;

public:
    const QVector3D& gravity() const noexcept;
    void setGravity(const QVector3D& gravity);
    Camera* camera() const noexcept;
    void setCamera(Camera* camera);
    Environment* environment() const noexcept;
    void setEnvironment(Environment* environment);
    const EntityList& entities() const noexcept;
    // Visits non-null components in scene order. Keep membership stable during the visit.
    void visitComponents(const std::function<void(const Entity&, QObject&)>& handler) const;
    void appendEntity(Entity* p);
    Entity* entityAt(qsizetype i);
    void clearEntities();
    qsizetype entityCount() noexcept;
    void removeLastEntity();
    void replaceEntity(qsizetype i, Entity* p);
    QQmlListProperty<Entity> qmlEntities();

signals:
    void aboutToBeDestroyed();
    void gravityChanged(const QVector3D& gravity);
    void cameraChanged(Camera* camera);
    void environmentChanged(Environment* environment);
    void entityAdded(Entity* p);
    void entityRemoved(Entity* p);
    void componentAdded(Entity* entity, QObject *component);
    void componentRemoved(Entity* entity, QObject *component);

private:
    void handleEntityAdded(Entity* entity);
    void handleComponentAdded(Entity* entity, QObject* component);
    void handleEntityRemoved(Entity* entity);
    void handleComponentRemoved(Entity* entity, QObject* component);

private:
    QVector3D gravity_;
    QPointer<Camera> camera_;
    QPointer<Environment> environment_;
    EntityList entities_;
};

VOLCANO_WORLD_END

#endif // VOLCANO_WORLD_SCENE_H
