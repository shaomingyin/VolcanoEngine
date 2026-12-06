import QtQml 2.0
import QtQuick
import Volcano.World 1.0

Scene {
    id: root
    camera: mainCamera

    property int colorIndex: 0
    property real angle: 0
    readonly property var palette: ["#224466", "#2b5b4e", "#5b3a66", "#7a3b3b"]

    function nextColor() {
        colorIndex = (colorIndex + 1) % palette.length
        env.color = palette[colorIndex]
    }

    environment: ColorEnvironment {
        id: env
        color: root.palette[0]
        ambientLight {
            strength: 0.25
        }
    }

    Entity {
        Camera {
            id: mainCamera
            aspectRatio: 16 / 9
            Component.onCompleted: lookAt(Qt.vector3d(2.2, 1.8, 3.0), Qt.vector3d(0, 0, 0), Qt.vector3d(0, 1, 0))
        }

        DirectionalLight {
            strength: 3.0
            direction: Qt.vector3d(-0.5, -1.0, -0.4)
        }

        Connections {
            target: input
            function onKeyPressed(key, autoRepeat) {
                if (autoRepeat) {
                    return
                }
                if (key === Qt.Key_Escape) {
                    Qt.quit()
                } else if (key === Qt.Key_Space) {
                    root.nextColor()
                }
            }
            function onMousePressed(button, position) {
                if (button === Qt.LeftButton) {
                    root.nextColor()
                    console.log("clicked at:", position.x, position.y)
                }
            }
        }
    }

    Entity {
        id: cube
        Model {
            source: Qt.resolvedUrl("Cube.gltf")
        }
        Timer {
            interval: 16
            repeat: true
            running: true
            onTriggered: {
                root.angle += 0.02
                cube.transform.rotation = Qt.quaternion(Math.cos(root.angle * 0.5), 0, Math.sin(root.angle * 0.5), 0)
            }
        }
    }
}
