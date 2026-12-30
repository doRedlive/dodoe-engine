# Dodoe 模块参考

[文档中心](../README.md) · [从场景到脚本](../guides/first-scene.md) · [AI 任务指引](../ai.md)

按数据经过的顺序查找。每个模块的标题都能进入完整目录。

| 模块 | 常用入口 | 对照实现 |
|---|---|---|
| [核心](core/README.md) | [启动与上下文](core/core.md) · [配置](core/configuration.md) · [内存](core/memory.md) · [资源导入](core/resource.md) · [对象身份](core/object-reference.md) | [runtime/core](../../engine/src/runtime/core) · [resource](../../engine/src/runtime/resource) |
| [运行时](modules/README.md) | [World 与组件](modules/world.md) · [Prefab](modules/prefab.md) · [模拟](modules/simulation.md) · [界面与输入](modules/ui-input-window.md) · [音频与粒子](modules/effects.md) | [runtime/function](../../engine/src/runtime/function) |
| [脚本](scripting/README.md) | [Lua](scripting/lua-scripting.md) · [Python](scripting/python-scripting.md) · [C#](scripting/csharp-scripting.md) · [对象代理](scripting/object-proxy.md) · [宿主](scripting/scripting.md) | [原生绑定](../../engine/src/runtime/function/script) · [GreenCake](../../engine/src/scriptcore/Source) |
| [渲染](rendering/README.md) | [Graphics](rendering/graphics.md) · [Render](rendering/render.md) · [2D 提交](render-2d-submission.md) · [尺寸约定](rendering/size-and-units.md) · [一帧流程](rendering/frame-flow.md) · [主线程、渲染线程与 GPU](rendering/threading.md) | [graphics](../../engine/src/runtime/function/graphics) · [render](../../engine/src/runtime/function/render) |
| [编辑器](editor/README.md) | [工作区交互](editor/workspace-interactions.md) · [Qt 架构](editor/cakery-qt-architecture.md) · [AI 命令](editor/ai-command-mcp.md) | [editor](../../engine/src/editor) |

## 跨模块追踪

- **按键改变画面**　[输入上下文](modules/ui-input-window.md) → [Lua 行为](scripting/lua-scripting.md) → [World 更新](modules/world.md) → [渲染队列](rendering/resources.md) → [管线](rendering/render-pipeline.md)。
- **图片变成精灵**　[资源路径](../guides/project.md) → [导入与加载](core/resource.md) → [PPtr](core/object-reference.md) → [Sprite 提交](render-2d-submission.md)。
- **查一个接口能否调用**　先读对应语言页，再核实绑定与项目样例。区分 [开发方案](../plan/README.md)、[对象系统评估](core/object-system-design.md) 和 [编辑器目标架构](editor/mvc-architecture.md) 中的建议。
