//
//
#include <Volcano/Graphics/EnvironmentPass.h>
#include <Volcano/Graphics/ForwardPass.h>
#include <Volcano/Graphics/DeferredPass.h>
#include <Volcano/Graphics/ModelResource.h>
#include "DrawItem.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <QDebug>
#include <QOpenGLExtraFunctions>
#include <QSet>
#include <QtMath>
#include "ShaderSources.h"
#include <stdexcept>
#include <utility>

#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QScopeGuard>
#include <QThread>
#include <QVariant>

#include <Volcano/Graphics/Renderer.h>
#include <Volcano/Diagnostic.h>
#include <Volcano/Graphics/View.h>

VOLCANO_GRAPHICS_BEGIN


namespace {

class PassState {
public:
    explicit PassState(QOpenGLExtraFunctions& gl)
        : gl_(gl)
        , values_{}
        , enabled_{}
        , textures_{}
        , colorMask_{}
        , depthMask_(GL_TRUE) {
        for (std::size_t i = 0; i < queries.size(); ++i) {
            gl_.glGetIntegerv(queries[i], &values_[i]);
        }
        for (std::size_t i = 0; i < capabilities.size(); ++i) {
            enabled_[i] = gl_.glIsEnabled(capabilities[i]);
        }
        gl_.glGetBooleanv(GL_COLOR_WRITEMASK, colorMask_.data());
        gl_.glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask_);
        for (std::size_t i = 0; i < textures_.size(); ++i) {
            gl_.glActiveTexture(GL_TEXTURE0 + i);
            gl_.glGetIntegerv(GL_TEXTURE_BINDING_2D, &textures_[i]);
        }
        gl_.glActiveTexture(GL_TEXTURE0);
        gl_.glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_.glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        gl_.glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
        gl_.glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    }

    ~PassState() {
        bindOutput();
        gl_.glBindFramebuffer(GL_READ_FRAMEBUFFER, values_[ReadFramebuffer]);
        gl_.glUseProgram(values_[Program]);
        gl_.glBindVertexArray(values_[VertexArray]);
        gl_.glBindBuffer(GL_ARRAY_BUFFER, values_[ArrayBuffer]);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, values_[Renderbuffer]);
        gl_.glDepthFunc(values_[DepthFunc]);
        gl_.glDepthMask(depthMask_);
        gl_.glCullFace(values_[CullMode]);
        gl_.glFrontFace(values_[FrontFace]);
        gl_.glBlendEquationSeparate(values_[BlendEqRgb], values_[BlendEqAlpha]);
        gl_.glBlendFuncSeparate(values_[BlendSrcRgb], values_[BlendDstRgb],
                               values_[BlendSrcAlpha], values_[BlendDstAlpha]);
        for (std::size_t i = 0; i < capabilities.size(); ++i) {
            if (enabled_[i]) {
                gl_.glEnable(capabilities[i]);
            } else {
                gl_.glDisable(capabilities[i]);
            }
        }
        for (std::size_t i = 0; i < textures_.size(); ++i) {
            gl_.glActiveTexture(GL_TEXTURE0 + i);
            gl_.glBindTexture(GL_TEXTURE_2D, textures_[i]);
        }
        gl_.glActiveTexture(values_[ActiveTexture]);
        gl_.glBindBuffer(GL_PIXEL_UNPACK_BUFFER, values_[UnpackBuffer]);
        gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, values_[UnpackAlignment]);
        gl_.glPixelStorei(GL_UNPACK_ROW_LENGTH, values_[UnpackRowLength]);
        gl_.glPixelStorei(GL_UNPACK_SKIP_ROWS, values_[UnpackSkipRows]);
        gl_.glPixelStorei(GL_UNPACK_SKIP_PIXELS, values_[UnpackSkipPixels]);
    }

public:
    void bindOutput() const {
        gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, values_[DrawFramebuffer]);
        gl_.glColorMask(colorMask_[0], colorMask_[1], colorMask_[2], colorMask_[3]);
    }

    bool scissorEnabled() const noexcept {
        return enabled_[0];
    }

