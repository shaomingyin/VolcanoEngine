#ifndef VOLCANO_GRAPHICS_DEFERREDPASS_H
#define VOLCANO_GRAPHICS_DEFERREDPASS_H

#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>

#include <Volcano/Graphics/Object.h>
#include <Volcano/Graphics/View.h>

VOLCANO_GRAPHICS_BEGIN

class DeferredPass: public Object {
    Q_OBJECT

public:
    DeferredPass(Context& context, QObject* parent = nullptr);

public:
    bool isReady() const noexcept;
    void drawGeometry(const View& view);
    void drawLighting(const View& view);

private:
    QOpenGLShaderProgram geometry_;
    QOpenGLShaderProgram lighting_;
    QOpenGLVertexArrayObject fullscreen_;
    bool ready_;
};

VOLCANO_GRAPHICS_END
#endif
