# Dodoe 迁移记录 · Emberwild

记录项目迁移和后续优化。以下性能判断来自引擎源代码、场景数据及 Lua 5.4 模拟测试，实际帧耗时需在引擎中采样。

## P0　给游戏一个项目隔离的存档槽和真实时间

[LuaScriptRunSystem](../../../engine/src/runtime/function/world/systems/lua_script_run_sys.cpp) 的 initializeLua 只开放 base、coroutine、math、package、string、table、utf8。[时间绑定](../../../engine/src/runtime/function/script/lua/lua_script_bindings_time.cpp) 可取 steady time，用于同一时钟周期的间隔。它不能代表跨重启的 UTC 时间。[Scene::save](../../../engine/src/runtime/function/world/scene.cpp) 写的是工程内的 Scenes/*.doscn。用它保存玩家进度会把编辑数据和用户状态混合。

建议新增按项目和用户分隔的 readSlot、writeSlot、deleteSlot 及 unixTimeSeconds。槽位名只允许受控字符，明确区分不存在、损坏、写入失败。以临时文件加原子替换保存，保留上一版。无需开放任意路径和操作系统命令。

验收可用同一局狼群进攻中退出，重启后位置、库存、建筑、已采集与探明的格子、波次和敌人进度一致。离线 1 小时加 120 木，重复打开不得重复发放，负时间归零，超过 8 小时按 960 木处理。暂停不补发。当前项目只在同一 Lua 虚拟机内保留数据。

## P1　让 SpriteRenderer 能接收 Sprite 引用

[资源绑定](../../../engine/src/runtime/function/script/lua/lua_resource_bindings.cpp) 提供 Sprite 资源类型，[SpriteRendererComponent](../../../engine/src/runtime/function/world/components/sprite_renderer_component.h) 持有 PPtr<Sprite>，但 [Lua 组件绑定](../../../engine/src/_generated/script/lua_bindings_components.generated.cpp) 只暴露 flip、pivot、depth、color 和两个排序字段。在 [Lua 自定义绑定](../../../engine/src/runtime/function/script/lua/lua_script_bindings_custom.h) 里有 InstancedMeshRendererComponent 的 mesh 属性可借鉴。Python 侧也已有 SpriteRendererComponent 的 PPtr 属性。

场景保留 1,966 个预置精灵实体，另有相机和控制器。[View.lua](Assets/Scripts/Emberwild/View.lua) 通过 `GameObject:setActive` 停用闲置槽位，首次使用时才取变换和渲染组件。旧版宿主缺少该接口时仍将闲置槽位移到视野外。预置容量仍会影响场景文件大小、层级面板和加载时间。

建议让 Lua 按资源路径和 local_id 取得 Sprite，支持 renderer.sprite 的赋值、置空、与资源失效处理，写入后设置 dirty。先用一个实体循环切换九个图集切片，检查切片 UV、自然尺寸和热重载。再考虑提供一批精灵实例共享一个提交入口。这样可以用按屏幕所需数量增长的池，消除按切片预占的浪费。

## 精灵同步与地形缓存

[Lua 组件绑定](../../../engine/src/_generated/script/lua_bindings_components.generated.cpp) 已通过 setter 标记颜色、翻转和锚点变化。[精灵系统](../../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp) 会在提交时应用锚点，项目不再交替修改深度来触发刷新。

地形缓存按可见格范围和 `terrainRevision` 更新。新增会改变地表或建筑占用的操作时，需像 [Camp.lua](Assets/Scripts/Emberwild/Camp.lua) 中的采集、建造和拆除一样更新版本。水波和动态遮挡仍按帧更新。

在 Tracy 中对比出生点静止、持续移动和守夜三段。观察 `Sprites active` 和 `Sprites submitted`，后者仅统计本次成功提交的精灵。结合 `SpriteRendererRunSystem::scanAndSync`、`Transforms dirty` 和 `Emberwild::background` 判断开销来自精灵同步、变换还是 Lua。若主线程与渲染线程都很短，检查 `Frame interval (us)` 和 `Cakery::frameDeferred`。

## P1　中文文本和交互控件

[GameHUD.doui](Assets/UI/GameHUD.doui) 已接入运行时 UI。中文由 [UILabel](../../../engine/src/runtime/function/ui/ui_label.cpp) 使用字体图集显示，按钮由引擎进行命中测试。点击事件调用 [Hud.lua](Assets/Scripts/Emberwild/Hud.lua) 的 `onAction(id)`，再进入与键盘共用的动作处理逻辑。

验收时检查中文、数字和拉丁字母混排，切换地图和手册，确认点击按钮时不会在世界内放置建筑。停止后重新进入，单次点击只应触发一次动作。

## P2　让相机统一处理屏幕和世界坐标

[CameraRunSystem](../../../engine/src/runtime/function/world/systems/camera_run_sys.cpp) 使用 180 / zoom 作为正交半高，结合像素宽高比生成投影。项目依照 DesktopPet 反算鼠标坐标。嵌入式视口、缩放比例、窗口坐标和像素尺寸一旦不同，脚本需要自己处理。

建议提供 screenToWorld、worldToScreen、当前游戏视口矩形及指针是否在视口内。验收时在独立窗口、停靠面板和高 DPI 下点击同一个树根，返回同一格。

## P2　模块重载和项目启动

[LuaScriptRunSystem](../../../engine/src/runtime/function/world/systems/lua_script_run_sys.cpp) 轮询挂载脚本的签名，[ResetLuaProjectModules](../../../engine/src/runtime/function/script/lua/lua_script_bindings.cpp) 在运行系统启动时清除模块缓存。仅改 require 进来的 Land.lua 或 Camp.lua 时不宜依赖入口文件监听，建议追踪项目模块依赖或提供显式重载命令。

[Sandbox 入口](../../../engine/src/sandbox/sandbox/main.cpp) 当前直接引用 Showcase.doproj。建议增加可选的项目和场景参数，保留原默认值，方便独立运行不同示例。当前请从 Cakery 导入项目。
