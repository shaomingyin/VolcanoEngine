#include <Volcano/Graphics/ModelResource.h>
#include <Volcano/Diagnostic.h>

#include <algorithm>
#include <cstddef>
#include <limits>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QOpenGLFunctions>

#include <assimp/GltfMaterial.h>
#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

VOLCANO_GRAPHICS_BEGIN

namespace {

struct Vertex {
    float position[3];
    float normal[3];
    float uv[2];
};

std::unique_ptr<QOpenGLTexture> loadTexture(const aiScene& scene, const QString& directory,
                                           const aiString& name, bool srgb) {
    QImage image;
    if (const auto* embedded = scene.GetEmbeddedTexture(name.C_Str())) {
        if (embedded->mHeight == 0) {
            if (embedded->mWidth <= static_cast<unsigned>(std::numeric_limits<int>::max())) {
                image = QImage::fromData(reinterpret_cast<const uchar*>(embedded->pcData),
                                         static_cast<int>(embedded->mWidth));
            }
        } else {
            const auto* pixels = reinterpret_cast<const uchar*>(embedded->pcData);
            image = QImage(pixels, static_cast<int>(embedded->mWidth), static_cast<int>(embedded->mHeight),
                           QImage::Format_ARGB32).copy();
        }
    } else {
        image.load(QDir(directory).filePath(QString::fromUtf8(name.C_Str())));
    }
    if (image.isNull()) {
        qCWarning(graphicsLog) << "Could not load model texture" << name.C_Str();
        return {};
    }

    image = image.convertToFormat(QImage::Format_RGBA8888);
    auto texture = std::make_unique<QOpenGLTexture>(QOpenGLTexture::Target2D);
    texture->setFormat(srgb ? QOpenGLTexture::SRGB8_Alpha8 : QOpenGLTexture::RGBA8_UNorm);
    texture->setSize(image.width(), image.height());
    texture->setMipLevels(1);
    texture->allocateStorage(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8);
    texture->setData(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, image.constBits());
    texture->setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
    texture->setWrapMode(QOpenGLTexture::Repeat);
    return texture;
}

MaterialData loadMaterial(const aiScene& scene, const aiMaterial& input, const QString& directory) {
    MaterialData material;
    aiColor4D color;
    if (input.Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS) {
        material.baseColor = QVector4D(color.r, color.g, color.b, color.a);
    }
    input.Get(AI_MATKEY_METALLIC_FACTOR, material.metallic);
    input.Get(AI_MATKEY_ROUGHNESS_FACTOR, material.roughness);
    input.Get(AI_MATKEY_GLTF_ALPHACUTOFF, material.alphaCutoff);
    aiString alpha;
    input.Get(AI_MATKEY_GLTF_ALPHAMODE, alpha);
    if (QByteArrayView(alpha.C_Str()) == "BLEND") {
        material.alphaMode = AlphaMode::Blend;
    } else if (QByteArrayView(alpha.C_Str()) == "MASK") {
        material.alphaMode = AlphaMode::Mask;
    }
    int doubleSided = 0;
    input.Get(AI_MATKEY_TWOSIDED, doubleSided);
    material.doubleSided = doubleSided != 0;
    aiString path;
    if (input.GetTexture(AI_MATKEY_BASE_COLOR_TEXTURE, &path) == AI_SUCCESS) {
        material.baseColorTexture = loadTexture(scene, directory, path, true);
    }
    if (input.GetTexture(AI_MATKEY_GLTF_PBRMETALLICROUGHNESS_METALLICROUGHNESS_TEXTURE, &path) == AI_SUCCESS) {
        material.metallicRoughnessTexture = loadTexture(scene, directory, path, false);
    }
    return material;
}

std::unique_ptr<MeshData> loadMesh(const aiMesh& input, QOpenGLFunctions& gl) {
    constexpr auto maxBuffer = static_cast<unsigned>(std::numeric_limits<int>::max());
    if (!input.HasPositions() || !input.HasNormals() || input.mNumVertices == 0
        || input.mNumVertices > maxBuffer / sizeof(Vertex) || input.mNumFaces > maxBuffer / (3 * sizeof(GLuint))) {
        return {};
    }
    std::vector<Vertex> vertices;
    vertices.reserve(input.mNumVertices);
    QVector3D low(input.mVertices[0].x, input.mVertices[0].y, input.mVertices[0].z);
    auto high = low;
    for (unsigned i = 0; i < input.mNumVertices; ++i) {
        const auto& p = input.mVertices[i];
        const auto& n = input.mNormals[i];
        const auto uv = input.HasTextureCoords(0) ? input.mTextureCoords[0][i] : aiVector3D{};
        vertices.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {uv.x, uv.y}});
        low = QVector3D(std::min(low.x(), p.x), std::min(low.y(), p.y), std::min(low.z(), p.z));
        high = QVector3D(std::max(high.x(), p.x), std::max(high.y(), p.y), std::max(high.z(), p.z));
    }
    std::vector<GLuint> indices;
    indices.reserve(input.mNumFaces * 3);
    for (unsigned i = 0; i < input.mNumFaces; ++i) {
        const auto& face = input.mFaces[i];
        if (face.mNumIndices == 3) {
            indices.insert(indices.end(), face.mIndices, face.mIndices + 3);
        }
    }
    if (indices.empty()) {
        return {};
    }

    auto mesh = std::make_unique<MeshData>();
    if (!mesh->vao.create()) {
        return {};
    }
    mesh->vao.bind();
    if (!mesh->vertices.create() || !mesh->vertices.bind() || !mesh->indices.create() || !mesh->indices.bind()) {
        return {};
    }
    mesh->vertices.allocate(vertices.data(), static_cast<int>(vertices.size() * sizeof(Vertex)));
    mesh->indices.allocate(indices.data(), static_cast<int>(indices.size() * sizeof(GLuint)));
    gl.glEnableVertexAttribArray(0);
    gl.glEnableVertexAttribArray(1);
    gl.glEnableVertexAttribArray(2);
    gl.glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             reinterpret_cast<const void*>(offsetof(Vertex, position)));
    gl.glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             reinterpret_cast<const void*>(offsetof(Vertex, normal)));
    gl.glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             reinterpret_cast<const void*>(offsetof(Vertex, uv)));
    mesh->center = (low + high) * 0.5f;
    mesh->material = input.mMaterialIndex;
    mesh->indexCount = static_cast<GLsizei>(indices.size());
    return mesh;
}

}

