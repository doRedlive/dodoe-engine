# Dodoe 每帧流程

如果想先理解为什么主线程有时能继续工作、有时需要等，先读[主线程、渲染线程与 GPU 如何同步](threading.md)。本文按调用顺序给出代码入口。

## 1. 编辑器发起更新

```text
EditorWindow::startSafePointTimer
  → ShellViewModel::tick → RuntimeController::tick → EditorSession::tick
  → RuntimeBackend::tickAtSafePoint
      → RenderSystem::canStartEditorFrame
      → 窗口尺寸、脚本重载、资源扫描结果收尾
      → Application::stepFrame
          → 更新时钟和输入，更新编辑器相机与场景辅助图形
          → SystemContext::tickOneFrame
              → updateTick → World、资源请求、UI、音频
              → renderTick → 调试显示、图层、RenderSystem::submitFrame
      → 读取拾取结果，按序号匹配
```

常规编辑器定时器间隔为 16 ms。最小化窗口且处于编辑状态、没有异步基准任务时，间隔调整为 100 ms。恢复窗口后回到 16 ms。场景预览可能包含动画，窗口可见时保持正常刷新。

在异步渲染模式下，若已有两个 CPU 帧任务在途，本次更新直接返回。场景命令仍在记录器中，待处理的视口尺寸保留最新值。异步基准任务只把实际推进的更新计入进度。同步基准入口保留等待行为。

## 2. 生成帧包

[RenderSystem::submitFrame](../../../engine/src/runtime/function/render/render_system.cpp) 按以下顺序组织 `RenderFramePacket`。

1. 读取窗口尺寸、像素尺寸、时间和时间步长。
2. 在主线程调整视口，取出几何与 TAA 相位快照，并复制相机矩阵、背景色和编辑器显示标记。
3. 编辑器相机启用时，移交 Gizmo 顶点、索引和命令，复制拾取请求。按当前功能配置附上 ImGui 数据。
4. [RenderCommandRecorder](../../../engine/src/runtime/function/render/render_command_recorder.cpp) 在互斥锁内移出本批资源、场景和渲染路径命令。之后录入的命令进入下一批。
5. 记录主线程计时与暂缓次数，将帧包交给 [RenderThread](../../../engine/src/runtime/core/thread/render_thread.cpp)。单线程模式释放队列锁后直接调用任务，双线程模式按 FIFO 顺序执行任务。

## 3. 渲染线程执行

| 阶段 | 入口 | 主要工作 |
|---|---|---|
| 帧开始 | `renderFrame` | 进入图形作用域，回收完成的命令列表，重置当前线程帧内存和计数器，应用渲染路径 |
| 资源与场景 | `stageResourceCommand`、`applySceneCommand` | 处理纹理和缓冲区请求，应用实体、灯光、精灵与 UI 数据变化 |
| 交换链 | `prepareRenderTargets` | 像素尺寸变化时等待设备空闲、回收旧帧槽、清理缓存并重建交换链 |
| 上传 | `applyFrameCommands` | 准备资源命令，部分 2D 或 GUI 路径将上传推迟到后续提交阶段 |
| 取图和帧槽 | `acquireNextSwapchainImage`、`beginFrameSubmission` | 取得交换链图像，获取可复用的 CPU/GPU 帧资源 |
| 场景与视图 | `flushSceneUpdates`、`renderViews` | 更新 GPU 场景，按帧包里的视口和相机构造视图，运行渲染管线或基准渲染路径 |
| 命令提交 | `submitFrameCommands` | 准备绘制资源，读取已就绪的 GPU 计时，执行并提交图形命令 |
| 呈现 | `presentFrame` | 向图形队列设置完成标记，呈现交换链图像，清理垃圾 |
| CPU 帧结束 | `renderViewportOverlays`、`recordFrameTelemetry` | 处理附加视口并发布统计。任务返回后渲染线程归还一个队列名额 |

统计从进入 `renderFrame` 开始，覆盖取图、缩放与呈现。旧数据若只从取图之后开始计时，不能直接与新的 Render 数值比较。尺寸无效、资源尚未就绪或取图失败等提前返回路径不会产出完整帧样本。

## 4. 帧资源何时可复用

[RenderFrameScheduler](../../../engine/src/runtime/function/render/render_frame/render_frame_scheduler.cpp) 循环使用三个槽。交换链图像索引由图形后端返回，帧槽索引由调度器递增，二者独立。

每个槽持有命令列表、暂存分配器、瞬态资源池、帧号与 `completion_query`。复用槽位时，`beginFrame` 先检查上次使用的完成标记。若该槽尚在使用，就等 GPU 完成，重置标记并处理延迟释放。随后重置命令列表、临时资源和暂存区，返回本帧的 `FrameContext`。

渲染线程任务返回只释放 CPU 队列名额。槽内资源要保留到 GPU 完成。跨帧持久资源另行管理，不能依赖临时帧分配器。

## 5. 复查一次交互

在场景视口打开“帧耗时”，静置片刻后分别拖动相机、拖动面板边界和快速点击不同物体。每次只改变一个条件。

- 拖动相机时，观察 Main、Render 和 Deferred。若队列持续满，比较不同视口分辨率下的 GPU 耗时。
- 调整面板尺寸时，确认新画面比例正确。旧帧保留自己的视口快照，尺寸变化仍可能触发设备同步。
- 快速点击两个对象时，最新有效请求决定选择。拾取读回可能跨帧，旧请求占用暂存纹理时先完成旧读回，再处理新请求。
- 修改场景后停留超过 10 秒。草稿使用文档副本在后台序列化和写盘。未继续编辑时跳过同一版本。清理草稿或切换工程前等待未完成的写入，防止旧文件重新出现。
