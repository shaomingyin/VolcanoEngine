# Lighting

Forward and deferred rendering use the same lights. A scene can provide directional, point and spot light components on enabled entities. Point and spot light intensity falls with the square of distance. `SpotLight.coneAngle` is the cone half-angle in degrees, greater than 0 and less than 90; it defaults to 45. Light positions and directions include the entity transform and component offset.

The current shaders use the first eight supported lights in scene order. Environment ambient light adds diffuse illumination. Skybox rendering supplies the visible background; it is not yet image-based lighting.
