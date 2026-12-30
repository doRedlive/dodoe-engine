# 在 Cakery 里，主线程什么时候需要等渲染线程？

当你拖动场景里的相机，Qt 主线程处理鼠标输入、更新相机，再把这一刻的视口和矩阵交给渲染线程。**只要队列有空位，提交之后主线程就能继续处理鼠标和面板事件。** 渲染线程可以同时准备上一帧，GPU 还可能在画更早的一帧。

最容易混淆的地方是“这一帧结束了”。沿着同一帧看，有三个不同的完成时刻。

| 时刻 | 此时可以做什么 | 此时还不能推断什么 |
|---|---|---|
| 主线程成功提交帧包 | 回到 Qt 事件循环，继续接收输入 | 渲染线程已经读完数据 |
| 渲染线程执行完帧任务 | 释放一个 CPU 队列名额，可以再接一帧 | GPU 已经用完这帧的缓冲区 |
| GPU 到达完成标记 | 回收标记覆盖的资源，复用对应帧槽 | 显示器已把这一帧扫描到屏幕上 |

## 1. 跟着三帧看队列

假设渲染突然变慢。下表用 A、B、C 表示连续三帧，时间仅作示意。Qt 定时器通常每 16 ms 请求一次更新。

| 时间 | Qt 主线程 | 渲染线程 | 已提交且 CPU 渲染任务未结束 |
|---|---|---|---|
| 0–4 ms | 处理输入，准备 A 并提交 | 取走 A | 1 |
| 16–20 ms | 准备 B 并提交，继续处理 Qt 事件 | 仍在处理 A | 2 |
| 32 ms | 发现已满，暂缓 C，直接返回 Qt | 仍在处理 A，B 在排队 | 2 |
| 38 ms | 可以响应点击和拖动 | A 结束，开始处理 B | 1 |
| 48 ms | 使用最新输入准备 C | 处理 B | 提交 C 后为 2 |

**为什么 A 已经出队，仍然占一个名额？** `m_in_flight_frames` 统计排队中和执行中的任务。渲染线程从队列取走 A 时只移除队列元素，直到 A 的任务返回才减一。这样可以限制主线程领先的距离，避免画面越来越落后于输入。

暂缓的代价是场景更新也推迟一次，下一次更新的真实时间间隔可能变长。表中 C 会带上 `deferred_ticks = 1`。这次暂缓期间，用户可以继续操作 Qt 控件，但视口仍显示之前的画面。

`canSubmitFrame()` 只检查容量，不预订位置。当前只有主线程提交帧，普通编辑器更新在 `stepFrame()` 之前检查。将来若增加第二个生产者，必须把检查和占位合成一个操作。底层 `submitFrame()` 仍保留阻塞保护，独立运行和同步基准路径可以使用它。

## 2. 一帧中的数据由谁持有

```mermaid
sequenceDiagram
    participant M as Qt 主线程
    participant W as ECS 工作线程
    participant R as 渲染线程
    participant G as GPU
    M->>R: 检查 CPU 队列容量
    alt 队列已满
        M->>M: 返回 Qt，保留待处理命令
    else 有空位
        M->>W: 派发同一层互不冲突的系统
        W-->>M: 本层全部完成
        M->>M: 应用世界命令，生成帧快照
        M->>R: 按顺序提交帧包 N
        par 主线程继续运行
            M->>M: 处理输入和下一次更新
        and 渲染线程处理 N
            R->>G: 复用帧槽前检查上次完成标记
            G-->>R: 该槽可以安全复用
            R->>G: 提交命令，插入新的完成标记
            R-->>M: 帧任务返回，释放 CPU 队列名额
        end
    end
```

图里的容量检查是主线程短暂加锁读取共享计数，渲染线程无须专门回复。帧槽首次使用时也无须等 GPU。

