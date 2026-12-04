#include <Volcano/Graphics/DeferredPass.h>

#include <QOpenGLExtraFunctions>
#include <Volcano/Graphics/Context.h>

#include "DrawItem.h"
#include "ShaderSources.h"

VOLCANO_GRAPHICS_BEGIN

DeferredPass::DeferredPass(Context& context, QObject* parent)
    : Object(context, parent)
    , ready_(false) {
    const QByteArray version = context.glContext().isOpenGLES()
        ? "#version 300 es\nprecision highp float;\n" : "#version 330 core\n";
    using namespace ShaderSources;
    ready_ = geometry_.addShaderFromSourceCode(QOpenGLShader::Vertex, version + meshVertex)
        && geometry_.addShaderFromSourceCode(QOpenGLShader::Fragment, version + material + geometryFragment)
        && geometry_.link()
        && lighting_.addShaderFromSourceCode(QOpenGLShader::Vertex, version + fullscreenVertex)
        && lighting_.addShaderFromSourceCode(QOpenGLShader::Fragment, version + lighting + deferredFragment)
        && lighting_.link() && fullscreen_.create();
}

bool DeferredPass::isReady() const noexcept {
    return ready_;
}

void DeferredPass::drawGeometry(const View& view) {
    auto& gl = context().gl();
    geometry_.bind();
    geometry_.setUniformValue("projection", view.projectionMatrix());
    geometry_.setUniformValue("baseTexture", 0);
    geometry_.setUniformValue("metallicRoughnessTexture", 1);
    for (const auto& draw: view.opaque) {
        drawMesh(gl, geometry_, draw);
    }
}

void DeferredPass::drawLighting(const View& view) {
    auto& gl = context().gl();
    gl.glDisable(GL_DEPTH_TEST);
    gl.glDisable(GL_CULL_FACE);
    lighting_.bind();
    lighting_.setUniformValue("baseMetallic", 0);
    lighting_.setUniformValue("normalRoughness", 1);
    lighting_.setUniformValue("positionCoverage", 2);
    setLighting(lighting_, view);
    fullscreen_.bind();
    gl.glDrawArrays(GL_TRIANGLES, 0, 3);
}

VOLCANO_GRAPHICS_END