std::unique_ptr<ModelResource> ModelResource::load(const QUrl& source, QOpenGLFunctions& gl) {
    const auto suffix = QFileInfo(source.path()).suffix().toLower();
    if (suffix != QStringLiteral("gltf") && suffix != QStringLiteral("glb")) {
        return {};
    }

    Assimp::Importer importer;
    importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);
    const aiScene* scene = nullptr;
    QString directory;
    constexpr unsigned flags = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_PreTransformVertices
        | aiProcess_ValidateDataStructure | aiProcess_FlipUVs;
    if (source.scheme() == QStringLiteral("qrc")) {
        QFile file(QStringLiteral(":") + source.path());
        directory = QFileInfo(file).path();
        if (file.open(QIODevice::ReadOnly)) {
            const auto bytes = file.readAll();
            scene = importer.ReadFileFromMemory(bytes.constData(), bytes.size(), flags, suffix.toLatin1().constData());
        }
    } else if (source.isLocalFile() || source.isRelative()) {
        const auto path = source.isLocalFile() ? source.toLocalFile() : source.path();
        directory = QFileInfo(path).absolutePath();
        scene = importer.ReadFile(path.toUtf8().constData(), flags);
    }
    if (!scene || !scene->HasMeshes()) {
        qCWarning(graphicsLog) << "Could not load model" << source << importer.GetErrorString();
        return {};
    }

    auto model = std::make_unique<ModelResource>();
    model->materials.reserve(scene->mNumMaterials);
    for (unsigned i = 0; i < scene->mNumMaterials; ++i) {
        model->materials.push_back(loadMaterial(*scene, *scene->mMaterials[i], directory));
    }
    model->meshes.reserve(scene->mNumMeshes);
    for (unsigned i = 0; i < scene->mNumMeshes; ++i) {
        if (auto mesh = loadMesh(*scene->mMeshes[i], gl)) {
            model->meshes.push_back(std::move(mesh));
        }
    }
    return model;
}

VOLCANO_GRAPHICS_END
