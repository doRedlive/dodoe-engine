# 工程、场景与资源路径

[文档中心](../README.md) / 工程　·　[World](../reference/modules/world.md) · [资产导入](../reference/core/resource.md)

## 一条路径怎么解读

打开 [Showcase 工程描述](../../tests/Projects/Showcase/Showcase.doproj)，把下面四个字段和文件树对上。

```json
{
  "Project": {
    "Name": "Showcase",
    "ProjectPath": "Showcase.doproj",
    "AssetDirectory": "Assets",
    "StartSceneName": "VoxelWorld"
  }
}
```

[ProjectSerializer](../../engine/src/runtime/core/project/project_serializer.cpp) 要求有 `Project` 对象及 `Name`、`AssetDirectory`。旧字段 `StartScene` 可按文件名回退。运行时 [SystemContext](../../engine/src/runtime/core/context/system_context.cpp) 还会检查启动场景名及加载结果。用新格式时填场景名，省去目录和扩展名。

| 输入 | 谁解析 | Showcase 中的结果 |
|---|---|---|
| `StartSceneName = "VoxelWorld"` | `World::loadScene` 拼上 `Scenes/` 和 `.doscn` | [Assets/Scenes/VoxelWorld.doscn](../../tests/Projects/Showcase/Assets/Scenes/VoxelWorld.doscn) |
| `LuaScriptComponent.script` | Lua 脚本资产引用解析为 `LuaScript`，其 `source_path = "Scripts/VoxelWorld/Hud.lua"` 相对工程资源目录 | [Assets/Scripts/VoxelWorld/Hud.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/Hud.lua) |
| `require("VoxelWorld.config")` | Lua 模块搜索路径 | [Assets/Scripts/VoxelWorld/config.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/config.lua) |
| `ProjectSettings/ProjectSettings.json` | 应用、窗口、渲染与物理等工程设置 | [Showcase 工程设置](../../tests/Projects/Showcase/ProjectSettings/ProjectSettings.json) |

启动时打开了错误场景，先区分工程启动设置、编辑器当前文档和运行时活动场景。它们可以不同。新工程默认文件见 [项目管理器](../../engine/src/editor/ui/shell/ProjectManagerWindow.cpp)，配置优先级见 [配置系统](../reference/core/configuration.md)。

## 阅读场景文件

`.doscn` 是 JSON。先从 `m_entities` 找实体，再看 `m_native_components` 与 `m_managed_components`。例如 VoxelWorld 的输入实体叫 `Voxel Input Manager`，UUID 为 `910008`。原生脚本组件记录如下。

```json
{
  "m_component": "{\"enabled\":true,\"script\":{\"asset_id\":790000000000000108,\"sub_object_id\":0}}",
  "m_type_name": "LuaScriptComponent"
}
```

`m_component` 是一层 **JSON 字符串**。工具先解析场景，再解析这个字段，就能读到 `enabled`。读写时保留 UUID 的全部精度、未知字段和其他组件。优先用编辑器操作层级与引用，避免手改父子关系、复制 UUID 或把字符串改成对象。对 Prefab 要单独检查 [实例保存规则](../reference/modules/prefab.md)。

## 按扩展名找入口

| 内容 | 文件 | 接下来读 |
|---|---|---|
| 场景与可复用子树 | `.doscn`、`.prefab` | [场景](../reference/modules/world.md) · [Prefab](../reference/modules/prefab.md) |
| 动作与布局 | `.doinput`、`.doui` | [输入与 UI](../reference/modules/ui-input-window.md) · [布局样例](../../tests/Projects/Showcase/Assets/UI/VoxelHud.doui) |
| 材质、着色器和环境 | `.domat`、`.shader`、`.docubemap` | [材质](../reference/rendering/material-system.md) · [Shader](../reference/rendering/shader-system.md) |
| 动画和物理材质 | `.doaniclip`、`.doanim`、`.dopmat` | [模拟](../reference/modules/simulation.md) |
| 地图与图块集 | `.tmj`、`.tsx` | [Tilemap](../reference/rendering/tilemap.md) |
| 特效与音频 | `.dopfx`、`.wav` 等 | [粒子与音频](../reference/modules/effects.md) |

文件类型以 [资产类型表](../../engine/src/runtime/resource/asset/asset_type_registry.h) 和 [导入逻辑](../../engine/src/runtime/resource/asset/asset_manager.cpp) 为准。移动已有资源要保留配套 `.meta` 与引用关系。导入新素材时确认资产库里能找到它，再给组件赋值，最后保存并重新打开场景，核对资源是否仍在。图集还要核对子资源 ID。

## 保存前先决定数据属于谁

| 目标 | 持久化位置 | 验证方法 |
|---|---|---|
| 关卡初始摆放 | 编辑状态下保存的场景 | 重开文档检查 Transform |
| 多处共享的物体定义 | Prefab 源文件 | 对比两个实例及各自覆盖值 |
| 玩家进度 | 游戏自己的存档槽 | 停止再 Play，核对业务版本和读档状态码 |
| 临时倒计时 | 脚本实例字段 | 重新创建实例后从初值开始 |

场景保存会改写项目数据。玩家进度可参考 [计数器](counter.md)，不要为了保留分数把当前运行现场写回关卡。
