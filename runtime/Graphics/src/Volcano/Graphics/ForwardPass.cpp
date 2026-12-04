#include <Volcano/Graphics/ForwardPass.h>

#include <QOpenGLExtraFunctions>
#include <Volcano/Graphics/Context.h>

#include "DrawItem.h"
#include "ShaderSources.h"

VOLCANO_GRAPHICS_BEGIN

ForwardPass::ForwardPass(Context& context, QObject* parent)
    : Object(context, parent)
    , ready_(false) {
    const QByteArray version = context.glContext().isOpenGLES()
        ? "#version 300 es\nprecision highp float;\n" : "#version 330 core\n";
    using namespace ShaderSources;
    ready_ = program_.addShaderFromSourceCode(QOpenGLShader::Vertex, version + meshVertex)
        && program_.addShaderFromSourceCode(QOpenGLShader::Fragment,
                                            version + material + lighting + forwardFragment)
        && program_.link();
}

bool ForwardPass::isReady() const noexcept {
    return ready_;
}

void ForwardPass::drawOpaque(const View& view) {
    draw(view, false);
}

void ForwardPass::drawTransparent(const View& view) {
    draw(view, true);
}

void ForwardPass::draw(const View& view, bool transparent) {
    const auto& draws = transparent ? view.transparent : view.opaque;
    auto& gl = context().gl();
    gl.glEnable(GL_DEPTH_TEST);
    gl.glDepthMask(transparent ? GL_FALSE : GL_TRUE);
    if (transparent) {
        gl.glEnable(GL_BLEND);
        gl.glBlendEquation(GL_FUNC_ADD);
        gl.glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    }
    program_.bind();
    program_.setUniformValue("projection", view.projectionMatrix());
    program_.setUniformValue("baseTexture", 0);
    program_.setUniformValue("metallicRoughnessTexture", 1);
    setLighting(program_, view);
    for (const auto& draw: draws) {
        drawMesh(gl, program_, draw);
    }
}

VOLCANO_GRAPHICS_END
