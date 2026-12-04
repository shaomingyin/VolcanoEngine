//
//
#ifndef VOLCANO_WORLD_SPOTLIGHT_H
#define VOLCANO_WORLD_SPOTLIGHT_H

#include <Volcano/World/Common.h>
#include <Volcano/World/DirectionalLight.h>

VOLCANO_WORLD_BEGIN

class SpotLight: public DirectionalLight {
    Q_OBJECT
    Q_PROPERTY(float coneAngle READ coneAngle WRITE setConeAngle NOTIFY coneAngleChanged)

public:
    SpotLight(QObject* parent = nullptr);

public:
    float coneAngle() const noexcept;
    void setConeAngle(float angle) noexcept;

signals:
    void coneAngleChanged(float angle);

private:
    float coneAngle_;
};

VOLCANO_WORLD_END

#endif // VOLCANO_WORLD_SPOTLIGHT_H
