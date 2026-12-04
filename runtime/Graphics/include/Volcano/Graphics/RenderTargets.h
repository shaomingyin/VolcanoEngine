#ifndef VOLCANO_GRAPHICS_RENDERTARGETS_H
#define VOLCANO_GRAPHICS_RENDERTARGETS_H

#include <array>
#include <QOpenGLExtraFunctions>
#include <QSize>
#include <Volcano/Graphics/Common.h>

VOLCANO_GRAPHICS_BEGIN

class RenderTargets {
public:
    RenderTargets(QOpenGLExtraFunctions& gl, QSize size, bool deferred)
        : gl_(gl), size_(size), isDeferred_(deferred), depth_(0), shaded_(0), shadedTexture_(0),
          gBuffer_(0), gBufferTextures_{}, ready_(false) {
        gl_.glGenRenderbuffers(1, &depth_);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, depth_);
        gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size.width(), size.height());
        ready_ = createFramebuffer(shaded_, &shadedTexture_, 1);
        if (deferred) {
            ready_ = createFramebuffer(gBuffer_, gBufferTextures_.data(), gBufferTextures_.size()) && ready_;
        }
    }

    ~RenderTargets() {
        gl_.glDeleteFramebuffers(1, &gBuffer_);
        gl_.glDeleteFramebuffers(1, &shaded_);
        gl_.glDeleteRenderbuffers(1, &depth_);
        gl_.glDeleteTextures(gBufferTextures_.size(), gBufferTextures_.data());
        gl_.glDeleteTextures(1, &shadedTexture_);
    }

public:
    bool matches(QSize size, bool deferred) const noexcept {
        return size_ == size && isDeferred_ == deferred;
    }

    bool isReady() const noexcept {
        return ready_;
    }

    void bindGeometry() const {
        gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gBuffer_);
        for (GLint i = 0; i < static_cast<GLint>(gBufferTextures_.size()); ++i) {
            gl_.glClearBufferfv(GL_COLOR, i, clearColor_.data());
        }
        gl_.glClearBufferfv(GL_DEPTH, 0, &clearDepth_);
    }

    void bindShaded() const {
        gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, shaded_);
        gl_.glClearBufferfv(GL_COLOR, 0, clearColor_.data());
        if (!isDeferred_) {
            gl_.glClearBufferfv(GL_DEPTH, 0, &clearDepth_);
        }
    }

    void bindGeometryTextures() const {
        for (std::size_t i = 0; i < gBufferTextures_.size(); ++i) {
            gl_.glActiveTexture(GL_TEXTURE0 + i);
            gl_.glBindTexture(GL_TEXTURE_2D, gBufferTextures_[i]);
        }
    }

    void bindShadedTexture() const {
        gl_.glActiveTexture(GL_TEXTURE0);
        gl_.glBindTexture(GL_TEXTURE_2D, shadedTexture_);
    }

private:
    bool createFramebuffer(GLuint& id, GLuint* textures, GLsizei count) {
        constexpr std::array<GLenum, 3> attachments{GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
        gl_.glGenFramebuffers(1, &id);
        gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, id);
        gl_.glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth_);
        gl_.glGenTextures(count, textures);
        gl_.glActiveTexture(GL_TEXTURE0);
        for (GLsizei i = 0; i < count; ++i) {
            gl_.glBindTexture(GL_TEXTURE_2D, textures[i]);
            gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            gl_.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, size_.width(), size_.height(), 0, GL_RGBA, GL_FLOAT, nullptr);
            gl_.glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, attachments[i], GL_TEXTURE_2D, textures[i], 0);
        }
        gl_.glDrawBuffers(count, attachments.data());
        return gl_.glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }

private:
    static constexpr std::array<GLfloat, 4> clearColor_{0, 0, 0, 0};
    static constexpr GLfloat clearDepth_ = 1;
    QOpenGLExtraFunctions& gl_;
    QSize size_;
    bool isDeferred_;
    GLuint depth_;
    GLuint shaded_;
    GLuint shadedTexture_;
    GLuint gBuffer_;
    std::array<GLuint, 3> gBufferTextures_;
    bool ready_;
};


VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_RENDERTARGETS_H
