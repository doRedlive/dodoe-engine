# 给 AI 的 Dodoe 任务指南

[文档中心](README.md) · [模块地图](reference/README.md) · [排障](guides/debugging.md) · [维护规则](maintenance.md)

目标是让接手者能回答四件事。功能在哪个工程生效，哪段代码负责，如何证明改对了，失败时如何恢复。

## 需要读写组件时

先查 [原生组件目录](../engine/src/_generated/reflection/components.schema.json) 的 `components.<类型>.fields`，也可用 `python -B scripts/generate_component_docs.py --component CameraComponent`。只使用 `bindings` 中明确列出的语言属性。C# 取 `csharp.name`，遇到 `custom` 先核对手写转换。编辑器命令 `component.schema CameraComponent` 能查当前项目覆盖后的提示和可用默认数据。新增字段按 [组件开发指南](guides/field-schema.md) 修改声明并检查产物。

## 开始前先定位

1. 阅读当前任务约束和工作区已有改动。确认用户要的是玩法、引擎能力、编辑器行为还是文档。修复玩法先沿用项目现有语言和结构。
2. 读取目标 `.doproj` 的 `AssetDirectory`、`StartSceneName`，再核对当前实际打开的场景。多个工程都有同名脚本时，按目标场景中的组件路径追踪。路径规则见 [工程指南](guides/project.md)。
3. 找到一个同语言、同入口的例子和对应实现。API 以当前源代码、绑定注册和运行环境实际提供的能力为准。`docs/plan` 记录方案，类名存在也不能证明脚本可调用。
4. 明确成功条件和不应发生的变化。先查后改，只动拥有目标行为的文件。涉及覆盖资产、写档或保存场景，确认任务已涵盖该操作。

## 按任务找文件

| 任务 | 先读 | 直接检索 | 必须区分的情况 |
|---|---|---|---|
| Lua 角色、输入或 HUD | [Lua](reference/scripting/lua-scripting.md) · [计数器](guides/counter.md) | [VoxelWorld](../tests/Projects/Showcase/Assets/Scripts/VoxelWorld) 中的 `registerActions`、`onUpdate`、`onFinalize` | 主脚本与组件、按下与按住、映射归属 |
| Python 工具或行为 | [Python](reference/scripting/python-scripting.md) | [扩展](../engine/src/runtime/function/script/python/python_script_extension.cpp) 的 `executeFile`、`loadEntityBehaviour` | 文件顶层执行与逐帧回调 |
| C# 组件和生命周期 | [C#](reference/scripting/csharp-scripting.md) | [ComponentManager](../engine/src/scriptcore/Source/World/ComponentManager.cs) 和 [Behaviour](../engine/src/scriptcore/Source/GameObject/Behaviour.cs) | 托管存储、原生代理、命令缓冲 |
| 修改关卡或模板 | [World](reference/modules/world.md) · [Prefab](reference/modules/prefab.md) | [Scene](../engine/src/runtime/function/world/scene.cpp) 的 `serialize`、`deserialize` | UUID、模板节点 ID、资源 ID |
| 新组件、语言绑定或系统 | [引擎开发](guides/engine.md) | [ComponentDB](../engine/src/runtime/core/meta/component_db.cpp)、[World](../engine/src/runtime/function/world/world.cpp) | 序列化、编辑器、脚本暴露、调度分别核对 |
| 改面板或增加命令 | [编辑器](reference/editor/editor.md) | [EditorSession](../engine/src/editor/core/EditorSession.cpp)、[内置命令](../engine/src/editor/core/commands/builtin_commands.cpp) | 文档、运行时和磁盘三份状态 |
| 缺图、卡顿、渲染 Pass | [一帧流程](reference/rendering/frame-flow.md) · [2D 提交](reference/render-2d-submission.md) | [Render](../engine/src/runtime/function/render) 里的系统提交、Feature、Pass | 游戏侧数据、图依赖、GPU 等待 |

## 示例任务：给帮助面板加第二个快捷键

假设需求是“Showcase 的 VoxelWorld 保留 H，再支持 F1 切换帮助，提示文字也要一致”。在仓库根目录可先做只读检索。

```powershell
rg -n 'InputManager.lua|Hud.lua' tests/Projects/Showcase/Assets/Scenes/VoxelWorld.doscn
rg -n 'Help|keys.H|F1|H: HELP|input_map' tests/Projects/Showcase/Assets/Scripts/VoxelWorld
rg -n 'bindKey|wasActionPressed|F1' engine/src/runtime/function/script/lua/lua_script_bindings_input.cpp
```

