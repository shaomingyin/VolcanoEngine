#ifndef VOLCANO_SUPPORT_SCENEVIEW_H
#define VOLCANO_SUPPORT_SCENEVIEW_H

#include <QRect>

#include <Volcano/Graphics/View.h>
#include <Volcano/Support/Common.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/Scene.h>

VOLCANO_SUPPORT_BEGIN

Graphics::View buildView(const World::Scene& scene, const World::Camera& camera, const QRect& viewport);

VOLCANO_SUPPORT_END

#endif // VOLCANO_SUPPORT_SCENEVIEW_H
