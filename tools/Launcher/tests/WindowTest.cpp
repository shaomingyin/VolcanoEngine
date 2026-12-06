#include <atomic>
#include <memory>

#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtQml/qqml.h>

#include <gtest/gtest.h>

#include <Volcano/Graphics/View.h>
#include <Volcano/Launcher/Window.h>
#include <Volcano/Local/SceneView.h>
#include <Volcano/Simulation/Gameplay.h>
#include <Volcano/World/ColorEnvironment.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/Model.h>
#include <Volcano/World/Scene.h>

using namespace Volcano::Launcher;

static std::atomic<bool> createdOnSceneThread(false);
static std::atomic<bool> destroyedOnSceneThread(false);
static std::atomic<bool> modelAttached(false);
static std::atomic<bool> modelDetached(false);
static std::atomic<bool> gameplayBusy(false);
static std::atomic<bool> qmlKeyDown(false);
static std::atomic<bool> qmlKeyUp(false);
static std::atomic<bool> qmlMouseDown(false);
static std::atomic<bool> qmlMouseUp(false);

class RedEnvironment: public Volcano::World::ColorEnvironment {
public:
    explicit RedEnvironment(QObject* parent = nullptr) : ColorEnvironment(parent) {
        createdOnSceneThread = QThread::currentThread() != QCoreApplication::instance()->thread();
        setColor(QColor(Qt::red));
        QTimer::singleShot(150, this, [this] {
            gameplayBusy = true;
            QThread::msleep(200);
            gameplayBusy = false;
            setColor(QColor(Qt::green));
        });
    }
    ~RedEnvironment() override {
        destroyedOnSceneThread = QThread::currentThread() != QCoreApplication::instance()->thread();
    }
};

class SceneDriver: public QObject {
public:
    explicit SceneDriver(QObject* parent = nullptr) : QObject(parent) {
        QTimer::singleShot(500, this, [this] {
            const auto* entity = qobject_cast<Volcano::World::Entity*>(this->parent());
            const auto* scene = entity ? entity->parent() : nullptr;
            if (scene) {
                qmlKeyDown = scene->property("sawKeyDown").toBool();
                qmlKeyUp = scene->property("sawKeyUp").toBool();
                qmlMouseDown = scene->property("sawMouseDown").toBool();
                qmlMouseUp = scene->property("sawMouseUp").toBool();
            }
        });
        QTimer::singleShot(100, this, [this] {
            auto* entity = qobject_cast<Volcano::World::Entity*>(this->parent());
            if (!entity) {
                return;
            }
            Volcano::World::Model model;
            entity->appendComponent(&model);
            modelAttached = entity->components().contains(&model);
            entity->removeLastComponent();
            modelDetached = !entity->components().contains(&model);
        });
    }
};

