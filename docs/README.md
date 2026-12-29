# Dodoe 文档中心

第一次接触 Dodoe？先在 Cakery 里打开 [Showcase](../tests/Projects/Showcase/Showcase.doproj)，按 H 切换帮助。顺着这个操作就能找到场景、输入、脚本和 UI 的入口。

**[跟做第一个场景](guides/first-scene.md)**　·　**[查模块与 API](reference/README.md)**　·　**[让 AI 接手任务](ai.md)**

## 按目标阅读

| 我想做什么 | 从这里开始 | 完成时应该看到什么 |
|---|---|---|
| 打开示例或创建工程 | [从场景到脚本](guides/first-scene.md) → [工程和资源路径](guides/project.md) | 能定位启动场景及其脚本，Play 后有反馈 |
| 看懂 2D 与 3D 场景 | [Showcase 四个场景导读](guides/showcase.md) | 能调整镜头、检查精灵与网格，找到运行时生成物体的入口 |
| 写游戏逻辑 | [脚本选型](reference/scripting/README.md) → [Lua](reference/scripting/lua-scripting.md) / [Python](reference/scripting/python-scripting.md) / [C#](reference/scripting/csharp-scripting.md) | 能区分主脚本、实体行为与工具 |
| 做一个有记忆的计数器 | [按键、中文 HUD 和存档](guides/counter.md) | 单击加一，重新进入后能恢复 |
| 组织场景、复用物体 | [World 与组件](reference/modules/world.md) → [Prefab](reference/modules/prefab.md) | 多个实例可独立摆放，重开场景层级正确 |
| 做 2D、动画和物理 | [精灵提交](reference/render-2d-submission.md) · [地图](reference/rendering/tilemap.md) · [模拟](reference/modules/simulation.md) | 能区分输入、模拟和绘制问题 |
| 给场景加音效和特效 | [音源与粒子](reference/modules/effects.md) | 能控制播放，并定位资源或提交失败 |
| 安装或开发插件 | [Dodoe 插件开发](guides/plugins.md) | 管理项目插件，添加 C# 或 C++ 扩展 |
| 修改编辑器或渲染器 | [引擎扩展步骤](guides/engine.md) → [Cakery](reference/editor/README.md) / [渲染](reference/rendering/README.md) | 清楚数据从哪里来，改动如何验证 |
| 排查异常或卡顿 | [按症状定位](guides/debugging.md) → [编辑器里的主线程、渲染线程与 GPU 如何同步](reference/rendering/threading.md) | 有复现步骤、观测值和对照结果 |
| 让 AI 接手项目 | [AI 协作指南](ai.md) → [编辑器命令与 MCP 现状](reference/editor/ai-command-mcp.md) | 从场景列出脚本，明确可修改范围和验收方法 |

## 查组件字段

[按组件查字段、枚举和脚本属性](reference/modules/components.md) · [新增字段并同步四处接口](guides/field-schema.md) · [AI 可读的 JSON 目录](../engine/src/_generated/reflection/components.schema.json)

## 先记住四个概念

- **工程 Project** 决定去哪里找资源、先打开哪张场景。
- **场景 Scene** 存放实体及其父子关系。World 管理场景和运行状态。
- **实体 Entity** 用 UUID 标识。组件保存数据，系统按帧处理这些数据。脚本常通过 GameObject 操作实体。
- **资源 Asset** 可以被多个实体引用。场景里的一棵树能引用同一份精灵、材质或预制体。引用方式见 [对象身份](reference/core/object-reference.md)。

## 资料的用途

| 目录 | 适合回答的问题 |
|---|---|
| [模块参考](reference/README.md) | 有哪些接口、实现在哪、限制是什么？设计评估页单独标注 |
| [方案与历史记录](plan/README.md) | 为什么考虑这样改？其中的候选 API 需回到实现核实 |
| [项目讲解与面试](interview/README.md) · [OpenGL 学习笔记](comment/README.md) | 如何理解技术取舍或补基础知识？ |
| [文档维护](maintenance.md) | 新增功能后写在哪、如何检查链接和示例？ |

回到 [仓库首页](../README.md)。
