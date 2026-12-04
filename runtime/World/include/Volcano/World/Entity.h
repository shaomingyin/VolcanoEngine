//
//
#ifndef VOLCANO_WORLD_ENTITY_H
#define VOLCANO_WORLD_ENTITY_H

#include <QList>
#include <QMatrix4x4>
#include <QQmlListProperty>
#include <QObject>

#include <Volcano/World/Common.h>
#include <Volcano/World/Transform.h>

VOLCANO_WORLD_BEGIN

class World;

class Entity: public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(Transform* transform READ qmlTransform)
    Q_PROPERTY(QQmlListProperty<QObject> components READ qmlComponents)
    Q_CLASSINFO("DefaultProperty", "components")

public:
    Entity(QObject* parent = nullptr);
    ~Entity() override;

public:
    bool isEnabled() const noexcept;
    void setEnabled(bool v) noexcept;
    Transform& transform() noexcept;
    const Transform& transform() const noexcept;
    const QObjectList& components() const noexcept;
    void appendComponent(QObject* p);
    QObject* componentAt(qsizetype i);
    void clearComponents();
    qsizetype componentCount() noexcept;
    void removeLastComponent();
    void replaceComponent(qsizetype i, QObject* p);
    QQmlListProperty<QObject> qmlComponents();

signals:
    void enabledChanged(bool v);
    void componentAdded(QObject* p);
    void componentRemoved(QObject* p);

private:
    Transform* qmlTransform() noexcept;
    void handleComponentDestroyed(QObject* component);

    bool enabled_;
    Transform transform_;
    QObjectList components_;
};

VOLCANO_WORLD_END

#endif // VOLCANO_WORLD_ENTITY_H
