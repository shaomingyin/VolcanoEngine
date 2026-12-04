#include <Volcano/Launcher/Gameplay.h>

#include <algorithm>
#include <chrono>

#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTimer>

#include <Volcano/Support/ScenePhysics.h>
#include <Volcano/Support/SceneView.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/Scene.h>

VOLCANO_LAUNCHER_BEGIN

namespace {

constexpr auto kPhysicsStep = std::chrono::duration_cast<World::Clock::duration>(std::chrono::nanoseconds(16666667));
constexpr auto kMaxFrameElapsed = std::chrono::duration_cast<World::Clock::duration>(std::chrono::milliseconds(250));
constexpr int kTickIntervalMs = 15;

World::Camera* findPrimaryCamera(World::Scene& scene) {
    World::Camera* camera = nullptr;
    scene.visitComponents([&camera](const World::Entity&, QObject& item) {
        if (!camera) {
            camera = qobject_cast<World::Camera*>(&item);
        }
    });
    return camera;
}

} // namespace

class Gameplay::Worker: public QObject {
public:
    explicit Worker(Gameplay& owner)
        : QObject(nullptr)
        , owner_(owner)
        , engine_()
        , input_()
        , sceneObject_()
        , scene_(nullptr)
        , physics_()
        , timer_()
        , lastFrame_()
        , accumulatedTime_(World::Clock::duration::zero()) {
    }

    ~Worker() override {
        cleanup();
    }

public:
    void start() {
        if (QThread::currentThread()->isInterruptionRequested()) {
            QThread::currentThread()->quit();
            return;
        }
        engine_ = std::make_unique<QQmlEngine>();
        connect(engine_.get(), &QQmlEngine::quit, this, [this] {
            emit owner_.quitRequested();
        });
        input_ = std::make_unique<Support::Input>();
        engine_->rootContext()->setContextProperty(QStringLiteral("input"), input_.get());
        engine_->rootContext()->setContextProperty(QStringLiteral("physics"), static_cast<QObject*>(nullptr));

        QQmlComponent component(engine_.get(), owner_.source_);
        sceneObject_.reset(component.create());
        if (!sceneObject_) {
            emit owner_.failed(component.errorString());
            cleanup();
            QThread::currentThread()->quit();
            return;
        }
        scene_ = qobject_cast<World::Scene*>(sceneObject_.get());
        if (!scene_) {
            emit owner_.failed(
                QStringLiteral("The QML root must be a Volcano.World Scene: %1").arg(owner_.source_.toString()));
            cleanup();
            QThread::currentThread()->quit();
            return;
        }

        physics_ = std::make_unique<Support::ScenePhysics>(*scene_);
        engine_->rootContext()->setContextProperty(QStringLiteral("physics"), physics_.get());

        lastFrame_ = World::Clock::now();
        accumulatedTime_ = World::Clock::duration::zero();

        timer_ = std::make_unique<QTimer>();
        timer_->setTimerType(Qt::PreciseTimer);
        timer_->setInterval(kTickIntervalMs);
        connect(timer_.get(), &QTimer::timeout, this, &Worker::tick);
        timer_->start();
    }

    void cleanup() noexcept {
        if (timer_) {
            timer_->stop();
            timer_.reset();
        }
        if (engine_) {
            engine_->rootContext()->setContextProperty(QStringLiteral("physics"), static_cast<QObject*>(nullptr));
            engine_->rootContext()->setContextProperty(QStringLiteral("input"), static_cast<QObject*>(nullptr));
        }
        physics_.reset();
        scene_ = nullptr;
        sceneObject_.reset();
        input_.reset();
        engine_.reset();
    }

private:
    void tick() {
        if (!scene_ || !physics_ || !input_) {
            return;
        }
        std::vector<Support::Input::Event> events;
        owner_.drainInputs(events);
        for (const auto& event: events) {
            input_->handle(event);
        }

        const auto now = World::Clock::now();
        // shortcut: intervals above 250 ms are dropped, revisit when pause/resume behavior is defined.
        accumulatedTime_ += std::min(now - lastFrame_, kMaxFrameElapsed);
        lastFrame_ = now;
        while (accumulatedTime_ >= kPhysicsStep) {
            physics_->update(kPhysicsStep);
            accumulatedTime_ -= kPhysicsStep;
        }

        const QRect viewport = owner_.viewportSnapshot();
        World::Camera* camera = findPrimaryCamera(*scene_);
        std::unique_ptr<Graphics::View> published;
        if (camera && !viewport.isEmpty()) {
            published = std::make_unique<Graphics::View>(Support::buildView(*scene_, *camera, viewport));
        }
        owner_.publishView(std::move(published));
    }

private:
    Gameplay& owner_;
    std::unique_ptr<QQmlEngine> engine_;
    std::unique_ptr<Support::Input> input_;
    std::unique_ptr<QObject> sceneObject_;
    World::Scene* scene_;
    std::unique_ptr<Support::ScenePhysics> physics_;
    std::unique_ptr<QTimer> timer_;
    World::Clock::time_point lastFrame_;
    World::Clock::duration accumulatedTime_;
};

Gameplay::Gameplay(const QUrl& source, QObject* parent)
    : QObject(parent)
    , source_(source)
    , thread_()
    , mutex_()
    , viewport_()
    , inputEvents_()
    , view_()
    , viewPending_(false)
    , hasPublishedView_(false) {
    thread_.setObjectName(QStringLiteral("VolcanoGameplayThread"));
}

Gameplay::~Gameplay() {
    stop();
}

void Gameplay::start() {
    if (thread_.isRunning()) {
        return;
    }
    auto* worker = new Worker(*this);
    worker->moveToThread(&thread_);
    connect(&thread_, &QThread::started, worker, &Worker::start);
    connect(&thread_, &QThread::finished, worker, &Worker::cleanup, Qt::DirectConnection);
    connect(&thread_, &QThread::finished, worker, &QObject::deleteLater);
    thread_.start();
}

void Gameplay::stop() {
    if (!thread_.isRunning()) {
        return;
    }
    thread_.requestInterruption();
    thread_.quit();
    thread_.wait();
}

void Gameplay::setViewport(const QRect& viewport) {
    const std::lock_guard lock(mutex_);
    viewport_ = viewport;
}

void Gameplay::postInput(const Support::Input::Event& event) {
    const std::lock_guard lock(mutex_);
    if (event.type == Support::Input::Event::Type::MouseMove && !inputEvents_.empty()
        && inputEvents_.back().type == Support::Input::Event::Type::MouseMove) {
        inputEvents_.back() = event;
    } else {
        inputEvents_.push_back(event);
    }
}

bool Gameplay::takeView(std::unique_ptr<Graphics::View>& view) {
    const std::lock_guard lock(mutex_);
    if (!viewPending_) {
        return false;
    }
    view.swap(view_);
    viewPending_ = false;
    return true;
}

void Gameplay::drainInputs(std::vector<Support::Input::Event>& events) {
    const std::lock_guard lock(mutex_);
    events.swap(inputEvents_);
}

QRect Gameplay::viewportSnapshot() {
    const std::lock_guard lock(mutex_);
    return viewport_;
}

void Gameplay::publishView(std::unique_ptr<Graphics::View> view) {
    const bool hasView = view != nullptr;
    const std::lock_guard lock(mutex_);
    if (!hasView && !hasPublishedView_) {
        return;
    }
    view_.swap(view);
    viewPending_ = true;
    hasPublishedView_ = hasView;
}

VOLCANO_LAUNCHER_END
