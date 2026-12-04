#include <Volcano/Launcher/Window.h>

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QWheelEvent>

#include <Volcano/Support/Input.h>

VOLCANO_LAUNCHER_BEGIN

Window::Window(const QUrl& source, QWindow* parent)
    : QOpenGLWindow(NoPartialUpdate, parent)
    , gameplay_(source)
    , renderer_()
    , view_()
    , lastViewport_()
    , exitCode_(0) {
    QSurfaceFormat surfaceFormat = format();
    surfaceFormat.setSwapInterval(1);
    setFormat(surfaceFormat);
    resize(960, 540);
    connect(this, &QOpenGLWindow::frameSwapped, this, [this] {
        if (isVisible() && isExposed()) {
            update();
        }
    });
    connect(&gameplay_, &Gameplay::failed, this, [this](const QString& message) {
        qWarning().noquote() << message;
        exitCode_ = 1;
        close();
    });
    connect(&gameplay_, &Gameplay::quitRequested, this, &QWindow::close);
}

Window::~Window() {
    stop();
    if (context()) {
        disconnect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &Window::releaseGraphics);
    }
    releaseGraphics();
}

void Window::start() {
    gameplay_.start();
}

void Window::stop() {
    gameplay_.stop();
}

int Window::exitCode() const noexcept {
    return exitCode_;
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
}

void Window::resizeGL(int, int) {
    syncViewport();
}

void Window::paintGL() {
    syncViewport();
    if (!renderer_) {
        return;
    }
    std::unique_ptr<Graphics::View> next;
    if (gameplay_.takeView(next)) {
        view_ = std::move(next);
    }
    if (view_) {
        renderer_->render(*view_);
    }
}

bool Window::event(QEvent* event) {
    using Event = Support::Input::Event;
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::KeyRelease: {
        const auto& key = *static_cast<QKeyEvent*>(event);
        gameplay_.postInput({event->type() == QEvent::KeyPress ? Event::Type::KeyPress : Event::Type::KeyRelease,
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
        gameplay_.postInput({type, static_cast<int>(mouse.button()), mouse.position(), {},
                             static_cast<int>(mouse.modifiers()), false});
        break;
    }
    case QEvent::Wheel: {
        const auto& wheel = *static_cast<QWheelEvent*>(event);
        gameplay_.postInput({Event::Type::Wheel, 0, wheel.position(), wheel.angleDelta(),
                             static_cast<int>(wheel.modifiers()), false});
        break;
    }
    case QEvent::FocusOut:
        gameplay_.postInput({Event::Type::FocusLost, 0, {}, {}, 0, false});
        break;
    default:
        break;
    }
    return QOpenGLWindow::event(event);
}

void Window::syncViewport() {
    const auto scale = devicePixelRatio();
    const QRect viewport(0, 0, qRound(width() * scale), qRound(height() * scale));
    if (viewport != lastViewport_) {
        lastViewport_ = viewport;
        gameplay_.setViewport(viewport);
    }
}

VOLCANO_LAUNCHER_END
