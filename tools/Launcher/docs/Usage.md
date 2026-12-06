# Launcher

Run `VolcanoLauncher path/to/scene.qml`. The QML root must be a `Volcano.World` `Scene`. Set `Scene.camera` in QML to select the primary camera, or place a `Camera` component on an entity to use the first camera in scene order.

Launcher’s `main()` creates a `QGuiApplication` and `Window` (`QOpenGLWindow`). `Window` owns the `Gameplay` controller, `Graphics::Renderer` and latest `Graphics::View` snapshot; the main thread runs `QGuiApplication::exec()`, renders the latest available snapshot in `paintGL()`, and schedules subsequent frames via `frameSwapped`. The window requests vertical synchronization with a swap interval of one; actual synchronization depends on the platform and graphics driver. Frame intervals above 250 ms are limited to 250 ms. Without a camera, no frame is submitted.

The QML engine, scene and physics system live inside a worker object moved onto a dedicated `QThread` managed by `Gameplay`. Graphics resources are destroyed with the window's OpenGL context current.

After scene creation, the QML context property `physics` provides the scene's physics system. It is initially null while the scene's QML objects are being created; bindings and `Connections` can observe the subsequent assignment. See `runtime/Physics/docs/RigidBody.md` for operations and contact signals.

The gameplay thread runs QML, scene updates and physics independently, and publishes render snapshots as values. A pending snapshot is replaced by a newer one if the client has not consumed it. The main thread sends viewport changes and draws the latest snapshot without waiting for the next gameplay update; rendered state may therefore lag behind gameplay. Qt Quick UI objects must be created and managed on the GUI thread separately.

The gameplay QML context exposes `input` from scene creation. Window key, mouse and wheel events are delivered in order on the gameplay thread before the next physics update; consecutive mouse moves can be coalesced. Positions use window-local logical coordinates, and wheel deltas use Qt angle-delta units. Focus loss clears held keys and buttons and emits release signals.

```qml
import QtQml 2.0
import Volcano.World 1.0

Scene {
    Entity {
        Connections {
            target: input
            function onKeyPressed(key, autoRepeat) {
                if (key === Qt.Key_Space && !autoRepeat)
                    console.log("jump")
            }
        }
    }
}
```

QML can query `input.isKeyDown(key)`, `input.isMouseButtonDown(button)`, `input.mousePosition`, `input.mouseButtons` and `input.modifiers`. Signals include `keyPressed`, `keyReleased`, `mousePressed`, `mouseReleased`, `mouseMoved`, `wheelMoved` and `focusLost`.
