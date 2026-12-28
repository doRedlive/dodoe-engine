# 脚本开发

[文档中心](../../README.md) · [第一次挂脚本](../../guides/first-scene.md) · [AI 任务指南](../../ai.md)

已有项目优先沿用当前场景的脚本语言。新项目可以从下面任一条路径开始。

| 目标 | 写法 | 项目实例 |
|---|---|---|
| 通过输入控制实体、制作界面 | [Lua 脚本参考](lua-scripting.md) · [完整计数器](../../guides/counter.md) | [VoxelWorld](../../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld) |
| 检查场景、处理数据、挂 Python 行为 | [Python 脚本参考](python-scripting.md) | [test.py](../../../tests/Projects/Showcase/Assets/Scripts/test.py) |
| 用类型化组件、行为或系统组织逻辑 | [C# 脚本参考](csharp-scripting.md) · [对象代理](object-proxy.md) | [Turntable](../../../tests/Projects/Showcase/Assets/Scripts/Turntable.cs) · [Survival](../../../tests/Projects/Showcase/Assets/Scripts/Survival) |
| 扩展语言接口 | [宿主与桥接](scripting.md) · [扩展步骤](../../guides/engine.md) | [原生脚本目录](../../../engine/src/runtime/function/script) |

## 同一个任务在三种语言里怎么写

| 概念 | Lua 行为 | Python 行为 | C# 行为 |
|---|---|---|---|
| 定义 | 返回 `dodoe.ScriptBehaviour:extend()` 派生的类表 | `class Behaviour(dodoe.ScriptBehaviour)` | 继承 `CakeBehaviour` |
| 当前实体入口 | `self.gameObject` | `self.entity` | `GameObject` 或 `Entity` |
| 取变换 | `self.gameObject:getTransform()` | `self.entity.getComponent(dodoe.components.TransformComponent)` | `Transform` |
| 启动 | `onStart()` | `onStart(self)` | `Start()` |
| 每帧 | `onUpdate(dt)` | `onUpdate(self, dt)` | `Update()`，读 `Time.DeltaTime` |
| 固定步 | `onFixedUpdate(dt)` | `onFixedUpdate(self, dt)` | `FixedUpdate()` |
| 清理 | `onFinalize()` | `onFinalize(self)` | 按需区分 `OnDisable()` 和 `OnDestroy()` |

Lua 行为方法用冒号定义，Python 显式接收 `self`。Lua 与 Python 的项目主脚本使用 `doStart` 等 `do*` 函数。不要把上表的行为方法直接放进主脚本。历史建模说明见 [脚本世界架构](../../dodoe-script-world-architecture.md)，具体签名和执行顺序以当前绑定为准。