- [InputManager.lua](../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/InputManager.lua) 的 `addButton` 接受键列表。在已有 `Help` 的列表中追加 `keys.F1`，让两个键共用一个动作。先检查项目与编辑器快捷键冲突。
- [Hud.lua](../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/Hud.lua) 已按动作读取输入，只改帮助文字，沿用现有开关。无需创建新映射、加第二个轮询分支或修改场景数据。
- 分别按 H、F1，预期每次只翻转一次。按住不连翻，停止再 Play 后仍然只翻转一次。确认移动与时间切换未受影响。若 F1 没进入游戏，检查焦点和快捷键分发。这是示范任务，仓库示例仍以实际绑定为准。

## 默认工作流：直接读取工程

当前 [McpServer::start](../engine/src/editor/core/console/McpServer.cpp) 在两个平台分支都返回 `false`。完成文件任务无需连接编辑器。下例在仓库根目录读取 Showcase 的实际入口并列出脚本归属，不修改工程。换工程时只改第一行路径。

```powershell
$projectFile = Get-Item -LiteralPath 'tests/Projects/Showcase/Showcase.doproj'
$project = (Get-Content -Raw -Encoding utf8 -LiteralPath $projectFile.FullName | ConvertFrom-Json).Project
$assets = Join-Path $projectFile.DirectoryName $project.AssetDirectory
$sceneFile = Join-Path $assets ("Scenes/" + $project.StartSceneName + ".doscn")
$scene = Get-Content -Raw -Encoding utf8 -LiteralPath $sceneFile | ConvertFrom-Json
foreach ($entity in $scene.m_entities) {
    foreach ($component in $entity.m_native_components) {
        if ($component.m_type_name -in 'LuaScriptComponent', 'PythonScriptComponent') {
            $data = $component.m_component | ConvertFrom-Json
            $script = if ($component.m_type_name -eq 'LuaScriptComponent') { $data.script.asset_id } else { $data.script_path }
            [pscustomobject]@{
                Entity = $entity.m_name
                UUID = [string]$entity.m_uuid
                Script = $script
                Enabled = $data.enabled
            }
        }
    }
}
```

本例应找到六条 Lua 挂载记录。需要查 C# 时，另读 `m_managed_components`：每条记录用 `m_script`（`PPtr<CakeScript>`，`asset_id` 对应 `.cs.meta` 的 GUID）引用脚本资产，`m_type_name` 记录当前托管类名，字段值在 `m_component` 中；重命名或移动 `.cs` 文件时 `.cs.meta` 跟随，引用按 GUID 保持有效。场景文件反映最近保存的内容。发现同一文件有未保存的编辑器修改时，先协调写入方，避免两边互相覆盖。

## 可选工作流：已有可用的编辑器连接

仅当目标环境确实暴露工具且 AI 桥接已关联当前会话时使用。可用工具以 `tools/list` 为准，详见 [AI 命令与 MCP](reference/editor/ai-command-mcp.md)。

1. **记录初态**。用 `query.entities` 取名称和字符串 UUID，再以 `query.components <uuid>` 查原生组件类型。该命令不含字段值。需要字段时读取可用的 `cakery://scene/current` 或对应文档。保留 UUID 的全部数字。
2. **限定范围**。确认没有其他活动会话。在获准编辑的文档上用 `ai.begin_session` 建检查点。必须确认返回有效会话 ID，失败时不要执行任何依赖检查点的写入。重复 begin 会先保留旧会话。只读任务可跳过此步。
3. **逐步操作**。只传注册表声明的参数。新实体使用返回的 `data.uuid`。修改字段先确认实际类型、字段名和数据形状。遇到未知字段、空目标或执行错误，停止后续写操作，查日志并复核当前状态。
4. **核对与结束**。比对目标实体和未涉及实体。结构化调用传布尔值 `{"keep":false}` 可请求回到检查点，行式命令写 `ai.end_session false`。保留时显式用 true。核对 `kept`、文档和 `query.history`。保留会话与保存磁盘是两步。
5. **检查边界**。编辑历史无法覆盖脚本文件、存档和已写出的外部资源。不要把执行任意工具脚本当成查询。调用前查看其顶层行为。

## 可直接交给 AI 的任务模板

```text
目标：在 <工程.doproj> 的 <场景> 中，让 <实体或系统> 在 <条件> 下产生 <结果>。
现状：<最短复现步骤、实际结果、第一条相关日志>。
范围：<允许修改的文件与外部操作>。保留 <既有交互、数据或兼容性>。
请先沿场景、组件和绑定确认现有入口，复用一个同类样例，再修改。
验收：<正向操作>、<无效或边界输入>、<停止再进入或保存重开>。
交付：列出改动位置、观察到的结果、尚未验证的部分和恢复方式。
```

交付时分开写“读取源码确认”“实际执行并观察”和“尚待确认”。如果接口或工作流有变化，同步更新对应参考页、示例与目录。
