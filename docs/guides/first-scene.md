# 从第一个场景到第一段脚本

[文档中心](../README.md) / 入门　·　下一步 [按键、HUD 与存档](counter.md)

目标是看懂一个已有交互，再给自己的实体加一段可观察的行为。需要能打开 Cakery，且当前运行环境已启用 Lua。只想读代码时，可以从下方链接跟到每一步。

## 1. 用 H 键追踪一个功能

1. 在项目管理器导入并打开 [Showcase.doproj](../../tests/Projects/Showcase/Showcase.doproj)。确认当前场景为 [VoxelWorld.doscn](../../tests/Projects/Showcase/Assets/Scenes/VoxelWorld.doscn)。如果恢复了上次的场景，从项目资源中打开 `Scenes/VoxelWorld.doscn`。
2. 进入 Play，点一下游戏视口。按 H，观察帮助文字收起，再按一次应恢复。按 N，观察时间名称及日志里的 `[VoxelWorld] time=`。
3. 停止 Play。在场景文件中搜索 `Scripts/VoxelWorld/Hud.lua`，找出持有 `LuaScriptComponent` 的实体。用同样的方法找输入脚本。

| 要追踪的问题 | 打开文件 | 搜索内容 |
|---|---|---|
| H 对应哪个动作？ | [InputManager.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/InputManager.lua) | `"Help"`、`keys.H` 和 `pushInputContext` |
| 动作全名是什么？ | [config.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/config.lua) | `input_map` 的值是 `VoxelWorld`，所以全名是 `VoxelWorld/Help` |
| 为什么按住不会每帧切换？ | [Hud.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/Hud.lua) | `wasActionPressed` 只在按下那一帧翻转 `help_visible` |
| 文字是什么时候变的？ | 同一个 Hud.lua | `refresh_timer` 清零，`refreshHud` 根据开关拼接帮助行 |

试着只改提示文案时，改 `refreshHud` 的文字即可。要改实际按键，还要改输入绑定并同步提示。示例工程可保持原样，接下来用自己的工程练习。

## 2. 创建一个可观察的行为

在项目管理器新建工程。默认会写出 `Assets/Scenes/Main.doscn`。打开 Main，在层级中创建一个空实体，命名为 `Probe`。在项目的 `Assets/Scripts` 下新建 `Probe.lua`，写入以下完整内容。

```lua
local Probe = dodoe.ScriptBehaviour:extend()

function Probe:onStart()
    self.elapsed = 0
    self.reported = false
    dodoe.logInfo("[Probe] start " .. self.gameObject:getName())
end

function Probe:onUpdate(dt)
    if self.reported then return end
    self.elapsed = self.elapsed + dt
    if self.elapsed >= 1 then
        self.reported = true
        dodoe.logInfo("[Probe] one second")
    end
end

function Probe:onFinalize()
    dodoe.logInfo("[Probe] stop")
end

return Probe
```

选择 Probe，给它添加 `LuaScriptComponent`，在 Inspector 的 `script` 字段选择 Lua 脚本资产 `Scripts/Probe.lua`，保持 `enabled` 为真。在编辑状态保存场景。脚本文件在 Assets 里，组件通过 `PPtr<LuaScript>` 引用该资产。

## 3. 对照结果

| 操作 | 预期 |
|---|---|
| Play | 日志出现 `[Probe] start Probe` |
| 运行超过一秒 | `[Probe] one second` 只出现一次 |
| 停止再 Play | 停止时出现 `[Probe] stop`，下次从零重新计时 |
| 停止、禁用脚本组件、再 Play | 该实体不再输出上述日志 |

空实体没有外观，第一步以日志为准。`main.lua` 是独立入口，本练习无需添加。看到找不到主脚本的提示时，继续检查有没有 Probe 自己的输出。

需要排查时依次确认 [启动场景和路径](project.md)、[行为类返回值](../reference/scripting/lua-scripting.md) 和 [首条异常](debugging.md)。要让 AI 接着做，可以提供 `工程文件 + 场景 + 实体 UUID + 当前预期`，见 [任务模板](../ai.md)。
