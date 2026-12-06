#include <Volcano/Graphics/EnvironmentPass.h>

#include <array>
#include <memory>
#include <mutex>

#include <QDebug>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <Volcano/Graphics/Context.h>
#include <QScopeGuard>

#include <ktx.h>

#include <Volcano/Graphics/View.h>
#include <Volcano/Asset/Reader.h>
#include <Volcano/Diagnostic.h>

VOLCANO_GRAPHICS_BEGIN

namespace {

constexpr char environmentVertexShader[] = R"(
    out vec2 clipPosition;

    void main() {
        vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
        clipPosition = corners[gl_VertexID];
        gl_Position = vec4(clipPosition, 0.0, 1.0);
    }
)";

constexpr char environmentFragmentShader[] = R"(
    uniform samplerCube skybox;
    uniform bool useSkybox;
    uniform vec4 backgroundColor;
    uniform mat4 worldFromClip;
    in vec2 clipPosition;
    out vec4 pixel;

    void main() {
        if (useSkybox) {
            vec4 nearPoint = worldFromClip * vec4(clipPosition, -1.0, 1.0);
            vec4 farPoint = worldFromClip * vec4(clipPosition, 1.0, 1.0);
            vec3 direction = farPoint.xyz / farPoint.w - nearPoint.xyz / nearPoint.w;
            // Convert the OpenGL view convention to KTX cubemap coordinates.
            pixel = texture(skybox, vec3(direction.xy, -direction.z));
        } else {
            pixel = backgroundColor;
        }
    }
)";

GLuint loadCubemap(const QUrl& source, QOpenGLFunctions& gl) {
    const auto bytes = Asset::Reader::read(source);
    if (!bytes) {
        return 0;
    }

    ktxTexture2* rawTexture = nullptr;
    auto result = ktxTexture2_CreateFromMemory(
        reinterpret_cast<const ktx_uint8_t*>(bytes->constData()), static_cast<ktx_size_t>(bytes->size()),
        KTX_TEXTURE_CREATE_NO_FLAGS, &rawTexture);
    const std::unique_ptr<ktxTexture2, decltype(&ktxTexture2_Destroy)> texture(rawTexture, ktxTexture2_Destroy);
    if (result != KTX_SUCCESS) {
        qCWarning(graphicsLog) << "Could not read skybox texture" << source << ktxErrorString(result);
        return 0;
    }
    if (!texture->isCubemap || texture->isArray) {
        qCWarning(graphicsLog) << "Skybox texture must contain one cubemap" << source;
        return 0;
    }
    if (ktxTexture2_NeedsTranscoding(texture.get())) {
        result = ktxTexture2_TranscodeBasis(texture.get(), KTX_TTF_RGBA32, 0);
        if (result != KTX_SUCCESS) {
            qCWarning(graphicsLog) << "Could not transcode skybox texture" << source << ktxErrorString(result);
            return 0;
        }
    }

    GLint unpackBuffer = 0;
    gl.glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer);
    gl.glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    constexpr std::array<GLenum, 3> unpackModes{GL_UNPACK_ROW_LENGTH, GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_PIXELS};
    std::array<GLint, unpackModes.size()> unpackValues{};
    for (std::size_t i = 0; i < unpackModes.size(); ++i) {
        gl.glGetIntegerv(unpackModes[i], &unpackValues[i]);
        gl.glPixelStorei(unpackModes[i], 0);
    }
    const auto restoreUnpack = qScopeGuard([&] {
        for (std::size_t i = 0; i < unpackModes.size(); ++i) {
            gl.glPixelStorei(unpackModes[i], unpackValues[i]);
        }
        gl.glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpackBuffer);
    });
    GLuint id = 0;
    GLenum target = 0;
    GLenum error = GL_NO_ERROR;
    // libktx uses shared OpenGL dispatch and capability state.
    static std::mutex uploadMutex;
    {
        const std::lock_guard lock(uploadMutex);
        result = ktxTexture_GLUpload(ktxTexture(texture.get()), &id, &target, &error);
    }
    if (result != KTX_SUCCESS) {
        qCWarning(graphicsLog) << "Could not upload skybox texture" << source << ktxErrorString(result) << error;
        return 0;
    }
    gl.glTexParameteri(target, GL_TEXTURE_MIN_FILTER,
                       texture->numLevels > 1 || texture->generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    gl.glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.glTexParameteri(target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return id;
}
}

EnvironmentPass::EnvironmentPass(Context& context, QObject* parent)
    : Object(context, parent)
    , cubemap_(0)
    , ready_(false) {
    auto& glContext = context.glContext();
    const QByteArray vertexVersion = glContext.isOpenGLES() ? "#version 300 es\n" : "#version 150\n";
    const QByteArray fragmentVersion = glContext.isOpenGLES() ?
        QByteArrayLiteral("#version 300 es\nprecision highp float;\n") : vertexVersion;
    ready_ = program_.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexVersion + environmentVertexShader)
        && program_.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentVersion + environmentFragmentShader)
        && program_.link() && vao_.create();
    if (!ready_) {
        qCWarning(graphicsLog) << "Could not initialize the environment pass" << program_.log();
    }
}

EnvironmentPass::~EnvironmentPass() {
    context().gl().glDeleteTextures(1, &cubemap_);
}

void EnvironmentPass::draw(const View& view) {
    const auto& source = view.skyboxSource;
    const auto& color = view.backgroundColor;
    if (!ready_) {
        return;
    }

    auto& gl = context().gl();
    GLint program = 0;
    GLint vao = 0;
    GLint activeTexture = 0;
    GLint cubemap = 0;
    gl.glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    gl.glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    gl.glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
    gl.glActiveTexture(GL_TEXTURE0);
    gl.glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &cubemap);
    const auto restoreBindings = qScopeGuard([&] {
        gl.glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
        gl.glActiveTexture(activeTexture);
        gl.glBindVertexArray(vao);
        gl.glUseProgram(program);
    });

    if (source_ != source) {
        source_ = source;
        gl.glDeleteTextures(1, &cubemap_);
        cubemap_ = source_.isEmpty() ? 0 : loadCubemap(source_, gl);
    }
    if (!cubemap_ && !color.isValid()) {
        return;
    }
    if (!program_.bind()) {
        return;
    }

    QMatrix4x4 worldFromClip;
    if (cubemap_) {
        auto orientation = view.viewMatrix();
        orientation.setColumn(3, QVector4D(0, 0, 0, 1));
        bool invertible = false;
        worldFromClip = (view.projectionMatrix() * orientation).inverted(&invertible);
        if (!invertible) {
            return;
        }
        gl.glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);
    }
    program_.setUniformValue("worldFromClip", worldFromClip);
    program_.setUniformValue("skybox", 0);
    program_.setUniformValue("useSkybox", GLint(cubemap_ != 0));
    if (color.isValid()) {
        program_.setUniformValue("backgroundColor", color);
    }
    vao_.bind();

    constexpr std::array<GLenum, 4> states{GL_DEPTH_TEST, GL_CULL_FACE, GL_STENCIL_TEST, GL_BLEND};
    std::array<GLboolean, states.size()> wasEnabled{};
    for (std::size_t i = 0; i < states.size(); ++i) {
        wasEnabled[i] = gl.glIsEnabled(states[i]);
        gl.glDisable(states[i]);
    }
    gl.glDrawArrays(GL_TRIANGLES, 0, 3);
    for (std::size_t i = 0; i < states.size(); ++i) {
        if (wasEnabled[i]) {
            gl.glEnable(states[i]);
        }
    }
}

VOLCANO_GRAPHICS_END
