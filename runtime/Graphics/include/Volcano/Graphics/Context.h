//
//
#ifndef VOLCANO_GRAPHICS_CONTEXT_H
#define VOLCANO_GRAPHICS_CONTEXT_H

#include <stdexcept>
#include <type_traits>

#include <QObject>
#include <QOpenGLExtraFunctions>
#include <QThread>
#include <QOpenGLVersionFunctionsFactory>

#include <Volcano/Graphics/Common.h>
#include <Volcano/Graphics/Buffer.h>

VOLCANO_GRAPHICS_BEGIN

class Context: public QObject {
    Q_OBJECT

public:
    Context(QObject* parent = nullptr);
    virtual ~Context() = default;

public:
    virtual QOpenGLContext& glContext();
    virtual Buffer* allocStaticVertexBuffer(GLsizei size) = 0;
    virtual Buffer* allocStaticIndexBuffer(GLsizei size) = 0;

public:
    template <typename T = QOpenGLExtraFunctions>
    T& gl() {
        auto& context = glContext();
        Q_ASSERT(context.thread() == QThread::currentThread());
        if constexpr (std::is_same_v<T, QOpenGLExtraFunctions>) {
            return *context.extraFunctions();
        } else if constexpr (std::is_same_v<T, QOpenGLFunctions>) {
            return *context.functions();
        } else {
            auto* functions = QOpenGLVersionFunctionsFactory::get<T>(&context);
            if (!functions || !functions->initializeOpenGLFunctions()) {
                throw std::runtime_error("OpenGL functions are unavailable for the current context");
            }
            return *functions;
        }
    }
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_CONTEXT_H