- **主线程**持有可编辑世界、Qt 控件、相机和实时视口。窗口连续缩放时，后来的尺寸覆盖尚未应用的尺寸。
- **工作线程**按系统声明的组件读写关系并行更新。单个节点直接执行，多节点层用 `WaitGroup` 汇合。下一层可能读取上层结果，因此仍要等整层完成。条件变量让等待线程可以休眠，等待期间 Qt 依然无法分派事件。
- **帧包**保存视口几何、TAA 采样相位、相机矩阵、拾取请求和只读的 Gizmo 绘制数据。`RenderCommandRecorder::collectInto` 在锁内移交资源和场景命令。若此后直接丢弃帧包，可能丢失创建资源或删除实体的命令，这就是入口要提前判断容量的原因。
- **渲染线程**按提交顺序消费帧包，维护渲染场景、构建视图和渲染图，并提交图形命令。部分绘制命令可以由渲染工作线程并行录制，完成后再合并。
- **跨线程返回值**也要同步。拾取结果通过互斥锁整体交接，主线程只接受当前请求序号。快速点击两个物体时，旧结果不会覆盖新选择。帧统计使用独立的历史快照，读者不会持有正在被覆盖的记录。

## 3. 两个上限和三种等待

| 等待位置 | 谁等谁 | 等待解除的条件 |
|---|---|---|
| `World::waitForSystems` | 主线程等 ECS 工作线程 | 本层所有任务已调用 `done()` |
| `RenderThread::submitFrame` | 提交方等渲染线程 | CPU 在途任务少于 **2** 个。普通编辑器帧会先检查，满时退出本次更新 |
| `RenderFrameScheduler::beginFrame` | 渲染线程等 GPU | 轮到的 **3** 个帧槽之一已完成上次使用 |

两个数字分别限制 CPU 帧任务和 GPU 资源复用。假设 A、B、C 用了槽 0、1、2，D 需要再次使用槽 0。即使渲染线程早就处理完 A，GPU 仍可能在读取它的上传数据。D 必须先检查 A 的 `completion_query`，再重置槽 0 的命令列表、暂存区和临时资源。

**这也解释了 GPU 慢为什么会影响主线程。** 渲染线程等槽位或等交换链时，CPU 名额不会归还。队列逐渐填满，编辑器开始暂缓更新。增大队列可以增加缓冲余量，也会增大输入到画面的延迟。

### 缩放、销毁与内存生命周期

- 销毁视图目标时，`waitForRenderIdle()` 等 CPU 渲染任务清空。交换链尺寸变化时，`prepareRenderTargets()` 还会等待设备空闲，再回收帧槽和重建交换链。两者用途不同。
- OpenGL 双线程模式在启动时由主线程释放上下文，渲染线程首次使用时获取，退出时归还。单线程模式由调用方直接执行渲染。
- 工作线程进入时调用 `Memory::InitThread()`，退出时调用 `ShutdownThread()`。`Memory::ResetFrame()` 重置当前线程的帧内存并推进全局 epoch，其他线程检查 epoch 后自行重置。跨线程、跨帧数据要拥有足够长的生命周期，不能把帧内存里的临时指针交给下一帧。
- GPU 资源释放要看完成标记。仅凭 CPU 队列清空就释放仍参与 GPU 工作的缓冲区，会破坏资源生命周期。

## 4. 在自己的场景里定位卡顿

先检查项目 `ProjectSettings/ProjectSettings.json` 中 `Rendering.enable_single_thread`。`false` 表示启用独立渲染线程，`true` 表示在调用线程直接执行。该开关在渲染系统启动时读取。用当次日志里的 `Dual-thread rendering initialized.` 或 `Single-thread rendering initialized.` 确认。`Started 16 worker threads.` 只说明任务池已启动。

在编辑模式下，**轻点场景视口右键 → 帧耗时（Frame Timings）**。右下角会显示“独立渲染线程”或“单线程渲染”，并每 250 ms 读取最近一条完成的记录。若提示暂无数据，先确认渲染已开始。该显示开关只影响当前视口。

编辑器始终记录帧耗时。绘制次数等详细计数单独控制，若查询结果中 `draw_counters_available` 为 `false`，绘制次数的零值只代表未采集。

