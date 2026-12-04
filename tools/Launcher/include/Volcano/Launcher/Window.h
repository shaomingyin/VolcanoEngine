#ifndef VOLCANO_LAUNCHER_WINDOW_H
#define VOLCANO_LAUNCHER_WINDOW_H

#include <memory>

#include <QOpenGLWindow>
#include <QRect>
#include <QUrl>

#include <Volcano/Graphics/Renderer.h>
#include <Volcano/Graphics/View.h>
#include <Volcano/Launcher/Common.h>
#include <Volcano/Launcher/Gameplay.h>

VOLCANO_LAUNCHER_BEGIN

class Window: public QOpenGLWindow {
    Q_OBJECT

public:
    explicit Window(const QUrl& source, QWindow* parent = nullptr);
    ~Window() override;

public:
    void start();
    void stop();
    int exitCode() const noexcept;
    void releaseGraphics();

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    bool event(QEvent* event) override;

private:
    void syncViewport();

private:
    Gameplay gameplay_;
    std::unique_ptr<Graphics::Renderer> renderer_;
    std::unique_ptr<Graphics::View> view_;
    QRect lastViewport_;
    int exitCode_;
};

VOLCANO_LAUNCHER_END

#endif // VOLCANO_LAUNCHER_WINDOW_H
