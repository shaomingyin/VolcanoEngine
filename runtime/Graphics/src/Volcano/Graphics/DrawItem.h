#ifndef VOLCANO_GRAPHICS_DRAWITEM_H
#define VOLCANO_GRAPHICS_DRAWITEM_H

#include <algorithm>

#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>

#include <Volcano/Graphics/ModelResource.h>
#include <Volcano/Graphics/View.h>

VOLCANO_GRAPHICS_BEGIN

inline void setLighting(QOpenGLShaderProgram& program, const View& view) {
    // shortcut: shaders support eight lights; use clustered lighting when larger scenes require more.
    const int count = std::min<int>(view.lights.size(), 8);
    program.setUniformValue("lightCount", count);
    for (int i = 0; i < count; ++i) {
        const auto& light = view.lights[i];
        const auto index = QByteArray::number(i);
        program.setUniformValue(("lightTypes[" + index + "]").constData(), light.type);
        program.setUniformValue(("lightPositions[" + index + "]").constData(),
                                view.viewMatrix().map(light.position));
        program.setUniformValue(("lightCones[" + index + "]").constData(), light.coneCosine);
        program.setUniformValue(("lightDirections[" + index + "]").constData(),
                                view.viewMatrix().mapVector(-light.direction).normalized());
        program.setUniformValue(("lightRadiances[" + index + "]").constData(), light.radiance);
    }
    program.setUniformValue("ambientRadiance", view.ambient);
    program.setUniformValue("orthographic", GLint(view.projectionMatrix()(3, 3) != 0.0f));
}

inline void drawMesh(QOpenGLExtraFunctions& gl, QOpenGLShaderProgram& program, const DrawItem& draw) {
    const auto& material = *draw.material;
    if (material.doubleSided) {
        gl.glDisable(GL_CULL_FACE);
    } else {
        gl.glEnable(GL_CULL_FACE);
    }
    gl.glFrontFace(draw.modelView.determinant() < 0 ? GL_CW : GL_CCW);
    program.setUniformValue("modelView", draw.modelView);
    program.setUniformValue("normalMatrix", draw.modelView.normalMatrix());
    program.setUniformValue("baseColor", material.baseColor);
    program.setUniformValue("metallic", material.metallic);
    program.setUniformValue("roughness", material.roughness);
    program.setUniformValue("alphaMode", static_cast<GLint>(material.alphaMode));
    program.setUniformValue("alphaCutoff", material.alphaCutoff);
    program.setUniformValue("hasBaseTexture", GLint(material.baseColorTexture != nullptr));
    program.setUniformValue("hasMetallicRoughnessTexture", GLint(material.metallicRoughnessTexture != nullptr));
    gl.glActiveTexture(GL_TEXTURE0);
    gl.glBindTexture(GL_TEXTURE_2D, material.baseColorTexture ? material.baseColorTexture->textureId() : 0);
    gl.glActiveTexture(GL_TEXTURE1);
    gl.glBindTexture(GL_TEXTURE_2D, material.metallicRoughnessTexture ? material.metallicRoughnessTexture->textureId() : 0);
    draw.mesh->vao.bind();
    gl.glDrawElements(GL_TRIANGLES, draw.mesh->indexCount, GL_UNSIGNED_INT, nullptr);
}


VOLCANO_GRAPHICS_END
#endif
