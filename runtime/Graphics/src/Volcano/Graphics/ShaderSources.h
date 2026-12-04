#ifndef VOLCANO_GRAPHICS_SHADERSOURCES_H
#define VOLCANO_GRAPHICS_SHADERSOURCES_H

#include <Volcano/Graphics/Common.h>

VOLCANO_GRAPHICS_BEGIN

namespace ShaderSources {

inline constexpr char meshVertex[] = R"(
    layout(location = 0) in vec3 position;
    layout(location = 1) in vec3 normal;
    layout(location = 2) in vec2 uv;
    uniform mat4 modelView;
    uniform mat4 projection;
    uniform mat3 normalMatrix;
    out vec3 viewPosition;
    out vec3 viewNormal;
    out vec2 materialUv;
    void main() {
        vec4 p = modelView * vec4(position, 1.0);
        viewPosition = p.xyz;
        viewNormal = normalMatrix * normal;
        materialUv = uv;
        gl_Position = projection * p;
    }
)";

inline constexpr char material[] = R"(
    uniform vec4 baseColor;
    uniform float metallic;
    uniform float roughness;
    uniform int alphaMode;
    uniform float alphaCutoff;
    uniform bool hasBaseTexture;
    uniform bool hasMetallicRoughnessTexture;
    uniform sampler2D baseTexture;
    uniform sampler2D metallicRoughnessTexture;
    in vec3 viewPosition;
    in vec3 viewNormal;
    in vec2 materialUv;
    void readMaterial(out vec4 base, out vec3 normal, out vec2 metalRough) {
        base = baseColor;
        if (hasBaseTexture)
            base *= texture(baseTexture, materialUv);
        if (alphaMode == 1 && base.a < alphaCutoff)
            discard;
        base.a = alphaMode == 2 ? base.a : 1.0;
        vec2 factors = vec2(1.0);
        if (hasMetallicRoughnessTexture)
            factors = texture(metallicRoughnessTexture, materialUv).bg;
        metalRough = clamp(vec2(metallic, roughness) * factors, 0.0, 1.0);
        normal = normalize(gl_FrontFacing ? viewNormal : -viewNormal);
    }
)";

inline constexpr char lighting[] = R"(
    uniform int lightCount;
    uniform int lightTypes[8];
    uniform vec3 lightPositions[8];
    uniform float lightCones[8];
    uniform vec3 ambientRadiance;
    uniform vec3 lightDirections[8];
    uniform vec3 lightRadiances[8];
    uniform bool orthographic;
    vec3 shade(vec3 base, float metal, float rough, vec3 normal, vec3 position) {
        vec3 V = orthographic ? vec3(0, 0, 1) : normalize(-position);
        float NoV = max(dot(normal, V), 0.0);
        if (NoV <= 0.0)
            return vec3(0.0);
        vec3 result = base * (1.0 - metal) * ambientRadiance;
        for (int i = 0; i < lightCount; ++i) {
        vec3 toLight = lightPositions[i] - position;
        float distanceSquared = max(dot(toLight, toLight), 0.0001);
        vec3 L = lightTypes[i] == 0 ? lightDirections[i] : normalize(toLight);
        float attenuation = lightTypes[i] == 0 ? 1.0 : 1.0 / distanceSquared;
        if (lightTypes[i] == 2) {
            float angle = dot(L, lightDirections[i]);
            attenuation *= smoothstep(lightCones[i], min(1.0, lightCones[i] + 0.05), angle);
        }
        float NoL = max(dot(normal, L), 0.0);
        if (NoL <= 0.0)
            continue;

        vec3 H = normalize(L + V);
        float NoH = max(dot(normal, H), 0.0);
        float VoH = max(dot(V, H), 0.0);
        float a = max(rough * rough, 0.0025);
        float a2 = a * a;
        float d = NoH * NoH * (a2 - 1.0) + 1.0;
        float D = a2 / (3.14159265 * d * d);
        float G = 0.5 / max(NoL * sqrt(a2 + (1.0 - a2) * NoV * NoV)
                          + NoV * sqrt(a2 + (1.0 - a2) * NoL * NoL), 0.0001);
        vec3 F0 = mix(vec3(0.04), base, metal);
        vec3 F = F0 + (1.0 - F0) * pow(1.0 - VoH, 5.0);
        vec3 diffuse = (1.0 - F) * (1.0 - metal) * base / 3.14159265;
        result += (diffuse + D * G * F) * lightRadiances[i] * NoL * attenuation;
        }
        return result;
    }
)";

inline constexpr char forwardFragment[] = R"(
    out vec4 color;
    void main() {
        vec4 base;
        vec3 normal;
        vec2 metalRough;
        readMaterial(base, normal, metalRough);
        color = vec4(shade(base.rgb, metalRough.x, metalRough.y, normal, viewPosition) * base.a, base.a);
    }
)";

inline constexpr char geometryFragment[] = R"(
    layout(location = 0) out vec4 baseMetallic;
    layout(location = 1) out vec4 normalRoughness;
    layout(location = 2) out vec4 positionCoverage;
    void main() {
        vec4 base;
        vec3 normal;
        vec2 metalRough;
        readMaterial(base, normal, metalRough);
        baseMetallic = vec4(base.rgb, metalRough.x);
        normalRoughness = vec4(normal, metalRough.y);
        positionCoverage = vec4(viewPosition, 1.0);
    }
)";

inline constexpr char fullscreenVertex[] = R"(
    out vec2 uv;
    void main() {
        const vec2 corners[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
        vec2 corner = corners[gl_VertexID];
        uv = corner * 0.5 + 0.5;
        gl_Position = vec4(corner, 0, 1);
    }
)";

inline constexpr char deferredFragment[] = R"(
    uniform sampler2D baseMetallic;
    uniform sampler2D normalRoughness;
    uniform sampler2D positionCoverage;
    out vec4 color;
    void main() {
        ivec2 pixel = ivec2(gl_FragCoord.xy);
        vec4 position = texelFetch(positionCoverage, pixel, 0);
        if (position.w == 0.0)
            discard;
        vec4 base = texelFetch(baseMetallic, pixel, 0);
        vec4 normal = texelFetch(normalRoughness, pixel, 0);
        color = vec4(shade(base.rgb, base.a, normal.a, normalize(normal.rgb), position.xyz), 1.0);
    }
)";

inline constexpr char compositeFragment[] = R"(
    uniform sampler2D shaded;
    in vec2 uv;
    out vec4 color;
    void main() {
        vec4 sampleColor = texture(shaded, uv);
        if (sampleColor.a <= 0.0)
            discard;
        vec3 linear = max(sampleColor.rgb / sampleColor.a, vec3(0));
        vec3 mapped = 1.0 - 1.0 / (linear + 1.0);
        vec3 srgb = mix(12.92 * mapped, 1.055 * pow(mapped, vec3(1.0 / 2.4)) - 0.055,
                        greaterThan(mapped, vec3(0.0031308)));
        color = vec4(srgb * sampleColor.a, sampleColor.a);
    }
)";

}

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_SHADERSOURCES_H
