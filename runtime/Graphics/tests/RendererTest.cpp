#include <array>
#include <memory>

#include <QDataStream>
#include <QFile>
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_3_3_Core>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QTemporaryDir>
#include <QVariant>
#include <QtQml/qqml.h>

#include <gtest/gtest.h>
#include <ktx.h>

#include <Volcano/Graphics/Renderer.h>
#include <Volcano/Local/SceneView.h>
#include <Volcano/Simulation/Gameplay.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/ColorEnvironment.h>
#include <Volcano/World/DirectionalLight.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/PointLight.h>
#include <Volcano/World/SpotLight.h>
#include <Volcano/World/Light.h>
#include <Volcano/World/Model.h>
#include <Volcano/World/Scene.h>
#include <Volcano/World/SkyboxEnvironment.h>

VOLCANO_GRAPHICS_BEGIN

TEST(GraphicsRenderer, BindsQmlModelsAndClearsAttachmentsOnRemoval) {
    int argc = 1;
    char name[] = "GraphicsTests";
    char* argv[] = {name, nullptr};
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    QGuiApplication application(argc, argv);
    Simulation::Gameplay::registerQmlTypes();
    qmlRegisterType<QQuickItem>("Volcano.GraphicsTests", 1, 0, "Item");
    World::Scene unconfiguredScene;
    EXPECT_EQ(unconfiguredScene.environment(), nullptr);
    QQmlEngine engine;
    const QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    QFile sourceFile(directory.filePath(QStringLiteral("Hud.qml")));
    ASSERT_TRUE(sourceFile.open(QIODevice::WriteOnly));
    const QByteArray sourceQml = "import Volcano.GraphicsTests 1.0\nItem { objectName: \"externalHud\" }";
    ASSERT_EQ(sourceFile.write(sourceQml), sourceQml.size());
    sourceFile.close();
    QQmlComponent qml(&engine);
    qml.setData(R"(
        import Volcano.World 1.0
        import Volcano.GraphicsTests 1.0
        Scene {
            environment: SkyboxEnvironment {
                source: "qrc:/environments/courtyard.ktx2"
                ambientLight { strength: 0.25 }
            }
            Entity {
                Camera {
                    fov: 60
                    aspectRatio: 1.5
                    overlay: Item {
                        objectName: "cameraHud"
                        Item { objectName: "status" }
                    }
                }
                DirectionalLight {}
                PointLight {}
                SpotLight {}
                Model { source: "file:///initial.model" }
            }
        }
    )", QUrl::fromLocalFile(directory.filePath(QStringLiteral("Scene.qml"))));
    ASSERT_TRUE(qml.isReady()) << qml.errorString().toStdString();
    const std::unique_ptr<QObject> object(qml.create());
    auto* scene = qobject_cast<World::Scene*>(object.get());
    ASSERT_NE(scene, nullptr) << qml.errorString().toStdString();
    auto* skybox = qobject_cast<World::SkyboxEnvironment*>(scene->environment());
    ASSERT_NE(skybox, nullptr);
    EXPECT_EQ(skybox->source(), QUrl("qrc:/environments/courtyard.ktx2"));
    EXPECT_FLOAT_EQ(skybox->ambientLight()->strength(), 0.25f);
    EXPECT_EQ(skybox->ambientLight()->color(), QColor(Qt::white));
    {
        QQmlComponent colorQml(&engine);
        colorQml.setData("import Volcano.World 1.0\nColorEnvironment {}", QUrl());
        ASSERT_TRUE(colorQml.isReady()) << colorQml.errorString().toStdString();
        const std::unique_ptr<QObject> colorObject(colorQml.create());
        auto* color = qobject_cast<World::ColorEnvironment*>(colorObject.get());
        ASSERT_NE(color, nullptr);
        scene->setEnvironment(color);
        EXPECT_EQ(scene->environment(), color);
        EXPECT_EQ(color->color(), QColor(Qt::black));
        EXPECT_FLOAT_EQ(color->ambientLight()->strength(), 0.0f);
    }
    EXPECT_EQ(scene->environment(), nullptr);
    scene->setEnvironment(skybox);
    ASSERT_EQ(scene->entityCount(), 1);
    auto* entity = scene->entityAt(0);
    ASSERT_EQ(entity->componentCount(), 5);
    auto* camera = qobject_cast<World::Camera*>(entity->componentAt(0));
    ASSERT_NE(camera, nullptr);
    ASSERT_NE(camera->overlay(), nullptr);
    const std::unique_ptr<QObject> inlineOverlay(camera->overlay()->create());
    auto* overlay = qobject_cast<QQuickItem*>(inlineOverlay.get());
    ASSERT_NE(overlay, nullptr);
    EXPECT_EQ(overlay->objectName(), QStringLiteral("cameraHud"));
    ASSERT_EQ(overlay->childItems().size(), 1);
    EXPECT_EQ(overlay->childItems().first()->objectName(), QStringLiteral("status"));
    EXPECT_EQ(overlay->parentItem(), nullptr);
    {
        QQmlComponent replacement(&engine);
        camera->setOverlay(&replacement);
        EXPECT_EQ(camera->overlay(), &replacement);
    }
    EXPECT_EQ(camera->overlay(), nullptr);

    QQmlComponent externalCameraQml(&engine);
    externalCameraQml.setData(R"(
        import Volcano.World 1.0
        Camera { overlay: Qt.createComponent("Hud.qml") }
    )", QUrl::fromLocalFile(directory.filePath(QStringLiteral("ExternalCamera.qml"))));
    ASSERT_TRUE(externalCameraQml.isReady()) << externalCameraQml.errorString().toStdString();
    const std::unique_ptr<QObject> externalCameraObject(externalCameraQml.create());
    const auto* externalCamera = qobject_cast<World::Camera*>(externalCameraObject.get());
    ASSERT_NE(externalCamera, nullptr) << externalCameraQml.errorString().toStdString();
    ASSERT_NE(externalCamera->overlay(), nullptr);
    ASSERT_TRUE(externalCamera->overlay()->isReady()) << externalCamera->overlay()->errorString().toStdString();
    const std::unique_ptr<QObject> externalOverlay(externalCamera->overlay()->create());
    auto* externalItem = qobject_cast<QQuickItem*>(externalOverlay.get());
    ASSERT_NE(externalItem, nullptr);
    EXPECT_EQ(externalItem->objectName(), QStringLiteral("externalHud"));
    QMatrix4x4 projection;
    projection.perspective(60.0f, 1.5f, camera->nearPlane(), camera->farPlane());
    EXPECT_EQ(camera->projectionMatrix(), projection);
    for (qsizetype index = 1; index < 4; ++index) {
        EXPECT_NE(qobject_cast<World::Light*>(entity->componentAt(index)), nullptr);
    }
    auto* component = qobject_cast<World::Model*>(entity->componentAt(4));
    ASSERT_NE(component, nullptr);
    EXPECT_EQ(component->source(), QUrl("file:///initial.model"));

    QOpenGLContext context;
    if (!context.create()) {
        GTEST_SKIP() << "The Qt platform has no OpenGL context";
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if (!surface.isValid()) {
        GTEST_SKIP() << "The Qt platform has no usable offscreen OpenGL surface";
    }

    ASSERT_TRUE(context.makeCurrent(&surface));
    auto renderer = std::make_unique<Renderer>();
    context.doneCurrent();

    component->setSource(QUrl("file:///replacement.model"));
    entity->transform().setTranslation(QVector3D(1, 2, 3));
    std::array<GLint, 4> renderedViewport{};
    ASSERT_TRUE(context.makeCurrent(&surface));
    renderer->render(Volcano::Local::buildView(*scene, *camera, QRect(0, 0, 10, 10)));
    renderer->render(Volcano::Local::buildView(*scene, *camera, QRect(3, 5, 64, 48)));
    context.functions()->glGetIntegerv(GL_VIEWPORT, renderedViewport.data());
    EXPECT_EQ(renderedViewport, (std::array<GLint, 4>{3, 5, 64, 48}));
    const auto extracted = Volcano::Local::buildView(*scene, *camera, QRect(3, 5, 64, 48));
    ASSERT_EQ(extracted.models.size(), 1u);
    EXPECT_EQ(extracted.models.front().source, QUrl("file:///replacement.model"));
    EXPECT_NO_THROW(renderer->render(extracted));
    context.doneCurrent();

    scene->removeLastEntity();
    EXPECT_TRUE(Volcano::Local::buildView(*scene, *camera, QRect(3, 5, 64, 48)).models.empty());
    scene->appendEntity(entity);
    EXPECT_EQ(Volcano::Local::buildView(*scene, *camera, QRect(3, 5, 64, 48)).models.size(), 1u);
    ASSERT_TRUE(context.makeCurrent(&surface));
    renderer.reset();
    context.doneCurrent();
}

TEST(GraphicsRenderer, DrawsKtx2CubemapsAndSkipsMissingEnvironments) {
    int argc = 1;
    char name[] = "GraphicsTests";
    char* argv[] = {name, nullptr};
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    QGuiApplication application(argc, argv);
    QOpenGLContext context;
    QSurfaceFormat format;
    format.setVersion(3, 2);
    format.setProfile(QSurfaceFormat::CoreProfile);
    context.setFormat(format);
    if (!context.create() || context.format().version() < std::pair{3, 2}) {
        GTEST_SKIP() << "The Qt platform has no OpenGL 3.2 context";
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if (!surface.isValid() || !context.makeCurrent(&surface)) {
        GTEST_SKIP() << "The Qt platform has no usable offscreen OpenGL surface";
    }

    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("sky.ktx2"));
    ktxTextureCreateInfo info{};
    info.vkFormat = 37; // VK_FORMAT_R8G8B8A8_UNORM
    info.baseWidth = info.baseHeight = info.baseDepth = 1;
    info.numDimensions = 2;
    info.numLevels = info.numLayers = 1;
    info.numFaces = 6;
    ktxTexture2* rawTexture = nullptr;
    ASSERT_EQ(ktxTexture2_Create(&info, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &rawTexture), KTX_SUCCESS);
    const std::unique_ptr<ktxTexture2, decltype(&ktxTexture2_Destroy)> texture(rawTexture, ktxTexture2_Destroy);
    using Pixel = std::array<ktx_uint8_t, 4>;
    constexpr Pixel red{255, 0, 0, 255};
    constexpr Pixel green{0, 255, 0, 255};
    constexpr Pixel blue{0, 0, 255, 255};
    for (unsigned face = 0; face < info.numFaces; ++face) {
        const auto& value = face == 0 ? red : green;
        ASSERT_EQ(ktxTexture_SetImageFromMemory(ktxTexture(texture.get()), 0, 0, face, value.data(), value.size()),
                  KTX_SUCCESS);
    }
    ASSERT_EQ(ktxTexture2_WriteToNamedFile(texture.get(), path.toUtf8().constData()), KTX_SUCCESS);

    World::Scene scene;
    World::Camera camera;
    World::SkyboxEnvironment skybox;
    World::ColorEnvironment color;
    Renderer renderer;
    QOpenGLFramebufferObject framebuffer(16, 16);
    ASSERT_TRUE(framebuffer.bind());
    auto& gl = *context.functions();
    gl.glEnable(GL_DEPTH_TEST);
    const auto draw = [&] {
        gl.glClearColor(0, 0, 1, 1);
        gl.glClear(GL_COLOR_BUFFER_BIT);
        renderer.render(Volcano::Local::buildView(scene, camera, QRect(0, 0, 16, 16)));
        Pixel pixel{};
        gl.glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        EXPECT_TRUE(gl.glIsEnabled(GL_DEPTH_TEST));
        EXPECT_EQ(gl.glGetError(), GL_NO_ERROR);
        return pixel;
    };

    EXPECT_EQ(draw(), blue);
    skybox.setSource(QUrl::fromLocalFile(path));
    scene.setEnvironment(&skybox);
    EXPECT_EQ(draw(), green);
    camera.lookAt(QVector3D(2, 3, 4), QVector3D(3, 3, 4), QVector3D(0, 1, 0));
    EXPECT_EQ(draw(), red);
    skybox.setSource(QUrl::fromLocalFile(directory.filePath(QStringLiteral("missing.ktx2"))));
    EXPECT_EQ(draw(), blue);
    color.setColor(Qt::red);
    scene.setEnvironment(&color);
    EXPECT_EQ(draw(), red);
    scene.setEnvironment(nullptr);
    EXPECT_EQ(draw(), blue);
    scene.setEnvironment(&color);
    EXPECT_EQ(draw(), red);
}

TEST(GraphicsRenderer, ShadesOpaqueAndTransparentModelResourcesInBothModes) {
    int argc = 1;
    char name[] = "GraphicsTests";
    char* argv[] = {name, nullptr};
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    QGuiApplication application(argc, argv);
    QOpenGLContext context;
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    context.setFormat(format);
    if (!context.create() || context.format().version() < std::pair{3, 3}) {
        GTEST_SKIP() << "The Qt platform has no OpenGL 3.3 context";
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if (!surface.isValid() || !context.makeCurrent(&surface)) {
        GTEST_SKIP() << "The Qt platform has no usable offscreen OpenGL surface";
    }

    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    QByteArray vertices;
    QDataStream data(&vertices, QIODevice::WriteOnly);
    data.setByteOrder(QDataStream::LittleEndian);
    data.setFloatingPointPrecision(QDataStream::SinglePrecision);
    data << -1.0f << -1.0f << 0.0f << 1.0f << -1.0f << 0.0f << 0.0f << 1.0f << 0.0f;
    const auto makeModel = [&](const QString& name, const QByteArray& mode, const QByteArray& color) {
        QByteArray json = R"({
            "asset":{"version":"2.0"},
            "scenes":[{"nodes":[0]}],"scene":0,"nodes":[{"mesh":0}],
            "meshes":[{"primitives":[{"attributes":{"POSITION":0},"material":0}]}],
            "materials":[{"alphaMode":"%mode%","pbrMetallicRoughness":{
                "baseColorFactor":%color%,"metallicFactor":0,"roughnessFactor":1}}],
            "buffers":[{"uri":"data:application/octet-stream;base64,%vertices%","byteLength":36}],
            "bufferViews":[{"buffer":0,"byteLength":36}],
            "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3",
                          "min":[-1,-1,0],"max":[1,1,0]}]
        })";
        json.replace("%mode%", mode).replace("%color%", color).replace("%vertices%", vertices.toBase64());
        QFile file(directory.filePath(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(json) != json.size()) {
            return QUrl{};
        }
        return QUrl::fromLocalFile(file.fileName());
    };
    const auto red = makeModel(QStringLiteral("opaque.gltf"), "OPAQUE", "[1,0,0,1]");
    const auto green = makeModel(QStringLiteral("blend.gltf"), "BLEND", "[0,1,0,0.5]");
    const auto masked = makeModel(QStringLiteral("mask.gltf"), "MASK", "[0,0,1,0.25]");
    ASSERT_FALSE(red.isEmpty());
    ASSERT_FALSE(green.isEmpty());
    ASSERT_FALSE(masked.isEmpty());

    World::Scene scene;
    World::Camera camera;
    World::DirectionalLight light;
    World::Entity lightEntity, opaqueEntity, transparentEntity, maskedEntity;
    World::Model opaque, transparent, mask;
    EXPECT_EQ(light.color(), QColor(Qt::white));
    light.setDirection(QVector3D(0, 0, -1));
    light.setStrength(4);
    lightEntity.appendComponent(&light);
    opaque.setSource(red);
    opaqueEntity.transform().setTranslation(QVector3D(0, 0, -3));
    opaqueEntity.appendComponent(&opaque);
    transparent.setSource(green);
    transparentEntity.appendComponent(&transparent);
    mask.setSource(masked);
    maskedEntity.transform().setTranslation(QVector3D(0, 0, -1.5f));
    maskedEntity.appendComponent(&mask);
    scene.appendEntity(&lightEntity);
    scene.appendEntity(&opaqueEntity);
    scene.appendEntity(&transparentEntity);
    scene.appendEntity(&maskedEntity);
    Renderer renderer;
    QOpenGLFramebufferObject framebuffer(32, 32);
    EXPECT_EQ(&renderer.gl<>(), context.extraFunctions());
    EXPECT_EQ(&renderer.gl<QOpenGLFunctions>(), context.functions());
    EXPECT_EQ(&renderer.gl<QOpenGLFunctions_3_3_Core>(),
              QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(&context));
    ASSERT_TRUE(framebuffer.bind());
    auto& gl = *context.functions();
    using Pixel = std::array<GLubyte, 4>;
    const auto draw = [&](Renderer::ShadingMode mode) {
        gl.glClearColor(0, 0, 0, 1);
        gl.glClear(GL_COLOR_BUFFER_BIT);
        renderer.render(Volcano::Local::buildView(scene, camera, QRect(0, 0, 32, 32)), mode);
        Pixel pixel{};
        gl.glReadPixels(16, 16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        EXPECT_EQ(gl.glGetError(), GL_NO_ERROR);
        GLint framebufferId = 0;
        gl.glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebufferId);
        EXPECT_EQ(static_cast<GLuint>(framebufferId), framebuffer.handle());
        return pixel;
    };

    World::DirectionalLight secondLight;
    secondLight.setDirection(QVector3D(0, 0, -1));
    secondLight.setStrength(4);
    for (const auto mode: {Renderer::ShadingMode::Forward, Renderer::ShadingMode::Deferred}) {
        transparentEntity.transform().setTranslation(QVector3D(0, 0, -4));
        const auto single = draw(mode);
        lightEntity.appendComponent(&secondLight);
        const auto combined = draw(mode);
        EXPECT_GT(combined[0], single[0]);
        lightEntity.removeLastComponent();
    }

    World::PointLight point;
    World::SpotLight spot;
    World::Entity localLightEntity;
    localLightEntity.transform().setTranslation(QVector3D(0, 0, -1));
    scene.appendEntity(&localLightEntity);
    point.setStrength(16);
    spot.setStrength(16);
    spot.setDirection(QVector3D(0, 0, -1));
    World::ColorEnvironment environment;
    scene.setEnvironment(&environment);
    for (const auto mode: {Renderer::ShadingMode::Forward, Renderer::ShadingMode::Deferred}) {
        light.setStrength(0);
        transparentEntity.transform().setTranslation(QVector3D(0, 0, -4));
        const auto dark = draw(mode);
        localLightEntity.appendComponent(&point);
        const auto pointLit = draw(mode);
        EXPECT_GT(pointLit[0], dark[0] + 20);
        localLightEntity.removeLastComponent();
        localLightEntity.appendComponent(&spot);
        const auto spotLit = draw(mode);
        EXPECT_GT(spotLit[0], dark[0] + 20);
        spot.setDirection(QVector3D(0, 0, 1));
        const auto outsideCone = draw(mode);
        EXPECT_LT(outsideCone[0] + 20, spotLit[0]);
        spot.setDirection(QVector3D(0, 0, -1));
        localLightEntity.removeLastComponent();
        environment.ambientLight()->setStrength(0.5f);
        const auto ambientLit = draw(mode);
        EXPECT_GT(ambientLit[0], dark[0] + 20);
        environment.ambientLight()->setStrength(0);
    }
    light.setStrength(4);
    scene.setEnvironment(nullptr);

    Pixel forwardOpaque{};
    Pixel forwardMixed{};
    for (const auto mode: {Renderer::ShadingMode::Forward, Renderer::ShadingMode::Deferred}) {
        SCOPED_TRACE(static_cast<int>(mode));
        transparentEntity.transform().setTranslation(QVector3D(0, 0, -4));
        const auto hidden = draw(mode);
        EXPECT_GT(hidden[0], 120);
        EXPECT_LT(hidden[1], 65);
        EXPECT_LT(hidden[2], 65);
        transparentEntity.transform().setTranslation(QVector3D(0, 0, -2));
        const auto mixed = draw(mode);
        EXPECT_LT(mixed[0], hidden[0]);
        EXPECT_GT(mixed[1], hidden[1] + 40);
        EXPECT_LT(mixed[2], 65);
        if (mode == Renderer::ShadingMode::Forward) {
            forwardOpaque = hidden;
            forwardMixed = mixed;
        } else {
            for (std::size_t i = 0; i < hidden.size(); ++i) {
                EXPECT_NEAR(hidden[i], forwardOpaque[i], 2);
                EXPECT_NEAR(mixed[i], forwardMixed[i], 2);
            }
        }
    }
}

VOLCANO_GRAPHICS_END
