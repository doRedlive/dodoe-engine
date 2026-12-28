# Scripting

[脚本选型](README.md) · [Lua](lua-scripting.md) · [Python](python-scripting.md) · [C#](csharp-scripting.md)

## 一帧里谁调用脚本

1. [World::update](../../../engine/src/runtime/function/world/world.cpp) 在 Runtime 且有活动场景时调用一次 `ScriptSystem::onRuntimeUpdate`。它先进入托管运行时，再调用启用的扩展，包括主脚本。
2. 每个活动场景再进入 `World::onRuntimeUpdate`，串行遍历 gameplay systems。`LuaScriptRunSystem` 与 `PythonScriptRunSystem` 各自同步组件、启动新实例、更新已有实例。
3. World 应用命令缓冲，随后按任务图调度其他运行时系统。固定步另走 `World::notifyFixedUpdate`，帧数和物理步数可能不同。

定位“脚本没执行”时，先分辨主脚本和组件脚本，沿相应入口查看加载错误。入口文件存在只说明可被发现，行为仍需挂到正确场景中的实体。

## 目录

| 目录 | 关键类型 |
|---|---|
| `engine/src/runtime/function/script/` | `ScriptSystem`、`ScriptEngine`、`ScriptRuntime`、`ScriptGlue`、native host |
| `engine/src/runtime/function/script/python/` | `PythonScriptExtension`、Python bindings |
| `engine/src/scriptcore/Source/` | C# World、Scene、Entity、Behaviour、Render、UI、Input、Time API |
| `engine/src/scriptcore/Source/ScriptHub/` | unmanaged entrypoint、assembly、types、instance、field、snapshot、native calls |
| `engine/src/_generated/script/` | generated native calls、bindings、glue declarations |

## Runtime

`ScriptSystem` 创建 `ScriptEngine` 和 `ScriptRuntime`，初始化 `ScriptGlue`，加载 assembly classes，并通过 `ScriptExtension` 管理 Lua 与 Python 扩展的生命周期。关闭时先结束并释放扩展，再关闭 glue、runtime 和 engine。

`ScriptEngine` 负责应用程序集的构建、加载、卸载和 source fingerprint。`ScriptRuntime` 维护 managed type、实例、field data、lifecycle 调用、snapshot 与 restore。

## Tooling（Python）

`PythonScriptExtension` 管理 pybind11 内嵌解释器和项目 `Assets/Scripts/main.py`。编辑器已注册 `script.execute path=<file>` 的工具处理器。实体行为由 `PythonScriptRunSystem` 驱动，文件必须定义 `Behaviour`。三个入口的完整示例见 [Python 参考](python-scripting.md)。

Python 内嵌模块 `dodoe` 的常用 API 采用与 Lua 接近的 camelCase 形态，例如 `dodoe.logInfo`、`dodoe.getWorld()`、`world.getActiveScene()`、`scene.createEntity()`、`entity.getComponent(dodoe.components.TransformComponent)`、`dodoe.getInputManager()` 和 `dodoe.getResourceManager()`。既有专用工具接口仍保留，以支持物理、Tilemap 与 UI 等扩展能力。

## Native Bridge

`ScriptGlue` 注册 native component、World、Entity、Scene、Input、Time、Resource、Render、UI 等函数。`native_host` 定义 native host 与托管程序集调用边界。

`ScriptHub` 是 C# 的 unmanaged 调用入口。其 method dispatch 覆盖 type scan、instance create、start/update/finalize、field read/write、snapshot/restore、assembly load/unload、entity component 操作和 native registration。

## C# API

`Source/World/` 定义 World、Entity、System、command buffer、component store、scheduler 和 behaviour binder。`Source/GameObject/` 定义 Behaviour 与 GameObject facade。`Source/Scene/` 定义 Scene 与 SceneManager。`Source/Render/`、`UI/`、`Input/`、`Time/`、`Resource/` 提供对应 native subsystem 的托管接口。

## Reload

脚本重载顺序：

```text
build app assembly
snapshot fields
clear runtime state
unload assembly
load assembly
register glue
reload classes
restore fields
commit fingerprint
```

跨边界状态使用 UUID、ID、JSON 或托管数据；native 指针、RHI handle、RenderGraph 临时资源和 scene/entity 临时句柄不跨程序集重载保存。
