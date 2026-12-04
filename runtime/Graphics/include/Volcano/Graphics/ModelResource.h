#ifndef VOLCANO_GRAPHICS_MODELRESOURCE_H
#define VOLCANO_GRAPHICS_MODELRESOURCE_H

#include <memory>
#include <vector>

#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QUrl>
#include <QVector3D>
#include <QVector4D>

#include <Volcano/Graphics/Common.h>

VOLCANO_GRAPHICS_BEGIN

enum class AlphaMode { Opaque, Mask, Blend };

struct MaterialData {
    MaterialData() noexcept
        : baseColor(1, 1, 1, 1), metallic(1), roughness(1), alphaCutoff(0.5f),
          alphaMode(AlphaMode::Opaque), doubleSided(false) {
    }

    QVector4D baseColor;
    float metallic;
    float roughness;
    float alphaCutoff;
    AlphaMode alphaMode;
    bool doubleSided;
    std::unique_ptr<QOpenGLTexture> baseColorTexture;
    std::unique_ptr<QOpenGLTexture> metallicRoughnessTexture;
};

struct MeshData {
    MeshData()
        : vertices(QOpenGLBuffer::VertexBuffer), indices(QOpenGLBuffer::IndexBuffer), material(0), indexCount(0) {
    }

    QOpenGLVertexArrayObject vao;
    QOpenGLBuffer vertices;
    QOpenGLBuffer indices;
    QVector3D center;
    unsigned material;
    GLsizei indexCount;
};

struct ModelResource {
    static std::unique_ptr<ModelResource> load(const QUrl& source, QOpenGLFunctions& gl);

    std::vector<MaterialData> materials;
    std::vector<std::unique_ptr<MeshData>> meshes;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_MODELRESOURCE_H
