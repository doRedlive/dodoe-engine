# 按症状定位问题

[文档中心](../README.md) · [AI 任务指南](../ai.md) · [命令参考](../reference/editor/ai-command-mcp.md)

先记录工程、场景、实体 UUID、编辑或运行状态、复现步骤和第一条异常。一次只换一个条件，修复后再走一次停止、重进或重开路径。

## 常见症状

| 看到的现象 | 先做一个区分 | 接下来查 |
|---|---|---|
| 工程打开后场景为空 | 对照 `StartSceneName`、磁盘上的文件名和场景内 `m_name` | [工程路径](project.md) · `loadScene: failed to load` 附近日志 |
| Play 没有脚本输出 | 确认当前场景挂载了目标脚本，`enabled` 为真，路径未重复写 Assets | [Probe 最小行为](first-scene.md) · [三种语言入口](../reference/scripting/README.md) |
| 脚本只有第一帧报错 | 搜索第一条异常和具体回调，检查行为返回值或类名 | [Python 回调失败](../reference/scripting/python-scripting.md) · [Lua 行为](../reference/scripting/lua-scripting.md) |
| 输入没反应或重复响应 | 先点视口，再查 Map 是否入栈、全名、消费顺序、停止时是否清理 | [输入上下文](../reference/modules/ui-input-window.md) · [按键示例](counter.md) |
| 玩家进度没保存 | 记录读写状态码、槽名和工程文件路径，保留损坏的主档及备份 | [存档格式与恢复](../reference/scripting/lua-scripting.md#游戏存档) |
| Play 结束修改消失 | 确认希望修改的是关卡初值、临时运行状态还是玩家数据 | [快照恢复](../reference/modules/world.md) · [文档模型](../reference/editor/editor.md) |
| 找到实体却没看到画面 | 检查父级激活、相机、视野、引擎模式、资源引用和 Sprite 或 Mesh 提交 | [资源链路](../reference/rendering/resources.md) · [引擎开发](engine.md) |
| 角色移动后被拉回 | 查动画、物理和脚本是否在同一帧写入同一 Transform | [物理与时间](../reference/modules/simulation.md) |
| 鼠标点不到按钮或地图偏移 | 区分窗口逻辑坐标、嵌入视口原点和物理像素。缩放前后在中心和四角测试 | [正交相机](../reference/scripting/lua-scripting.md#正交相机坐标) · [Tilemap](../reference/rendering/tilemap.md) |
| 编辑器命令成功，结果没变 | 读回目标模型。区分磁盘、文档与运行中实体，再确认参数类型 | [编辑器三份状态](../reference/editor/editor.md) |
| 音源或粒子只触发一次 | 区分自动播放标记、播放状态、资源就绪、循环与一次性发射 | [音频与粒子](../reference/modules/effects.md) |

## 视口卡顿怎么缩小范围

下面的查询名用于定位 [内置处理器](../../engine/src/editor/core/commands/builtin_commands.cpp)。有可用命令入口时可直接查询。当前内置 MCP 服务未启用，可从 [视口帧耗时](../reference/rendering/threading.md) 和 [RuntimeBackend](../../engine/src/editor/backend/RuntimeBackend.cpp) 的 `queryFrameStats` 等方法开始。

1. 固定同一场景、相机、窗口大小和操作。先观察静止帧，再观察复现帧。记录 `query.render.settings` 和 `query.perf.frame_stats`。
2. 只在拖动或缩放时出现，跟 [Qt 到 GPU 的帧流程](../reference/rendering/frame-flow.md) 检查事件、尺寸提交和等待位置。主线程等待的时间可能来自更早提交的帧。
3. 持续出现时用 `query.perf.passes` 查 pass 是否出现、被裁剪及 CPU 时间。GPU 时间为 0 也可能是计时不可用。结合 [三帧同步示例](../reference/rendering/threading.md) 分开解释 CPU 和 GPU。
4. 比较调整前后相同的操作。记录耗时、画面是否一致和是否出现新日志。主动推进帧的命令会改变运行状态，需要在可重复的环境使用。

## 选择回归用例

以下是已有测试源码，可用来查预期边界。阅读用例和实际运行用例应分别记录。

| 变更 | 参考用例 | 再做一次场景级检查 |
|---|---|---|
| 应用配置 | [test_app_config](../../tests/integration/test_app_config.cpp) | 核对实际工程窗口和模式 |
| 对象与存档 | [test_object](../../tests/unit/core/test_object.cpp) · [test_save_store](../../tests/unit/core/test_save_store.cpp) | 重开工程，核对子资源和演示槽 |
| UI 和坐标 | [输入路由](../../tests/unit/ui/test_ui_input_router.cpp) · [相机](../../tests/unit/core/test_camera_2d.cpp) · [图块](../../tests/unit/editor/test_tile_coord.cpp) | 改变视口比例后再点击 |
| 渲染 | [帧同步](../../tests/unit/render/test_frame_sync.cpp) · [RenderGraph](../../tests/unit/render/test_render_graph.cpp) · [纹理](../../tests/unit/render/test_texture_pipeline.cpp) | 空场景与复杂场景各对照一次 |
| 编辑器 | [命令](../../tests/unit/editor/test_console.cpp) · [MCP](../../tests/unit/editor/test_mcp_protocol.cpp) · [资产编辑器](../../tests/unit/editor/test_asset_editor_registry.cpp) | 撤销、重做、保存重开 |

复现报告按“环境与目标 → 操作 → 预期和实际 → 第一条相关证据 → 已排除的原因 → 修复后的同条件结果”组织。没有观察到的结果写明待确认。
