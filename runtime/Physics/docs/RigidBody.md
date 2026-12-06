# 在 QML 中设置刚体形状

应用启动时，在加载 QML 前调用一次 `Volcano::Simulation::Gameplay::registerQmlTypes()` 将 `Volcano.World` 类型注册到 QML。

```qml
import Volcano.World 1.0

Scene {
    Entity {
        RigidBody {
            shape: CapsuleCollisionShape {
                radius: 0.35
                cylinderHeight: 1.2
            }
        }
    }
}
```

`shape` 也可以设为 `BoxCollisionShape` 或 `SphereCollisionShape`。

QML 通过 `Entity.components` 声明物理组件。宿主在 C++ 中持有并集成 `Volcano::Physics::System`。

宿主加载场景后，用 `Physics::System physics(scene)` 创建物理系统。构造时，Physics 用实体的 `Transform` 为场景中已有的 `RigidBody` 组件创建后端刚体，随后处理场景组件的增删。每个物理系统实例固定绑定一个场景，场景的生命周期必须覆盖该实例。场景切换时，由宿主销毁旧实例并为新场景创建实例。销毁物理系统会销毁场景刚体并清除组件上的运行时关联。

每个 `RigidBody` 实例最多对应一个后端刚体。Physics 自动处理刚体的创建、加入模拟和销毁。配置无效时记录警告。整合方在场景线程调用 `System::update(deltaTime)` 后，Physics 会把每个实体的第一个已加入模拟的动态刚体的位置和旋转写回该实体的 `Transform`。Graphics 随后可直接读取场景变换。

`World::Scene::gravity` 默认是 `(0, -9.81, 0)`，可在 QML 或 C++ 中配置，运行中的物理系统会跟随场景更新。

Launcher 将场景对应的物理系统作为 QML 上下文属性 `physics` 提供。场景创建完成后该属性才可用；QML 可以在此之后调用 `physics.setLinearVelocity(body, velocity)`、`physics.addForce(body, force)`、`physics.addImpulse(body, impulse)`，或调用 `physics.raycast(origin, displacement)`。射线参数的第二项是从起点到终点的位移；命中时返回包含 `body`、`position` 和 `fraction` 的对象，未命中返回空对象。

`contactStarted(first, second)` 和 `contactEnded(first, second)` 在一次物理更新和变换同步完成后，于场景线程发出。事件反映 Jolt 的接触对：刚体休眠也可能结束接触；如果刚体已经从场景移除或销毁，则不再发出引用该刚体的事件。
