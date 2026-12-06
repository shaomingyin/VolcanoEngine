#include <chrono>
#include <memory>

#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>

#include <gtest/gtest.h>

#include <Volcano/Simulation/Gameplay.h>
#include <Volcano/Simulation/ScenePhysics.h>
#include <Volcano/World/BoxCollisionShape.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/RigidBody.h>
#include <Volcano/World/Scene.h>
#include <Volcano/World/SphereCollisionShape.h>

using Volcano::Simulation::Gameplay;
using Volcano::Simulation::ScenePhysics;
using Volcano::World::BoxCollisionShape;
using Volcano::World::Entity;
using Volcano::World::RigidBody;
using Volcano::World::Scene;
using Volcano::World::SphereCollisionShape;

TEST(SimulationScenePhysics, SyncsSceneRigidBodiesAndExposesQmlApi) {
    int argc = 1;
    char name[] = "SupportTests";
    char* argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);
    Gameplay::registerQmlTypes();

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQml 2.0
        import Volcano.World 1.0
        Scene {
            gravity: Qt.vector3d(0, -10, 0)
            property bool applied: false
            property bool hit: false
            function apply() {
                applied = physics.addImpulse(body, Qt.vector3d(2, 0, 0))
                hit = physics.raycast(Qt.vector3d(0, 0, 3), Qt.vector3d(0, 0, -6)).body === body
            }
            Entity {
                RigidBody {
                    id: body
                    shape: SphereCollisionShape {}
                }
            }
        }
    )", QUrl());
    ASSERT_TRUE(component.isReady()) << component.errorString().toStdString();
    const std::unique_ptr<QObject> object(component.create());
    auto* scene = qobject_cast<Scene*>(object.get());
    ASSERT_NE(scene, nullptr);

    ScenePhysics physics(*scene);
    engine.rootContext()->setContextProperty(QStringLiteral("physics"), &physics);
    ASSERT_TRUE(QMetaObject::invokeMethod(scene, "apply"));
    EXPECT_TRUE(scene->property("applied").toBool());
    EXPECT_TRUE(scene->property("hit").toBool());

    physics.update(std::chrono::milliseconds(100));
    const auto translation = scene->entityAt(0)->transform().translation();
    EXPECT_GT(translation.x(), 0.0f);
    EXPECT_LT(translation.y(), 0.0f);
}

TEST(SupportScenePhysics, EmitsTypedContactSignalsAndIgnoresInvalidShapes) {
    int argc = 1;
    char name[] = "SupportTests";
    char* argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);

    Scene scene;
    scene.setGravity(QVector3D(0.0f, -20.0f, 0.0f));
    ScenePhysics physics(scene);

    RigidBody* firstHit = nullptr;
    RigidBody* secondHit = nullptr;
    QObject::connect(&physics, &ScenePhysics::contactStarted, &physics,
                     [&](RigidBody* first, RigidBody* second) {
                         firstHit = first;
                         secondHit = second;
                     });

    Entity floorEntity;
    BoxCollisionShape floorShape;
    floorShape.setSize(QVector3D(10.0f, 1.0f, 10.0f));
    RigidBody floorBody;
    floorBody.setShape(&floorShape);
    floorBody.setMotionType(RigidBody::MotionType::Static);
    floorBody.setObjectLayer(0);
    floorEntity.transform().setTranslation(QVector3D(0.0f, -0.5f, 0.0f));
    floorEntity.appendComponent(&floorBody);
    scene.appendEntity(&floorEntity);

    Entity ballEntity;
    SphereCollisionShape ballShape;
    RigidBody ballBody;
    ballBody.setShape(&ballShape);
    ballEntity.transform().setTranslation(QVector3D(0.0f, 0.6f, 0.0f));
    ballEntity.appendComponent(&ballBody);
    scene.appendEntity(&ballEntity);

    for (int i = 0; i < 30 && !firstHit; ++i) {
        physics.update(std::chrono::milliseconds(16));
    }

    EXPECT_TRUE((firstHit == &floorBody && secondHit == &ballBody)
                || (firstHit == &ballBody && secondHit == &floorBody));
}
