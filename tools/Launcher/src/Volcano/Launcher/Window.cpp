#include <Volcano/Launcher/Window.h>

#include <utility>

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QWheelEvent>

#include <Volcano/Local/SceneView.h>
#include <Volcano/Simulation/Input.h>

VOLCANO_LAUNCHER_BEGIN

Window::Window(const QUrl& source, GameplayFactory gameplayFactory, QWindow* parent)
    : QOpenGLWindow(NoPartialUpdate, parent)
    , source_(source)
    , gameplayFactory_(std::move(gameplayFactory))
    , gameplayThread_()
    , gameplayMutex_()
    , gameplay_(nullptr)
    , viewMutex_()
    , lastViewport_()
    , pendingView_()
    , viewPending_(false)
    , hasPublishedView_(false)
    , renderer_()
    , view_()
    , gameplayStarted_(false) {
    QSurfaceFormat surfaceFormat = format();
    surfaceFormat.setSwapInterval(1);
    setFormat(surfaceFormat);
    resize(960, 540);
    gameplayThread_.setObjectName(QStringLiteral("VolcanoGameThread"));
    connect(&gameplayThread_, &QThread::started, this, [this] {
        auto updateHandler = [this](const World::Scene& scene, const World::Camera* camera) {
            handleSceneUpdated(scene, camera);
        };
        auto gameplay = gameplayFactory_
            ? gameplayFactory_(source_, std::move(updateHandler))
            : std::make_unique<Simulation::Gameplay>(source_, std::move(updateHandler));
        connect(gameplay.get(), &Simulation::Gameplay::failed, this, [this](const QString& message) {
            qWarning().noquote() << message;
            emit failed(message);
            close();
        });
        connect(gameplay.get(), &Simulation::Gameplay::quitRequested, this, &QWindow::close);
        {
            const std::lock_guard lock(gameplayMutex_);
            connect(&gameplayThread_, &QThread::finished, gameplay.get(), &QObject::deleteLater);
            gameplay_ = gameplay.release();
        }
    }, Qt::DirectConnection);
    connect(this, &QOpenGLWindow::frameSwapped, this, [this] {
        if (isVisible() && isExposed()) {
            update();
        }
    });
}

Window::~Window() {
    if (gameplayThread_.isRunning()) {
        gameplayThread_.requestInterruption();
        gameplayThread_.quit();
        gameplayThread_.wait();
    }
    {
        const std::lock_guard lock(gameplayMutex_);
        gameplay_ = nullptr;
    }
    if (context()) {
        disconnect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &Window::releaseGraphics);
    }
    releaseGraphics();
}

void Window::releaseGraphics() {
    if (!renderer_) {
        return;
    }
    if (context()) {
        makeCurrent();
        renderer_.reset();
        doneCurrent();
    } else {
        renderer_.reset();
    }
}

void Window::initializeGL() {
    if (!renderer_) {
        renderer_ = std::make_unique<Graphics::Renderer>();
    }
    if (context()) {
        connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &Window::releaseGraphics,
                Qt::DirectConnection);
    }
    syncViewport();
    if (!gameplayStarted_) {
        gameplayStarted_ = true;
        gameplayThread_.start();
    }
}

void Window::resizeGL(int, int) {
    syncViewport();
    if (!gameplayStarted_) {
        gameplayStarted_ = true;
        gameplayThread_.start();
    }
}

void Window::paintGL() {
    syncViewport();
    if (!renderer_) {
        return;
    }
    std::unique_ptr<Graphics::View> next;
    bool hasNext = false;
    {
        const std::lock_guard lock(viewMutex_);
        if (viewPending_) {
            next.swap(pendingView_);
            viewPending_ = false;
            hasNext = true;
        }
    }
    if (hasNext) {
        view_ = std::move(next);
    }
    if (view_) {
        renderer_->render(*view_);
    }
}

bool Window::event(QEvent* event) {
    using Event = Simulation::Input::Event;
    auto postInput = [this](const Event& inputEvent) {
        const std::lock_guard lock(gameplayMutex_);
        if (gameplay_) {
            gameplay_->postInput(inputEvent);
        }
    };
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::KeyRelease: {
        const auto& key = *static_cast<QKeyEvent*>(event);
        postInput({event->type() == QEvent::KeyPress ? Event::Type::KeyPress : Event::Type::KeyRelease,
                   key.key(), {}, {}, static_cast<int>(key.modifiers()), key.isAutoRepeat()});
        break;
    }
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseMove: {
        const auto& mouse = *static_cast<QMouseEvent*>(event);
        const auto type = (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick)
                        ? Event::Type::MousePress
                        : event->type() == QEvent::MouseButtonRelease ? Event::Type::MouseRelease : Event::Type::MouseMove;
        postInput({type, static_cast<int>(mouse.button()), mouse.position(), {},
                   static_cast<int>(mouse.modifiers()), false});
        break;
    }
    case QEvent::Wheel: {
        const auto& wheel = *static_cast<QWheelEvent*>(event);
        postInput({Event::Type::Wheel, 0, wheel.position(), wheel.angleDelta(),
                   static_cast<int>(wheel.modifiers()), false});
        break;
    }
    case QEvent::FocusOut:
        postInput({Event::Type::FocusLost, 0, {}, {}, 0, false});
        break;
    default:
        break;
    }
    return QOpenGLWindow::event(event);
}

void Window::syncViewport() {
    const auto scale = devicePixelRatio();
    const QRect viewport(0, 0, qRound(width() * scale), qRound(height() * scale));
    const std::lock_guard lock(viewMutex_);
    lastViewport_ = viewport;
}

void Window::handleSceneUpdated(const World::Scene& scene, const World::Camera* camera) {
    QRect viewport;
    {
        const std::lock_guard lock(viewMutex_);
        viewport = lastViewport_;
    }
    std::unique_ptr<Graphics::View> published;
    if (camera && !viewport.isEmpty()) {
        published = std::make_unique<Graphics::View>(Local::buildView(scene, *camera, viewport));
    }
    const bool hasView = published != nullptr;
    const std::lock_guard lock(viewMutex_);
    if (!hasView && !hasPublishedView_) {
        return;
    }
    pendingView_.swap(published);
    viewPending_ = true;
    hasPublishedView_ = hasView;
}

VOLCANO_LAUNCHER_END
