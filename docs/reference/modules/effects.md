# 音源与粒子效果

[运行时目录](README.md) · [资源加载](../core/resource.md) · [World 调度](world.md)

两类效果都由实体的组件引用资产，系统读取组件来控制播放。排障时分别核对资产能否解析、播放状态是否变化和最终输出。

## 放置一个音源

1. 导入一个短音效，例如 WAV，先确认资产库能找到它。创建一个带 Transform 的实体，添加 [AudioSourceComponent](../../../engine/src/runtime/function/world/components/audio_source_component.h)，将 `clip` 指向已导入的 AudioClip。
2. 第一轮用 `volume = 1`、`pitch = 1`、`loop = false`、`play_on_awake = true`、`spatial_blend = 0`。保持实体和父节点激活。进入运行状态，观察能否播放一次并结束。
3. 需要空间定位时，在相机或玩家上放一个激活的 `AudioListenerComponent`，将音源 `spatial_blend` 调到大于 0。移动音源，核对双方世界位置。系统使用遍历到的第一个激活监听器。

原生组件控制示例，假定 `source` 是已取得并绑定 clip 的 `AudioSourceComponent&`。

```cpp
source.setVolume(0.5f);
source.setLoop(true);
source.play();
```

后续可调用 `pause()`、`unPause()` 和 `stop()`。[AudioPlayRunSystem](../../../engine/src/runtime/function/world/systems/audio_play_run_sys.cpp) 按实体 UUID 维护音源。当资源仍在加载时会等待后续更新。播放命令通过 `dirty` 同步，所以只读组件的 `isPlaying()` 不能证明设备已经输出声音。

**重新激活却没重新播放**时，检查 `m_awake_played`。移除不活跃的底层音源与清除自动播放记录是两件事。需要明确重播时调用播放接口。继续追踪 [AudioSystem](../../../engine/src/runtime/function/audio/audio_system.cpp) 与 [后端](../../../engine/src/runtime/function/audio/audio_backend_miniaudio.cpp)。

## 读懂一份粒子资产

以 [FlowerRain.dopfx](../../../tests/Projects/Showcase/Assets/Effects/FlowerRain.dopfx) 的首个发射器 `Falling Blossoms` 为例。它引用具体 Mesh，跨工程复制时要重新确认引用。

| 参数 | 示例值 | 可观察的变化 |
|---|---|---|
| `bursts` | 第 0 秒发射 180 个，概率 1 | 影响刚开始的一批 |
| `emission_rate` | 28 | 影响持续补充速度 |
| `max_particles` | 240 | 限制存活池的容量 |
| `lifetime` | 6 至 8 | 决定每个粒子的存活时间 |
| `duration` / `looping` | 8 / true | 决定周期和循环 |

在 Showcase 的测试场景给实体添加 [ParticleEmitterComponent](../../../engine/src/runtime/function/world/components/particle_emitter_component.h)，`effect` 指向这份资产，启用 `play_on_awake`，`time_scale` 设为 1，`backend` 用 `Auto`。先确认相机覆盖发射区域。在副本中把持续发射率设成 0，初始 burst 应仍可见。观察时记得区分首次发射与下一轮循环。

## 从状态判断故障

[ParticleRunSystem](../../../engine/src/runtime/function/world/systems/particle_run_sys.cpp) 的 `play` 返回句柄，命令进入队列。通过 `state(handle)` 和 `stats(handle)` 区分下面几种情况。

- **Pending**。检查请求是否已消费和资源是否就绪。有效引用可能仍在等待加载。
- **Failed**。检查实体、effect、句柄和后端策略。当前 `ForceGPU` 会明确报错并拒绝初始化。
- **Playing 但不可见**。先检查发射数量、寿命、缩放、实体激活和视野。Mesh 走 `submitMeshEmitter`，Sprite、Billboard、Trail 走 `submitSpriteEmitter`。
- **动态参数无效**。`setParameter` 目前接受浮点型 `time_scale` 和 `emission_rate`。要一次发射一批用 `emitBurst`。暂停、继续与重新开始分别查 `pause`、`resume`、`restart`。

效果编辑器的字段往返可对照 [ViewModel 测试](../../../tests/unit/editor/test_particle_effect_view_model.cpp)。更多设计目标见 [粒子方案](../../plan/dodoe-particle-system.md)。