private:
    enum Query {
        DrawFramebuffer, ReadFramebuffer, Program, VertexArray, ArrayBuffer, Renderbuffer,
        DepthFunc, CullMode, FrontFace, BlendEqRgb, BlendEqAlpha,
        BlendSrcRgb, BlendDstRgb, BlendSrcAlpha, BlendDstAlpha, ActiveTexture,
        UnpackBuffer, UnpackAlignment, UnpackRowLength, UnpackSkipRows, UnpackSkipPixels
    };
    static constexpr std::array queries{
        GL_DRAW_FRAMEBUFFER_BINDING, GL_READ_FRAMEBUFFER_BINDING, GL_CURRENT_PROGRAM, GL_VERTEX_ARRAY_BINDING,
        GL_ARRAY_BUFFER_BINDING, GL_RENDERBUFFER_BINDING, GL_DEPTH_FUNC, GL_CULL_FACE_MODE, GL_FRONT_FACE,
        GL_BLEND_EQUATION_RGB, GL_BLEND_EQUATION_ALPHA, GL_BLEND_SRC_RGB, GL_BLEND_DST_RGB,
        GL_BLEND_SRC_ALPHA, GL_BLEND_DST_ALPHA, GL_ACTIVE_TEXTURE, GL_PIXEL_UNPACK_BUFFER_BINDING,
        GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH, GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_PIXELS
    };
    static constexpr std::array capabilities{
        GL_SCISSOR_TEST, GL_DEPTH_TEST, GL_BLEND, GL_CULL_FACE, GL_STENCIL_TEST
    };
    QOpenGLExtraFunctions& gl_;
    std::array<GLint, queries.size()> values_;
    std::array<GLboolean, capabilities.size()> enabled_;
    std::array<GLint, 3> textures_;
    std::array<GLboolean, 4> colorMask_;
    GLboolean depthMask_;
};


}


void Renderer::renderModels(View& view, ShadingMode mode) {
    auto& gl_ = gl();
    const auto& instances = view.models;
    const bool useDeferred = mode == ShadingMode::Deferred;
    const auto viewport = view.viewport().toRect();
    if (!shadersReady_ || viewport.isEmpty() || (useDeferred && !deferredPass_.isReady())) {
        return;
    }

    const PassState state(gl_);
    auto& opaque = view.opaque;
    auto& transparent = view.transparent;
    const std::uint64_t currentFrame = ++frameIndex_;
    for (const auto& instance: instances) {
        if (!instance.source.isEmpty()) {
            auto [found, inserted] = modelResources_.try_emplace(instance.source);
            if (inserted) {
                auto resource = ModelResource::load(instance.source, gl_);
                if (resource) {
                    found->second.resource = std::make_unique<ModelResource>(std::move(*resource));
                }
            }
            found->second.lastUsedFrame = currentFrame;
            if (found->second.resource) {
                const auto modelView = view.viewMatrix() * instance.worldMatrix;
                for (const auto& mesh: found->second.resource->meshes) {
                    const auto& material = found->second.resource->materials[mesh->material];
                    auto& draws = material.alphaMode == AlphaMode::Blend ? transparent : opaque;
                    draws.push_back({mesh.get(), &material, modelView, modelView.map(mesh->center).z()});
                }
            }
        }
    }
    constexpr std::uint64_t kModelCacheIdleFrames = 300;
    for (auto model = modelResources_.begin(); model != modelResources_.end();) {
        if (currentFrame - model->second.lastUsedFrame >= kModelCacheIdleFrames) {
            model = modelResources_.erase(model);
        } else {
            ++model;
        }
    }
    if (opaque.empty() && transparent.empty()) {
        return;
    }
    const bool deferred = useDeferred && !opaque.empty();
    if (!targets_ || !targets_->matches(viewport.size(), deferred)) {
        targets_ = std::make_unique<RenderTargets>(gl_, viewport.size(), deferred);
        if (!targets_->isReady()) {
            qCWarning(graphicsLog) << "Could not create rendering framebuffer" << viewport.size();
        }
    }
    if (!targets_->isReady()) {
        return;
    }

    gl_.glViewport(0, 0, viewport.width(), viewport.height());
    gl_.glDisable(GL_SCISSOR_TEST);
    gl_.glDisable(GL_STENCIL_TEST);
    gl_.glDisable(GL_BLEND);
    gl_.glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl_.glEnable(GL_DEPTH_TEST);
    gl_.glDepthFunc(GL_LESS);
    gl_.glDepthMask(GL_TRUE);
    gl_.glCullFace(GL_BACK);

    if (deferred) {
        targets_->bindGeometry();
        deferredPass_.drawGeometry(view);
        targets_->bindShaded();
        targets_->bindGeometryTextures();
        deferredPass_.drawLighting(view);
    } else {
        targets_->bindShaded();
        forwardPass_.drawOpaque(view);
    }

    if (!transparent.empty()) {
        // shortcut: sort whole meshes by view-space center until intersecting transparency is needed.
        std::stable_sort(transparent.begin(), transparent.end(), [](const DrawItem& a, const DrawItem& b) {
            return a.depth < b.depth;
        });
        forwardPass_.drawTransparent(view);
    }
    gl_.glEnable(GL_BLEND);
    gl_.glBlendEquation(GL_FUNC_ADD);
    gl_.glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    state.bindOutput();
    gl_.glViewport(viewport.x(), viewport.y(), viewport.width(), viewport.height());
    if (state.scissorEnabled()) {
        gl_.glEnable(GL_SCISSOR_TEST);
    }
    gl_.glDisable(GL_DEPTH_TEST);
    gl_.glDisable(GL_CULL_FACE);
    const bool framebufferSrgb = !QOpenGLContext::currentContext()->isOpenGLES()
        && gl_.glIsEnabled(GL_FRAMEBUFFER_SRGB);
    if (framebufferSrgb) {
        gl_.glDisable(GL_FRAMEBUFFER_SRGB);
    }
    composite_.bind();
    composite_.setUniformValue("shaded", 0);
    targets_->bindShadedTexture();
    fullscreen_.bind();
    gl_.glDrawArrays(GL_TRIANGLES, 0, 3);
    if (framebufferSrgb) {
        gl_.glEnable(GL_FRAMEBUFFER_SRGB);
    }
}


