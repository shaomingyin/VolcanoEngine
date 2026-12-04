#ifndef VOLCANO_GRAPHICS_ENVIRONMENTPASS_H
#define VOLCANO_GRAPHICS_ENVIRONMENTPASS_H

#include <QColor>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QUrl>

#include <Volcano/Graphics/Object.h>
#include <Volcano/Graphics/View.h>


VOLCANO_GRAPHICS_BEGIN


class EnvironmentPass: public Object {
    Q_OBJECT

public:
    explicit EnvironmentPass(Context& context, QObject* parent = nullptr);
    ~EnvironmentPass();

public:
    void draw(const View& view);

private:
    QOpenGLShaderProgram program_;
    QOpenGLVertexArrayObject vao_;
    QUrl source_;
    GLuint cubemap_;
    bool ready_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_ENVIRONMENTPASS_H
