#ifndef VOLCANO_LAUNCHER_WINDOW_H
#define VOLCANO_LAUNCHER_WINDOW_H

#include <functional>
#include <memory>
#include <mutex>

#include <QOpenGLWindow>
#include <QRect>
#include <QThread>
#include <QUrl>

#include <Volcano/Graphics/Renderer.h>
#include <Volcano/Graphics/View.h>
#include <Volcano/Launcher/Common.h>
#include <Volcano/Simulation/Gameplay.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/Scene.h>

VOLCANO_LAUNCHER_BEGIN

class Window: public QOpenGLWindow {
    Q_OBJECT

public:
    using GameplayFactory = std::function<std::unique_ptr<Simulation::Gameplay>(
        const QUrl&, Simulation::Gameplay::UpdateHandler)>;

    explicit Window(const QUrl& source, GameplayFactory gameplayFactory = {}, QWindow* parent = nullptr);
    ~Window() override;

public:
    void releaseGraphics();

signals:
    void failed(const QString& message);

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    bool event(QEvent* event) override;

private:
    void syncViewport();
    void handleSceneUpdated(const World::Scene& scene, const World::Camera* camera);

private:
    QUrl source_;
    GameplayFactory gameplayFactory_;
    QThread gameplayThread_;
    std::mutex gameplayMutex_;
    Simulation::Gameplay* gameplay_;
    std::mutex viewMutex_;
    QRect lastViewport_;
    std::unique_ptr<Graphics::View> pendingView_;
    bool viewPending_;
    bool hasPublishedView_;
    std::unique_ptr<Graphics::Renderer> renderer_;
    std::unique_ptr<Graphics::View> view_;
    bool gameplayStarted_;
};

VOLCANO_LAUNCHER_END

#endif // VOLCANO_LAUNCHER_WINDOW_H
