# 设计方案与历史记录

[文档中心](../README.md) · [当前模块参考](../reference/README.md)

这里保留设计背景、阶段性评估和候选接口。每条记录只代表写作时的判断。开始开发前，先从右栏进入参考页，再核对当前源码与样例。旧文中的历史文件名可能只保留为文本。

## 工程与运行时

| 方案或记录 | 对照当前实现 |
|---|---|
| [对象与资产桥接](object.md) · [GC 形态](dodoe-gc-plan.md) | [对象身份](../reference/core/object-reference.md) · [内存](../reference/core/memory.md) |
| [ECS 查询](ecs.md) · [组件重构](dodoe-ecs-refactor.md) | [World](../reference/modules/world.md) · [C#](../reference/scripting/csharp-scripting.md) |
| [组件与系统优化](dodoe-component-opt.md) · [并行化第二阶段](dodoe-opt-phase2.md) | [扩展系统](../guides/engine.md) · [线程同步](../reference/rendering/threading.md) |
| [脚本状态评估](dodoe-script-status.md) | [脚本参考](../reference/scripting/README.md) |
| [Prefab 系统](dodoe-prefab-system.md) · [粒子系统](dodoe-particle-system.md) | [模板和实例](../reference/modules/prefab.md) · [粒子播放](../reference/modules/effects.md) |
| [网络模块](dodoe-network-module.md) | [核心](../reference/core/core.md) · [World](../reference/modules/world.md)。网络接口需逐项核实 |
| [AI 世界与 NPC 学习](dodoe-ai-agent-world.md) | [World](../reference/modules/world.md) · [C#](../reference/scripting/csharp-scripting.md) · [模拟](../reference/modules/simulation.md)。未实现，候选设计 |

## 渲染与 UI

| 方案或记录 | 对照当前实现 |
|---|---|
| [SRP C# API](srp-csharp-api-design.md) | [渲染管线](../reference/rendering/render-pipeline.md) · [脚本](../reference/scripting/scripting.md) |
| [ImGui 多视口](imgui-multi-viewport-support.md) | [UI、输入与窗口](../reference/modules/ui-input-window.md) |
| [Runtime UI 框架](runtime-ui-framework.md) · [UI 渲染与字体](runtime-ui-render-fix-and-text.md) | [2D 提交](../reference/render-2d-submission.md) · [Lua 控件](../reference/scripting/lua-scripting.md) |
| [统一尺寸系统](dodoe-size-system.md) | [尺寸与坐标约定](../reference/rendering/size-and-units.md) · [地图](../reference/rendering/tilemap.md) · [组件字段](../reference/modules/components.md) |

## 编辑器

| 方案或记录 | 对照当前实现 |
|---|---|
| [早期差距分析](cakery-modify.md) · [后续完善](cakery-editor-followups.md) · [P1 后续项](cakery-p1-followups-2026-12-25.md) | [编辑器模块](../reference/editor/editor.md) |
| [交互体验评估](cakery-unity-editor-alignment.md) · [工作区与标签页](cakery-workspace-tab-system.md) | [工作区交互](../reference/editor/workspace-interactions.md) · [Qt](../reference/editor/cakery-qt-architecture.md) |
| [反射类型体系](dodoe-editor-type-system.md) | [核心反射](../reference/core/core.md) · [组件扩展](../guides/engine.md) |
| [脚本工作区调研](script-panel-workspace-research.md) | [脚本参考](../reference/scripting/README.md) · [编辑器](../reference/editor/editor.md) |