TEST(LauncherWindow, LoadsSceneAndPresentsFrames) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("Scene.qml")));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    const QByteArray qml = R"(
        import QtQml 2.0
        import Volcano.World 1.0
        import LauncherTest 1.0
        Scene {
            id: root
            property bool sawKeyDown: false
            property bool sawKeyUp: false
            property bool sawMouseDown: false
            property bool sawMouseUp: false
            environment: RedEnvironment {}
            Entity {
                Camera {}
                SceneDriver {}
                Connections {
                    target: input
                    function onKeyPressed(key, autoRepeat) {
                        if (key === Qt.Key_A && !autoRepeat) root.sawKeyDown = input.isKeyDown(key)
                    }
                    function onKeyReleased(key, autoRepeat) {
                        if (key === Qt.Key_A && !autoRepeat) root.sawKeyUp = !input.isKeyDown(key)
                    }
                    function onMousePressed(button, position) {
                        root.sawMouseDown = input.isMouseButtonDown(button) && position.x === 25 && position.y === 30
                    }
                    function onMouseReleased(button, position) {
                        root.sawMouseUp = !input.isMouseButtonDown(button)
                    }
                }
            }
        }
    )";
    ASSERT_EQ(file.write(qml), qml.size());
    file.close();
    QByteArray name("LauncherTests");
    char* argv[] = {name.data(), nullptr};
    int argc = 1;
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(format);
    {
        QGuiApplication application(argc, argv);
        Volcano::Simulation::Gameplay::registerQmlTypes();
        qmlRegisterType<RedEnvironment>("LauncherTest", 1, 0, "RedEnvironment");
        qmlRegisterType<SceneDriver>("LauncherTest", 1, 0, "SceneDriver");
        Window window(QUrl::fromLocalFile(file.fileName()));
        bool captured = false;
        int frames = 0;
        int guiEventsDuringGameplay = 0;
        int framesDuringGameplay = 0;
        QTimer probe;
        QObject::connect(&probe, &QTimer::timeout, &application, [&] {
            if (gameplayBusy) {
                ++guiEventsDuringGameplay;
            }
        });
        probe.start(5);
        QObject::connect(&window, &QOpenGLWindow::frameSwapped, &application, [&] {
            ++frames;
            if (gameplayBusy) {
                ++framesDuringGameplay;
            }
        });
        QTimer::singleShot(80, &application, [&] {
            QKeyEvent press(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &press);
            QMouseEvent mouse(QEvent::MouseButtonPress, QPointF(25, 30), QPointF(25, 30),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &mouse);
        });
        QTimer::singleShot(120, &application, [&] {
            QKeyEvent release(QEvent::KeyRelease, Qt::Key_A, Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &release);
            QMouseEvent mouse(QEvent::MouseButtonRelease, QPointF(25, 30), QPointF(25, 30),
                              Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &mouse);
        });
        QTimer::singleShot(650, &application, [&] {
            EXPECT_EQ(window.format().swapInterval(), 1);
            const auto frame = window.grabFramebuffer();
            if (!frame.isNull()) {
                captured = true;
                const auto color = frame.pixelColor(frame.width() / 2, frame.height() / 2);
                EXPECT_LT(color.red(), 50);
                EXPECT_GT(color.green(), 200);
                EXPECT_LT(color.blue(), 50);
            }
            window.close();
        });
        window.show();
        EXPECT_EQ(application.exec(), 0);
        EXPECT_TRUE(captured);
        EXPECT_GT(frames, 0);
        EXPECT_GT(guiEventsDuringGameplay, 0);
        EXPECT_GT(framesDuringGameplay, 0);
        EXPECT_TRUE(createdOnSceneThread);
        EXPECT_TRUE(modelAttached);
        EXPECT_TRUE(modelDetached);
        EXPECT_TRUE(qmlKeyDown);
        EXPECT_TRUE(qmlKeyUp);
        EXPECT_TRUE(qmlMouseDown);
        EXPECT_TRUE(qmlMouseUp);
    }
    EXPECT_TRUE(destroyedOnSceneThread);
}

TEST(LauncherWindow, ReportsInvalidScene) {
    QByteArray name("LauncherTests");
    char* argv[] = {name.data(), nullptr};
    int argc = 1;
    QGuiApplication application(argc, argv);
    Volcano::Simulation::Gameplay::registerQmlTypes();
    Window window(QUrl::fromLocalFile(QStringLiteral("/nonexistent/volcano-scene.qml")));
    bool failed = false;
    QObject::connect(&window, &Window::failed, &application, [&](const QString&) {
        failed = true;
    });
    window.show();
    application.exec();
    EXPECT_TRUE(failed);
}

TEST(LauncherWindow, ExchangesIndependentViewValues) {
    Volcano::World::Scene scene;
    Volcano::World::Entity entity(&scene);
    Volcano::World::Camera camera(&entity);
    const auto first = Volcano::Local::buildView(scene, camera, QRect(0, 0, 64, 64));
    auto copy = first;
    copy.viewport().setWidth(123);
    const auto second = Volcano::Local::buildView(scene, camera, QRect(0, 0, 64, 64));
    EXPECT_EQ(copy.viewport().width(), 123);
    EXPECT_EQ(first.viewport().width(), 64);
    EXPECT_EQ(second.viewport().width(), 64);
}
