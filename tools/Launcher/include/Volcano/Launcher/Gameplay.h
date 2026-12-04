#ifndef VOLCANO_LAUNCHER_GAMEPLAY_H
#define VOLCANO_LAUNCHER_GAMEPLAY_H

#include <memory>
#include <mutex>
#include <vector>

#include <QObject>
#include <QRect>
#include <QThread>
#include <QUrl>

#include <Volcano/Graphics/View.h>
#include <Volcano/Launcher/Common.h>
#include <Volcano/Support/Input.h>

VOLCANO_LAUNCHER_BEGIN

class Gameplay: public QObject {
    Q_OBJECT

public:
    explicit Gameplay(const QUrl& source, QObject* parent = nullptr);
    ~Gameplay() override;

public:
    void start();
    void stop();
    void setViewport(const QRect& viewport);
    void postInput(const Support::Input::Event& event);
    bool takeView(std::unique_ptr<Graphics::View>& view);

signals:
    void failed(const QString& message);
    void quitRequested();

private:
    class Worker;

    void drainInputs(std::vector<Support::Input::Event>& events);
    QRect viewportSnapshot();
    void publishView(std::unique_ptr<Graphics::View> view);

private:
    QUrl source_;
    QThread thread_;
    std::mutex mutex_;
    QRect viewport_;
    std::vector<Support::Input::Event> inputEvents_;
    std::unique_ptr<Graphics::View> view_;
    bool viewPending_;
    bool hasPublishedView_;
};

VOLCANO_LAUNCHER_END

#endif // VOLCANO_LAUNCHER_GAMEPLAY_H
