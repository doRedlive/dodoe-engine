# 用 Showcase 读懂 2D、3D 和脚本生成的场景

[文档中心](../README.md) · [打开工程](first-scene.md) · [场景格式](project.md)

打开 [Showcase](../../tests/Projects/Showcase/Showcase.doproj) 后，从项目资源里选择下面的场景。也可以直接阅读链接中的文本。每次只改一个值，做写入实验时使用场景副本。

| 想看什么 | 打开场景 | 在场景里找 |
|---|---|---|
| 2D 镜头、精灵、刚体 | [Test2D](../../tests/Projects/Showcase/Assets/Scenes/Test2D.doscn) | `Main Camera`、`Grm`、`Rect Renderer` |
| 3D 镜头、网格、灯光 | [ModelTest](../../tests/Projects/Showcase/Assets/Scenes/ModelTest.doscn) | `Primary Camera`、`Avocado`、`Sun Light` |
| Lua 脚本分工 | [VoxelWorld](../../tests/Projects/Showcase/Assets/Scenes/VoxelWorld.doscn) | `Voxel Input Manager`、`Voxel UI` |
| 托管脚本组织关卡 | [SurvivalGame](../../tests/Projects/Showcase/Assets/Scenes/SurvivalGame.doscn) | `SurvivalGameController` 的 `m_managed_components` |

## Test2D：先校准镜头，再排查精灵

`Main Camera` 的 Tag 为 `PrimaryCamera`。这是标签，和实体名可以不同。[CameraRunSystem](../../engine/src/runtime/function/world/systems/camera_run_sys.cpp) 从激活实体收集相机，优先排列带这个标签的相机。`CameraComponent.type` 为 2 表示正交，为 1 表示透视，定义见 [camera_component.h](../../engine/src/runtime/function/world/components/camera_component.h)。

1. **看范围**。按 [CameraViewport](../../engine/src/runtime/service/camera/camera_viewport.h) 的公式，正交可见高度为 `2 × ortho_size / zoom`，宽度再乘帧缓冲宽高比。本场景为保留旧像素世界布局显式设置了 `ortho_size = 180`，所以可见高度仍为 `360 / zoom`；16∶9 下 zoom 从 1 增到 2，可见范围从 640 × 360 缩为 320 × 180 个世界单位。新场景默认 `ortho_size = 5.4`（zoom = 1 时可见高度 10.8 U）。物体屏幕占比随 zoom 变大。
2. **看落点**。鼠标位置用逻辑像素，屏幕左上是原点，世界 Y 向上。视口中心应落在相机中心。改变窗口大小后再测一次，详见 [Lua 坐标换算](../reference/scripting/lua-scripting.md#正交相机坐标)。
3. **看精灵**。对比 `Grm` 与 `Grm(1)` 的 Transform、颜色及 Sprite 引用。`pivot = (0, 0)` 表示中心，`(0, -0.5)` 对应底边中央。排查遮挡时一起记录 `sorting_layer`、`order_in_layer`、`depth` 和世界 Z。实现见 [精灵同步](../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp)。
4. **看碰撞**。`Rect Renderer` 里能找到旧名 `BoxCollider2dComponent` 和 `Rigidbody2dComponent`。[ComponentDB](../../engine/src/runtime/core/meta/component_db.cpp) 把它们映射到 `BoxCollider2DComponent` 与 `Rigidbody2DComponent`。写新代码用规范名，图形尺寸与碰撞形状分别核对。

验证时先恢复初始 zoom，再单改一个精灵的颜色。若两个精灵一起变化，检查改的是实例字段还是共享资源。若贴图被换回，查 [动画覆盖](../reference/modules/simulation.md#animation)。

## ModelTest：区分相机、网格和光照

1. 选择 `Primary Camera`，找到 [ModelTestFlyCamera.lua](../../tests/Projects/Showcase/Assets/Scripts/ModelTestFlyCamera.lua)。Play 后让游戏视口获得焦点，按住右键配合 WASD 移动，Alt 加左键拖动环绕。脚本在 `looking` 分支读取 Move，只按 W 不足以验证移动。
2. 选择 `Avocado`，查看 [MeshRendererComponent](../../engine/src/runtime/function/world/components/mesh_renderer_component.h) 的 `mesh`、`visible`、`section_index`、`override_materials`。先确认网格就绪且在视锥内，再查材质。示例中覆盖列表为空，不能仅凭这一点判定材质丢失。
3. 对比 `Sun Light`、`Sky Light`、`Key Point Light`。在副本中一次只调整一盏灯，保持镜头和材质不变。物体轮廓可见但颜色错误时，检查 [材质参数](../reference/rendering/material-system.md) 和 [着色器绑定](../reference/rendering/shader-system.md)。
4. 没有目标网格提交时，从 [MeshRendererRunSystem](../../engine/src/runtime/function/world/systems/mesh_renderer_run_sys.cpp) 查到 [GpuScene](../reference/rendering/gpu-scene.md)。先确认运行模式支持 3D，记录当前管线再解释剔除结果。

## VoxelWorld 与 SurvivalGame：运行后才出现的东西在哪

**VoxelWorld** 把动作注册、世界生成、角色移动、交互和 HUD 拆成多个行为。[输入](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/InputManager.lua) 定义键位，[角色](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/PlayerController.lua) 读取动作，[共享状态](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/state.lua) 与 [HUD](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/Hud.lua) 连接玩法和展示。先看 [H 键跟踪](first-scene.md)，再查 [方块交互](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/BlockInteraction.lua)。

**SurvivalGame** 的场景文件只存一个控制器实体。先读托管类型 `Showcase.SurvivalGame` 和序列化参数，再看 [Start、Update 和 OnDestroy](../../tests/Projects/Showcase/Assets/Scripts/Survival/SurvivalGame.cs)。同一个 partial 类还拆分了 [战斗](../../tests/Projects/Showcase/Assets/Scripts/Survival/SurvivalGame.Combat.cs) 与 [升级](../../tests/Projects/Showcase/Assets/Scripts/Survival/SurvivalGame.Upgrades.cs)，[HUD](../../tests/Projects/Showcase/Assets/Scripts/Survival/SurvivalHud.cs) 单独管理。

例如“把敌人上限调到 200”，先查场景中已有的 `maxEnemies` 和 `Start` 中的范围限制，再决定改场景实例还是新实例默认值。验证时看进入 Play 后的有效值，不能仅依据脚本字段的初始值。
