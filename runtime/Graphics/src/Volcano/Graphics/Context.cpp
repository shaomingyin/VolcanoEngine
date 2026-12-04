//
//
#include <stdexcept>

#include <QOpenGLExtraFunctions>

#include <Volcano/Graphics/Context.h>

VOLCANO_GRAPHICS_BEGIN

Context::Context(QObject* parent)
    : QObject(parent) {
}

QOpenGLContext& Context::glContext() {
    auto* context = QOpenGLContext::currentContext();
    if (!context) {
        throw std::logic_error("Graphics requires a current OpenGL context");
    }
    return *context;
}

VOLCANO_GRAPHICS_END