Renderer::Renderer(QObject* parent)
    : Context(parent)
    , renderContext_(nullptr)
    , renderThread_(nullptr)
    , vertexAllocator_(QOpenGLBuffer::VertexBuffer, QOpenGLBuffer::StaticDraw)
    , indexAllocator_(QOpenGLBuffer::IndexBuffer, QOpenGLBuffer::StaticDraw)
    , environmentPass_(*this)
    , forwardPass_(*this)
    , deferredPass_(*this)
    , modelResources_()
    , targets_()
    , frameIndex_(0)
    , shadersReady_(false) {
    const QByteArray version = glContext().isOpenGLES()
        ? "#version 300 es\nprecision highp float;\n" : "#version 330 core\n";
    shadersReady_ = forwardPass_.isReady()
        && composite_.addShaderFromSourceCode(QOpenGLShader::Vertex, version + ShaderSources::fullscreenVertex)
        && composite_.addShaderFromSourceCode(QOpenGLShader::Fragment, version + ShaderSources::compositeFragment)
        && composite_.link() && fullscreen_.create();
}

Renderer::~Renderer() {
    Q_ASSERT(!renderContext_ || (renderContext_ == QOpenGLContext::currentContext()
                                 && renderThread_ == QThread::currentThread()));
}

QOpenGLContext& Renderer::glContext() {
    auto* context = QOpenGLContext::currentContext();
    auto* thread = QThread::currentThread();
    if (!context || (renderContext_ && (renderContext_ != context || renderThread_ != thread))) {
        throw std::logic_error("Renderer requires its OpenGL context to be current");
    }
    renderContext_ = context;
    renderThread_ = thread;
    return *context;
}

void Renderer::render(View view, ShadingMode mode) {
    auto& currentContext = glContext();
    const auto viewport = view.viewport().toRect();
    currentContext.functions()->glViewport(viewport.x(), viewport.y(), viewport.width(), viewport.height());
    if (!view.skyboxSource.isEmpty() || view.backgroundColor.isValid()) {
        environmentPass_.draw(view);
    }
    if (!view.models.empty()) {
        renderModels(view, mode);
    }
}

void Renderer::clearModelCache() {
    glContext();
    modelResources_.clear();
}

Buffer* Renderer::allocStaticVertexBuffer(GLsizei size) {
    glContext();
    return vertexAllocator_.allocBuffer(size);
}

Buffer* Renderer::allocStaticIndexBuffer(GLsizei size) {
    glContext();
    return indexAllocator_.allocBuffer(size);
}

VOLCANO_GRAPHICS_END
