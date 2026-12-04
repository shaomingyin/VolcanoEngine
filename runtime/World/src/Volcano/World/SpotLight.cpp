//
//
#include <Volcano/World/SpotLight.h>

#include <cmath>

VOLCANO_WORLD_BEGIN

SpotLight::SpotLight(QObject* parent)
    : DirectionalLight(parent)
    , coneAngle_(45.0f) {
}

float SpotLight::coneAngle() const noexcept {
    return coneAngle_;
}

void SpotLight::setConeAngle(float angle) noexcept {
    if (std::isfinite(angle) && angle > 0.0f && angle < 90.0f && !qFuzzyCompare(coneAngle_, angle)) {
        coneAngle_ = angle;
        emit coneAngleChanged(angle);
    }
}

VOLCANO_WORLD_END
