#ifndef VOLCANO_LOCAL_SCENEVIEW_H
#define VOLCANO_LOCAL_SCENEVIEW_H

#include <QRect>

#include <Volcano/Graphics/View.h>
#include <Volcano/Local/Common.h>
#include <Volcano/World/Camera.h>
#include <Volcano/World/Scene.h>

VOLCANO_LOCAL_BEGIN

Graphics::View buildView(const World::Scene& scene, const World::Camera& camera, const QRect& viewport);

VOLCANO_LOCAL_END

#endif // VOLCANO_LOCAL_SCENEVIEW_H
