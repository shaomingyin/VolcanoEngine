#include <chrono>
#include <vector>

#include <QCoreApplication>
#include <QVector3D>

#include <gtest/gtest.h>

#include <Volcano/Physics/System.h>

using Volcano::Physics::System;

TEST(PhysicsSystem, SimulatesGravityAndBodyMotion) {
    int argc = 1;
    char name[] = "PhysicsTests";
    char* argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);

    System physics;
    physics.setGravity(QVector3D(0.0f, -9.81f, 0.0f));

    System::BodyDesc groundDesc;
    groundDesc.shape.type = System::ShapeType::Box;
    groundDesc.shape.halfExtents = QVector3D(10.0f, 0.5f, 10.0f);
    groundDesc.position = QVector3D(0.0f, -0.5f, 0.0f);
    groundDesc.motionType = System::MotionType::Static;
    groundDesc.objectLayer = 0;
    const auto groundId = physics.createBody(groundDesc);
    ASSERT_NE(groundId, System::invalidBodyId);

    System::BodyDesc sphereDesc;
    sphereDesc.shape.type = System::ShapeType::Sphere;
    sphereDesc.shape.radius = 0.5f;
    sphereDesc.position = QVector3D(0.0f, 3.0f, 0.0f);
    sphereDesc.motionType = System::MotionType::Dynamic;
    sphereDesc.objectLayer = 1;
    const auto sphereId = physics.createBody(sphereDesc);
    ASSERT_NE(sphereId, System::invalidBodyId);

    for (int i = 0; i < 15; ++i) {
        physics.update(std::chrono::milliseconds(16));
    }

    QVector3D pos;
    QQuaternion rot;
    ASSERT_TRUE(physics.bodyTransform(sphereId, pos, rot));
    EXPECT_LT(pos.y(), 3.0f);

    physics.destroyBody(sphereId);
    EXPECT_FALSE(physics.bodyTransform(sphereId, pos, rot));
    physics.destroyBody(groundId);
}

TEST(PhysicsSystem, AppliesVelocityForceImpulseAndRaycast) {
    int argc = 1;
    char name[] = "PhysicsTests";
    char* argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);

    System physics;
    physics.setGravity(QVector3D());

    System::BodyDesc desc;
    desc.shape.type = System::ShapeType::Sphere;
    desc.shape.radius = 0.5f;
    desc.motionType = System::MotionType::Dynamic;
    desc.objectLayer = 1;
    const auto id = physics.createBody(desc);
    ASSERT_NE(id, System::invalidBodyId);

    EXPECT_TRUE(physics.setLinearVelocity(id, QVector3D(2.0f, 0.0f, 0.0f)));
    EXPECT_TRUE(physics.addForce(id, QVector3D(0.0f, 5.0f, 0.0f)));
    EXPECT_TRUE(physics.addImpulse(id, QVector3D(0.0f, 0.0f, 1.0f)));

    System::RayHit hit;
    ASSERT_TRUE(physics.castRay(QVector3D(0.0f, 0.0f, 3.0f), QVector3D(0.0f, 0.0f, -6.0f), hit));
    EXPECT_EQ(hit.body, id);
    EXPECT_GT(hit.fraction, 0.0f);
    EXPECT_LT(hit.fraction, 1.0f);

    physics.update(std::chrono::milliseconds(50));
    QVector3D pos;
    QQuaternion rot;
    ASSERT_TRUE(physics.bodyTransform(id, pos, rot));
    EXPECT_GT(pos.x(), 0.0f);
}

TEST(PhysicsSystem, EmitsContactSignals) {
    int argc = 1;
    char name[] = "PhysicsTests";
    char* argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);

    System physics;
    physics.setGravity(QVector3D(0.0f, -20.0f, 0.0f));

    std::vector<std::pair<System::BodyId, System::BodyId>> started;
    QObject::connect(&physics, &System::contactStarted, &physics,
                     [&](System::BodyId first, System::BodyId second) { started.emplace_back(first, second); });

    System::BodyDesc floorDesc;
    floorDesc.shape.type = System::ShapeType::Box;
    floorDesc.shape.halfExtents = QVector3D(5.0f, 0.5f, 5.0f);
    floorDesc.position = QVector3D(0.0f, -0.5f, 0.0f);
    floorDesc.motionType = System::MotionType::Static;
    floorDesc.objectLayer = 0;
    const auto floorId = physics.createBody(floorDesc);

    System::BodyDesc ballDesc;
    ballDesc.shape.type = System::ShapeType::Sphere;
    ballDesc.shape.radius = 0.5f;
    ballDesc.position = QVector3D(0.0f, 0.6f, 0.0f);
    ballDesc.motionType = System::MotionType::Dynamic;
    ballDesc.objectLayer = 1;
    const auto ballId = physics.createBody(ballDesc);

    for (int i = 0; i < 30 && started.empty(); ++i) {
        physics.update(std::chrono::milliseconds(16));
    }

    ASSERT_FALSE(started.empty());
    EXPECT_TRUE((started.front().first == floorId && started.front().second == ballId)
                || (started.front().first == ballId && started.front().second == floorId));
}
