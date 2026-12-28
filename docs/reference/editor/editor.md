# Cakery 编辑器

[编辑器目录](README.md) · [工作区交互](workspace-interactions.md) · [命令与 MCP](ai-command-mcp.md)

## 先分清三份状态

| 状态 | 谁管理 | 怎么看 |
|---|---|---|
| 磁盘场景 | [EditorDocumentSerializer](../../../engine/src/editor/core/document/EditorDocumentSerializer.cpp) | 打开对应 `.doscn`，检查保存结果 |
| 正在编辑的文档 | [EditorDocumentModel](../../../engine/src/editor/core/document/EditorDocumentModel.cpp) | 用 `query.entities` 看实体，用 `query.components <uuid>` 列原生组件 |
| 当前运行场景 | [RuntimeBackend](../../../engine/src/editor/backend/RuntimeBackend.h) 连接运行时 World | 观察 Play 下的视口、运行态 Inspector 和脚本日志 |

例如，脚本在 Play 时新建了一个敌人，编辑文档里的实体清单未必包含它。反过来，编辑器文档已改变也不意味着文件已保存。按同一 UUID、同一时间点核对，避免用三份状态中的一份推断另外两份。

## 从入口追一次操作

1. [main.cpp](../../../engine/src/editor/main.cpp) 和 [app](../../../engine/src/editor/app) 进入应用与工程选择。[ui/shell](../../../engine/src/editor/ui/shell) 组织窗口，[ui/panels](../../../engine/src/editor/ui/panels) 提供层级、检查器等交互。
2. [EditorSession](../../../engine/src/editor/core/EditorSession.cpp) 管理项目、当前文档、选择、历史、命令和后端。`openProject` 取得 `startScenePath`，`openDocument` 处理文档。就绪问题可查看 `state()`、`capabilities()` 和 `diagnostic()`。
3. [application](../../../engine/src/editor/core/application) 下的 controller、`EditorCommandBus` 和 `DomainEventBus` 组织操作与通知。跨层命令和数据结构见 [bridge](../../../engine/src/editor/core/bridge)。可撤销操作查 [commands](../../../engine/src/editor/core/commands) 和 [EditHistory](../../../engine/src/editor/core/history/EditHistory.cpp)。
4. `EditorSession` 构造时创建 `RuntimeBackend`。视口挂接从 `attachSceneSurface` 开始，尺寸变化查 `submitViewportMetrics`，帧推进查 `tick` 和 `tickAtSafePoint`。点选追 [RuntimeBackendPicking](../../../engine/src/editor/backend/RuntimeBackendPicking.cpp)，场景同步追 [RuntimeBackendScene](../../../engine/src/editor/backend/RuntimeBackendScene.cpp)。

## 改动应该放在哪里

- 面板只需要调整展示时，先找 [presentation](../../../engine/src/editor/presentation) 与对应控件。处理资源、字段和 Prefab 时查 [services](../../../engine/src/editor/services)。
- 要改变文档，复用 Session 中已有的编辑动作，并检查撤销、重做、保存及重开。要让 Console 和 AI 也能做同一件事，查 [新增命令步骤](../../guides/engine.md)。
- 需要改选取或操作柄时，区分 [scene](../../../engine/src/editor/scene) 的交互状态、后端结果、文档回写与历史记录。卡顿问题从 [帧流程](../rendering/frame-flow.md) 开始。
