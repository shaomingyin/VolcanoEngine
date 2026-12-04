//
//
#ifndef VOLCANO_GRAPHICS_RENDERER_H
#define VOLCANO_GRAPHICS_RENDERER_H

#include <cstdint>
#include <map>
#include <memory>

#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QUrl>

#include <Volcano/Graphics/Common.h>
#include <Volcano/Graphics/Context.h>
#include <Volcano/Graphics/View.h>
#include <Volcano/Graphics/BufferAllocator.h>
#include <Volcano/Graphics/EnvironmentPass.h>
#include <Volcano/Graphics/ForwardPass.h>
#include <Volcano/Graphics/DeferredPass.h>
#include <Volcano/Graphics/ModelResource.h>
#include <Volcano/Graphics/RenderTargets.h>

VOLCANO_GRAPHICS_BEGIN

class Renderer: public Context {
    Q_OBJECT

public:
    explicit Renderer(QObject* parent = nullptr);
    ~Renderer() override;

public:
    enum class ShadingMode { Forward, Deferred };

public:
    void render(View view, ShadingMode mode = ShadingMode::Deferred);
    void clearModelCache();
    QOpenGLContext& glContext() override;
    Buffer* allocStaticVertexBuffer(GLsizei size) override;
    Buffer* allocStaticIndexBuffer(GLsizei size) override;

private:
    struct CachedModel {
        std::unique_ptr<ModelResource> resource;
        std::uint64_t lastUsedFrame;
    };

    void renderModels(View& view, ShadingMode mode);

private:
    QOpenGLContext* renderContext_;
    QThread* renderThread_;
    BufferAllocator vertexAllocator_;
    BufferAllocator indexAllocator_;
    EnvironmentPass environmentPass_;
    ForwardPass forwardPass_;
    DeferredPass deferredPass_;
    QOpenGLShaderProgram composite_;
    QOpenGLVertexArrayObject fullscreen_;
    std::map<QUrl, CachedModel> modelResources_;
    std::unique_ptr<RenderTargets> targets_;
    std::uint64_t frameIndex_;
    bool shadersReady_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_RENDERER_H