| 显示项 | 统计字段 | 起止范围和解读 |
|---|---|---|
| Main | `game_ms` | `Application::stepFrame` 开始到帧包收集完成，含 ECS 等待。委托给 Qt 的其他事件、帧前资源收尾和草稿复制不在其中 |
| ECS wait | `ecs_wait_ms` | 主线程汇合并行系统时累计等待，属于 Main 的一部分 |
| Queue | `queue_ms` | 帧包收集完成到进入 `renderFrame`，含提交和排队。主线程通常可同时工作 |
| Deferred | `deferred_ticks` | 这一帧提交前因无空位而暂缓的次数，单位为次 |
| Render | `render_ms` | 从进入 `renderFrame` 到呈现和附加视口处理结束，含资源处理、交换链、GPU 槽位等待等 |
| GPU wait | `gpu_wait_ms` | 等待复用帧槽的 CPU 时间，属于 Render 的一部分。不会覆盖所有驱动等待 |
| GPU | `gpu_ms` | 最近一次可用的 GPU 计时查询，可能滞后或重复。初始值 0 不代表 GPU 空闲 |

**不要把这些毫秒数全部相加。** 假设 Main 为 6 ms，其中 ECS wait 为 2 ms，Render 为 19 ms，其中 GPU wait 为 7 ms。此时主线程本帧耗时是 6 ms。若 Deferred 经常大于零，应先检查渲染侧的 19 ms，尤其是槽位等待和 GPU 工作量。60 FPS 的参考帧间隔约为 16.67 ms。

| 观察到的现象 | 优先验证 |
|---|---|
| Main 高且 ECS wait 高 | 查 `World::waitForSystems` 前最后完成的系统，以及该层的依赖关系 |
| Main 高且 ECS wait 低 | 查脚本、资源请求、UI 更新、场景数据整理和帧包构造 |
| Render 高，GPU wait 低 | 看交换链获取、窗口缩放、资源上传、绘制命令录制和 Present |
| Queue 高且 Deferred 频繁增加 | 对比 Render 和 GPU，临时降低视口分辨率，观察等待是否随之下降 |
| 点击面板卡顿，但 Main 和 Render 都低 | 检查 Qt 事件、资源扫描结果应用、文档快照与布局保存。短尖峰可能落在两次面板刷新之间 |

编辑器注册了 `query.render.settings` 和 `query.perf.frame_stats`，调用前先确认 [命令入口与 MCP 状态](../editor/ai-command-mcp.md)。后者返回最多 256 帧的汇总及最近 32 帧明细。查看 `_max` 和 `_avg` 的差距，配合 `deferred_ticks` 总数找尖峰。`delta_ms` 来自应用的缩放时间，调整时间倍率后不要用它反推真实帧率。

## 5. 源码阅读顺序

1. [EditorWindow](../../../engine/src/editor/ui/shell/EditorWindow.cpp) 的 `startSafePointTimer` 和 [RuntimeBackend](../../../engine/src/editor/backend/RuntimeBackend.cpp) 的 `tickAtSafePoint` 决定是否开始更新。
2. [World](../../../engine/src/runtime/function/world/world.cpp) 的 `ExecuteSystemsParallel` 展示系统依赖和层间等待。
3. [RenderSystem](../../../engine/src/runtime/function/render/render_system.cpp) 的 `submitFrame` 负责收集数据。[RenderThread](../../../engine/src/runtime/core/thread/render_thread.cpp) 的 `submitFrame` 和 `loop` 负责交接和归还名额。
4. [RenderFrameScheduler](../../../engine/src/runtime/function/render/render_frame/render_frame_scheduler.cpp) 的 `beginFrame` 展示 GPU 帧槽复用。[每帧流程](frame-flow.md) 按调用顺序列出完整路径。
5. [帧同步测试](../../../tests/unit/render/test_frame_sync.cpp) 用可控制的任务暂停第一帧，验证第二帧仍可入队，第三次检查会发现队列已满。
