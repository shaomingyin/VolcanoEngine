#include <Volcano/Support/SceneView.h>

#include <cmath>

#include <QThread>
#include <QtMath>

#include <Volcano/World/ColorEnvironment.h>
#include <Volcano/World/DirectionalLight.h>
#include <Volcano/World/Entity.h>
#include <Volcano/World/Light.h>
#include <Volcano/World/Model.h>
#include <Volcano/World/PointLight.h>
#include <Volcano/World/SkyboxEnvironment.h>
#include <Volcano/World/SpotLight.h>

VOLCANO_SUPPORT_BEGIN

namespace {

float srgbToLinear(float value) {
    return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
}

} // namespace

Graphics::View buildView(const World::Scene& scene, const World::Camera& camera, const QRect& viewport) {
    Q_ASSERT(scene.thread() == QThread::currentThread());
    Q_ASSERT(camera.thread() == scene.thread());
    Graphics::View frame(viewport, camera.viewMatrix(), camera.projectionMatrix());
    auto* environment = scene.environment();
    if (const auto* skybox = qobject_cast<const World::SkyboxEnvironment*>(environment)) {
        frame.skyboxSource = skybox->source();
    } else if (const auto* color = qobject_cast<const World::ColorEnvironment*>(environment)) {
        frame.backgroundColor = color->color();
    }
    if (environment) {
        const auto* light = environment->ambientLight();
        const auto& color = light->color();
        frame.ambient = light->strength() * QVector3D(srgbToLinear(color.redF()), srgbToLinear(color.greenF()),
                                                       srgbToLinear(color.blueF()));
    }
    scene.visitComponents([&frame](const World::Entity& entity, QObject& component) {
        if (!entity.isEnabled()) {
            return;
        }
        if (const auto* model = qobject_cast<const World::Model*>(&component)) {
            frame.models.push_back({model->source(), entity.transform().toMatrix()});
        }
        auto* light = qobject_cast<World::Light*>(&component);
        if (!light || light->strength() <= 0) {
            return;
        }
        const auto* spot = qobject_cast<World::SpotLight*>(light);
        const auto* directional = qobject_cast<World::DirectionalLight*>(light);
        const auto* point = qobject_cast<World::PointLight*>(light);
        if (!directional && !point) {
            return;
        }
        const auto matrix = entity.transform().toMatrix() * light->offset()->toMatrix();
        const auto direction = directional ? matrix.mapVector(directional->direction()).normalized() : QVector3D();
        if (directional && direction.isNull()) {
            return;
        }
        const auto& color = light->color();
        frame.lights.push_back({spot ? 2 : (point ? 1 : 0), matrix.map(QVector3D()), direction,
            light->strength() * QVector3D(srgbToLinear(color.redF()), srgbToLinear(color.greenF()),
                                          srgbToLinear(color.blueF())),
            spot ? std::cos(qDegreesToRadians(spot->coneAngle())) : 0.0f});
    });
    return frame;
}

VOLCANO_SUPPORT_END
