# Dodoe 迁移记录 · Emberwild

下面的判断来自迁移时的引擎源代码、场景数据及 Lua 5.4 逻辑测试。P1 精灵绑定、P2 模块重载等条目已在后续引擎更新中实现，Emberwild 也已改用编辑器可见的地形 Prefab 分块、Prefab 实例与分组件脚本；保留 P0 存档等未完成建议供后续迭代参考。

## P0　给游戏一个项目隔离的存档槽和真实时间

[LuaScriptRunSystem](../../../engine/src/runtime/function/world/systems/lua_script_run_sys.cpp) 的 initializeLua 只开放 base、coroutine、math、package、string、table、utf8。[时间绑定](../../../engine/src/runtime/function/script/lua/lua_script_bindings_time.cpp) 可取 steady time，用于同一时钟周期的间隔。它不能代表跨重启的 UTC 时间。[Scene::save](../../../engine/src/runtime/function/world/scene.cpp) 写的是工程内的 Scenes/*.doscn。用它保存玩家进度会把编辑数据和用户状态混合。

建议新增按项目和用户分隔的 readSlot、writeSlot、deleteSlot 及 unixTimeSeconds。槽位名只允许受控字符，明确区分不存在、损坏、写入失败。以临时文件加原子替换保存，保留上一版。无需开放任意路径和操作系统命令。

验收可用同一局狼群进攻中退出，重启后位置、库存、建筑、已采集与探明的格子、波次和敌人进度一致。离线 1 小时加 120 木，重复打开不得重复发放，负时间归零，超过 8 小时按 960 木处理。暂停不补发。当前项目只在同一 Lua 虚拟机内保留数据。

## P1　让 SpriteRenderer 能接收 Sprite 引用（已完成）

迁移时 [Lua 组件绑定](../../../engine/src/_generated/script/lua_bindings_components.generated.cpp) 只暴露 flip、pivot、depth、color 和两个排序字段，场景因此预置了 1,966 个精灵实体作为固定对象池。项目现在把地图作为四个编辑器可见的 `Prefabs/Terrain/TerrainChunk_*.prefab` 实例放入场景（[WorldView.lua](Assets/Scripts/Emberwild/WorldView.lua) 只更新已有精灵的明暗/遮挡，不生成地图），并通过 [lua_script_bindings_custom.h](../../../engine/src/runtime/function/script/lua/lua_script_bindings_custom.h) 的 `renderer.sprite` 切换预加载的 Sprite 资源；`Wilderness.doscn` 不再包含占位精灵或隐藏池。

## P1　让纯颜色、翻转和锚点修改可见（已完成）

[SpriteRendererRunSystem::needsSync](../../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp) 检查变换版本、排序、深度和 dirty。当前 `color`、`flip`、`pivot` 的脚本赋值已通过 `setColor` / `setFlip` / `setPivot` 标脏，[WorldView.lua](Assets/Scripts/Emberwild/WorldView.lua) 也移除了早期交替写入 `depth` 的补偿。`syncSpriteRenderer` 的世界矩阵为 `W × S(natural) × T(-pivot)`，pivot 已按 natural size 归一；项目在 `WorldView.lua` 中显式设置 `sr.pivot = (0, 0)`，脚底锚点由 `PlayerView` / `WolfView` / `BuildingView` 的位置与缩放公式处理。

## 精灵同步与地形缓存

[WorldView.lua](Assets/Scripts/Emberwild/WorldView.lua) 通过 `GameObject:setActive` 停用闲置特效，旧版宿主会将它们移出视野。地形分块保留在场景中。建造、拆除和采集时，[Camp.lua](Assets/Scripts/Emberwild/Camp.lua) 更新 `terrainRevision`，使建筑占用和遮挡缓存失效。狼群进攻时仍按帧更新动态遮挡。

在 Tracy 中对比出生点静止、持续移动和守夜三段。观察 `Sprites active` 和 `Sprites submitted`，后者仅统计本次成功提交的精灵。结合 `SpriteRendererRunSystem::scanAndSync`、`Transforms dirty` 和 `Emberwild::background` 判断开销来自精灵同步、变换还是 Lua。若主线程与渲染线程都很短，检查 `Frame interval (us)` 和 `Cakery::frameDeferred`。

## P1　中文文本和交互控件

[GameHUD.doui](Assets/UI/GameHUD.doui) 已接入运行时 UI。中文由 [UILabel](../../../engine/src/runtime/function/ui/ui_label.cpp) 使用字体图集显示，按钮由引擎进行命中测试。点击事件调用 [Hud.lua](Assets/Scripts/Emberwild/Hud.lua) 的 `onAction(id)`，再进入与键盘共用的动作处理逻辑。

验收时检查中文、数字和拉丁字母混排，切换地图和手册，确认点击按钮时不会在世界内放置建筑。停止后重新进入，单次点击只应触发一次动作。

## P2　让相机统一处理屏幕和世界坐标（已完成）

[CameraRunSystem](../../../engine/src/runtime/function/world/systems/camera_run_sys.cpp) 已把正交与透视矩阵、屏幕/世界坐标换算集中到 `Camera2D` / `Camera3D` / `CameraViewport` 服务；Lua `CameraComponent` 提供 `screenToWorld`、`worldToScreen`、`getViewportRect`、`getAspect`、`getWorldSize`、`isPointerInViewport`。正交半高由 `CameraComponent.ortho_size / zoom` 决定（新场景默认 `ortho_size = 5.4`）。

旧实现使用固定 `180 / zoom` 与像素世界坐标。项目已按统一尺寸系统迁移为米制：场景与 Prefab 位置 ×0.01，贴图 PPU 1 → 100，相机 `ortho_size = 1.8`（等价于原 `180 × 0.01`），脚本帧尺寸与像素偏移按 0.01 换算，[Tests/check.lua](Tests/check.lua) 使用同一公式。验收时在独立窗口、停靠面板和高 DPI 下点击同一个树根，仍应返回同一格。

## P2　模块重载和项目启动

[LuaScriptRunSystem](../../../engine/src/runtime/function/world/systems/lua_script_run_sys.cpp) 现在会轮询 `Assets/Scripts` 下全部 Lua 文件的组合签名。检测到变化后调用 `ResetLuaProjectModules` 清空工程模块缓存，并执行现有行为的 `onFinalize` 后重新加载，因此只改 `require` 进来的 `Land.lua`、`Camp.lua` 或视图模块也会生效。场景中新增的 Prefab 实例则通过 [Lua 场景绑定](../../../engine/src/runtime/function/script/lua/lua_script_bindings_scene.cpp) 的 `instantiatePrefab` / `setParent` 挂载到层级节点。

[Sandbox 入口](../../../engine/src/sandbox/sandbox/main.cpp) 当前直接引用 Showcase.doproj。建议增加可选的项目和场景参数，保留原默认值，方便独立运行不同示例。当前请从 Cakery 导入项目。
