#ifndef VOLCANO_GRAPHICS_FORWARDPASS_H
#define VOLCANO_GRAPHICS_FORWARDPASS_H

#include <QOpenGLShaderProgram>

#include <Volcano/Graphics/Object.h>
#include <Volcano/Graphics/View.h>

VOLCANO_GRAPHICS_BEGIN

class ForwardPass: public Object {
    Q_OBJECT

public:
    ForwardPass(Context& context, QObject* parent = nullptr);

public:
    bool isReady() const noexcept;
    void drawOpaque(const View& view);
    void drawTransparent(const View& view);

private:
    void draw(const View& view, bool transparent);

private:
    QOpenGLShaderProgram program_;
    bool ready_;
};

VOLCANO_GRAPHICS_END
#endif
