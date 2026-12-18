# 粒子系统完整设计方案

状态：设计基线，作为后续实现契约  
日期：2026-12-18  
范围：Dodoe Runtime、Asset/Importer、Render、Scene/ECS、Cakery 编辑器、测试

## 1. 目标与范围

实现可在编辑器中制作、预览、保存、复用，并在运行时稳定执行的完整粒子系统。交付范围包括：

- 多发射器特效资源、版本化序列化、依赖跟踪、导入和资源错误诊断。
- 场景发射器组件、播放控制 API、可复现随机数、CPU/GPU 模拟后端。
- 2D Sprite/图集/序列帧、3D Billboard/Mesh、Trail 渲染。
- 发射形状、生命周期曲线、运动、碰撞、事件、子发射器、LOD 和可见性处理。
- 编辑器模块配置、曲线/渐变编辑、视口预览、播放控制和性能统计。
- 覆盖序列化、模拟、后端、渲染、资源异常和性能边界的自动化测试。

粒子不是 ECS Entity：场景中每个特效实例是一个实体组件；粒子数据由紧凑运行时池管理。场景序列化组件与特效资源，不保存临时活粒子状态。

## 2. 总体模块与数据流

```text
ParticleEmitterComponent ──引用──> ParticleEffectAsset
          │                              │
          └── ParticleSystemService      └── ParticleModuleRegistry
                      │                              │
                      └──命令队列──> ParticleRunSystem / EffectCompiler
                                                │
                                    ParticleBackend (CPU / GPU)
                                                │
                                       ParticleRenderBatch
                                      /         |          \
                             Sprite批次    3D/Mesh Pass    Trail Pass
```

### 模块职责

| 模块 | 职责 |
|---|---|
| `ParticleEffectAsset` | 版本化保存多个发射器、模块、渲染器参数和资源引用；加载时编译/校验，追踪依赖 |
| `ParticleEmitterComponent` | 场景实体引用、自动播放、播放倍率、种子和后端覆盖；不持有粒子数组 |
| `ParticleSystemService` | 提供线程边界明确的播放/暂停/停止/爆发/参数覆盖 API；只入命令队列 |
| `ParticleRunSystem` | 消费命令，解析加载资源，建立/更新实例，运行模拟，处理事件，提交渲染批次 |
| `ParticleModuleRegistry` | 为各模块提供参数校验、版本迁移、编辑器 UI、CPU/GPU 编译和能力声明 |
| `ParticleBackend` | 执行固定步长模拟；CPU/GPU 都使用编译后的模块计划和统一生命周期语义 |
| `ParticleRenderSystem` | 将 CPU 粒子或 GPU 缓冲转换为各渲染器批次，排序、裁剪并提交给 RenderScene |
| Particle Editor | 编辑资源，提供预览/调试视图、曲线/渐变、视口 gizmo 和验证报告 |

## 3. 资源与序列化模型

### 3.1 ParticleEffect 资源

新增 `AssetType::ParticleEffect` 和 `.dopfx` 扩展名。`ParticleEffectAsset` 实现 `loadFromSource()`、`saveToSource()`、`unloadRuntime()`；通过 AssetManager 工厂、类型字符串映射、扩展名映射、ImporterRegistry、资源依赖扫描接入现有资产管线。

资产主体由强类型配置结构组成，字段通过 `REFLECTION_TYPE`、`STRUCT`、`META(Enable)` 声明，并复用引擎生成的 `Serializer`。资产类只负责文件读写、版本迁移和跨字段校验；这样 Inspector、序列化与运行时配置共用一份类型定义。模块参数采用可反射的强类型配置，不用散落的手写 JSON 字段读写。

序列化 JSON 由反射字段名生成，例如：

```json
{
  "version": 1,
  "emitters": [{
    "id": 1001,
    "name": "Main",
    "max_particles": 2048,
    "space": 1,
    "shape": 2,
    "renderer": 0,
    "emission_rate": 80.0,
    "lifetime": {"minimum": 0.5, "maximum": 1.5},
    "sprite": {"asset_id": 0, "sub_object_id": 0},
    "color_over_life": [],
    "size_over_life": []
  }]
}
```

粒子模块不是任意字符串 JSON 插件。第一版完整模块集合使用具名强类型字段、模块启用开关和曲线数组；模块注册表用于统一校验、CPU/GPU 能力声明和编辑器绘制，不再维护一套与反射字段重复的序列化 schema。资产版本迁移发生在 `Serializer::read` 之前，校验在读取后执行。

```cpp
STRUCT(ParticleEmitterDefinition, WhiteListFields)
{
    REFLECTION_BODY(ParticleEmitterDefinition)
    META(Enable) UInt32 max_particles{1024};
    META(Enable) ParticleFloatRange lifetime{1.0f, 1.0f};
    META(Enable) DynamicArray<ParticleBurst> bursts{};
    META(Enable) DynamicArray<ParticleColorKey> color_over_life{};
    META(Enable) Bool collision_enabled{false};
    META(Enable) ObjectID sprite{};
};
```

### 3.2 发射器组件

组件仅保存场景实例字段，按 `SpriteRendererComponent` 的反射和 `META(Enable)` 约定生成序列化：

```cpp
REFLECTION_TYPE(ParticleEmitterComponent)
STRUCT(ParticleEmitterComponent, WhiteListFields, ScriptBind)
{
    REFLECTION_BODY(ParticleEmitterComponent)

    META(Enable) PPtr<ParticleEffect> effect;
    META(Enable) Bool play_on_awake = true;
    META(Enable) Float time_scale = 1.0f;
    META(Enable) UInt32 seed = 0; // 0 表示按实体 UUID 派生稳定种子
    META(Enable) ParticleBackendPolicy backend = ParticleBackendPolicy::Auto;
    META(Enable) Bool simulate_when_hidden = true;
};
```

`PPtr<ParticleEffect>` 指向由 `ResourceManager` 加载的运行时 `Object`；`ParticleEffectAsset` 是文件资产，负责持久化强类型定义。运行时对象由资产创建，组件只序列化 `PPtr` 的 `ObjectID`，不直接存储 `AssetHandle`。

运行时状态、dirty 标记、播放句柄不得进入组件 JSON。新增组件必须同时加入 `ComponentDB::registerBuiltinComponents()` 和 `InspectorViewModel.cpp` 的 `ComponentTemplates()` 默认 JSON；反射声明本身不会自动完成这两处注册。

### 3.3 加载与编译

Asset 加载结束后进行：JSON 版本迁移 → 资源引用解析 → 参数校验 → 模块依赖/事件环检测 → CPU/GPU 执行计划编译 → 缓存报告。缺失纹理/材质保留可编辑状态并显示资源错误；不得在每帧同步阻塞加载。

## 4. 运行时 API 与生命周期

建议 API（命令通过线程安全队列在粒子系统更新阶段消费）：

```cpp
struct ParticleHandle { UUID value; };

struct ParticlePlayOptions
{
    Bool override_seed = false;
    UInt32 seed = 0;
    Float time_scale = 1.0f;
    ParticleBackendPolicy backend = ParticleBackendPolicy::Auto;
};

enum class ParticleStopMode { StopEmission, Clear };

class ParticleSystemService
{
public:
    ParticleHandle play(UUID emitter_entity, const ParticlePlayOptions& options = {});
    void pause(ParticleHandle handle);
    void resume(ParticleHandle handle);
    void stop(ParticleHandle handle, ParticleStopMode mode);
    void restart(ParticleHandle handle);
    void emitBurst(ParticleHandle handle, UInt32 count);
    void setParameter(ParticleHandle handle, StringView name, const ParticleValue& value);
    ParticlePlaybackState state(ParticleHandle handle) const;
    ParticleStats stats(ParticleHandle handle) const;
};
```

播放状态为 `Pending/Playing/Paused/Stopping/Finished/Failed`。`StopEmission` 停止新粒子并让存活粒子走完生命周期；`Clear` 立即清空并释放后端资源。实体/场景销毁时清理对应实例；资源热重载时按实例策略重编译并重启或保留旧计划直到安全切换。

固定模拟步长在 `ParticleRunSystem::update(Registry&, float dt)` 内用累加器实现：

```cpp
accumulator += clamped_dt;
while (accumulator >= fixed_step && steps < max_steps_per_frame)
{
    simulate(fixed_step, deterministic_rng);
    accumulator -= fixed_step;
}
```

这样不依赖当前 `System::fixedUpdate(float)` 缺少 `Registry` 的限制。超过最大子步数时采用明确定义的时间丢弃策略并记录统计，避免卡顿后无限追赶。随机数由实例 seed 派生出 emitter/particle 子流；同 seed、同 dt 序列的 CPU 模拟可复现。

运行时 SoA 粒子池至少保存位置、速度、年龄、寿命、颜色、尺寸、旋转、序列帧、随机状态和事件标记。池使用预分配容量、活跃区紧凑存储和 swap-remove；容量上限与超限策略（丢弃新粒子/回收最老粒子）由资源配置。

## 5. 模块能力清单

| 类别 | 模块 |
|---|---|
| 发射 | 持续速率、分段爆发、延迟、持续时间、循环、预热、速率曲线 |
| 形状 | 点、线、盒、圆/环、球/半球、圆锥、网格表面与体积采样 |
| 初始值 | 寿命、速度/方向、尺寸、旋转、颜色/透明度、帧索引；常量、区间和随机分布 |
| 生命周期 | 颜色/渐变、尺寸、透明度、旋转、速度/力、序列帧曲线 |
| 运动 | 重力、加速度、阻力、噪声/湍流、轨道、速度限制、局部力场 |
| 碰撞 | 平面/世界碰撞体，反弹/摩擦/滑动，碰撞事件；CPU/GPU 能力显式声明 |
| 事件 | 出生/死亡/碰撞触发子发射器或 burst；资产验证检测无限递归/循环 |
| 渲染 | Sprite/Atlas/序列帧、Billboard（相机/轴向/速度朝向）、Mesh、Trail/带状 |
| 生产能力 | 本地/世界空间、LOD/距离衰减、可见性休眠策略、阴影/深度/混合/软粒子参数 |

模块注册项需声明执行阶段、CPU/GPU 实现、参数 schema、资源依赖、预览 gizmo 和调试统计。GPU 的 `Auto` 策略仅在一个发射器所有启用模块都有 GPU 实现时选择 GPU，否则整发射器回退 CPU；`ForceGPU` 遇到不兼容模块必须报校验错误，不得静默删模块。CPU/GPU 浮点结果允许定义误差界，但发射数量、生命周期和事件语义必须一致。

## 6. 渲染数据与接入

模拟后端输出统一批次描述，不把模拟逻辑耦合到 Sprite：

```cpp
struct ParticleRenderBatchKey
{
    ParticleRendererKind renderer;
    UUID material;
    UUID texture;
    ParticleBlendMode blend;
    Int32 sorting_layer;
};

struct ParticleRenderBatch
{
    ParticleRenderBatchKey key;
    DynamicArray<ParticleRenderInstance> cpu_instances;
    ParticleGpuBufferHandle gpu_buffer;
    ParticleBounds bounds;
};
```

- **2D Sprite 粒子复用 `SpriteRenderObject`**：`SpriteInstance` 批次调用 `setBatchInstances()`、`setBatchAtlases()`、`setBounds()` 和 `RenderCommandQueue::AddSprite()`。此路径不再造一个功能重复的 Sprite RenderObject。
- **完整系统需要新增 `ParticleRenderObject`**：这是非 Sprite 与 GPU 路径的渲染提交对象，携带 renderer kind、CPU 实例或 GPU buffer、材质/渲染状态、bounds 与排序信息；RenderScene/RenderCommandQueue 根据其类型进入 Billboard、Mesh、Trail 或 GPU 粒子 Pass。
- GPU 模拟直接提交 GPU buffer/indirect draw 数据，不能把所有粒子读回 CPU 再造 SpriteInstance。
- 3D Billboard/Mesh、Trail 新增粒子专用 RenderScene 数据和 Render Pass，支持排序、裁剪、深度/混合、软粒子及选择性的阴影投射。
- 材质/纹理未加载时保留特效实例但不提交无效批次；资源完成加载后自动恢复。

仓库当前 Sprite 批次是渲染复用入口，不提供粒子 GPU 模拟、3D、Trail 或完整的粒子材质路径；这些属于需要新增的 Render 功能。

## 7. 编辑器工作流

粒子资产编辑器是交付范围，不以 Inspector 通用字段面板替代。必须支持：

- 资源创建、复制、重命名、保存、依赖查看和版本迁移错误提示。
- 多发射器新增/删除/重命名/排序；模块新增/移除/启停/排序与参数重置。
- 区间分布、渐变、曲线、多关键帧编辑；资源选择器、类型校验和字段范围提示。
- 独立预览视口和场景预览；播放/暂停/停止/清空/重播/单步/预热、seed 和时间倍率控制。
- 发射形状、方向、速度、影响区域、包围盒 gizmo；模块即时修改并刷新预览。
- GPU 不兼容、资源缺失、事件循环、容量为零、无效曲线等校验列表。
- 粒子数、发射/死亡数、丢弃数、批次数、CPU/GPU 模拟耗时和渲染耗时统计。
- 撤销/重做、保存后重载一致性；场景关闭或预览结束时销毁临时运行实例。

## 8. 当前代码接入清单

- `engine/src/runtime/function/world/systems/system.h`：沿用 `System::update(Registry&, float)`、`getAccess()`；新系统准确声明对 `IDComponent`、`TransformComponent`、`ParticleEmitterComponent` 的读写。
- `engine/src/runtime/function/world/world.cpp`：在 `World::setupSystems()` 注册 `ParticleRunSystem`，确保变换已更新并在渲染命令消费前执行。
- `engine/src/runtime/function/world/components/`：新增发射器组件；同步接入生成反射/序列化流程。
- `engine/src/runtime/core/meta/component_db.cpp`：在 `registerBuiltinComponents()` 注册组件 JSON 回调。
- `engine/src/editor/presentation/inspector/InspectorViewModel.cpp`：新增默认组件模板；另建粒子资源专用编辑器视图/模型及预览控制。
- `engine/src/runtime/resource/asset/asset.h`、`asset_manager.h/.cpp`、`asset/types/`、ImporterRegistry：新增 ParticleEffect 资源类型、工厂、扩展名、导入和依赖追踪。
- `engine/src/runtime/function/render/render_scene/`、`render_pipeline/`：接入粒子 RenderScene 数据与 Sprite/3D/Trail 渲染路径；GPU simulation buffer 接入对应 backend。
- `tests/unit/`：新增粒子资源/模块 codec、组件场景往返、CPU 模拟、CPU/GPU 兼容、渲染批次和生命周期清理测试。

### 实际可复用的现有接口

- `System`：`start(Registry&)`、`update(Registry&, float)`、`fixedUpdate(float)`、`finalize(Registry&)`、`getAccess()`。
- `World`：`registerRuntimeSystem(Ref<System>)`、`registerSimulationSystem(Ref<System>)`、`registerGameplaySystem(Ref<System>)`。
- Sprite 批次：`SpriteRenderObject::setBatchInstances()`、`setBatchAtlases()`、`setBounds()`、`RenderCommandQueue::AddSprite()`。
- Asset：`Asset::loadFromSource()`、`saveToSource()`；`AssetManager::createAssetInstance(AssetType)`。

## 9. 实施依赖顺序（不代表删减交付范围）

1. 定义资产 schema、模块 registry、版本迁移、验证器和 CPU/GPU 编译计划。
2. 接通 AssetManager/importer、组件反射与 ComponentDB/Inspector 默认模板。
3. 完成播放服务、固定步模拟器、全部模块、事件/子发射器和 CPU backend。
4. 完成 2D、3D、Mesh、Trail 渲染，以及 GPU backend 和不兼容策略。
5. 完成粒子资产编辑器、场景预览、统计/诊断、测试及性能验证。

上述顺序只是实现依赖；每项都属于完整交付，不能把后续项解释为可选扩展。

## 10. 完成验收

- 可创建含多个发射器的资源，配置完整模块/曲线/渐变/渲染器，保存、关闭并重新打开后数据及资源依赖一致。
- 场景组件引用资源后，自动播放及全部播放控制 API 正确；实体/场景销毁无残留实例。
- 固定步、seed、生命周期、容量策略、本地/世界空间、预热、暂停和重播有确定测试结果。
- CPU/GPU 对支持模块语义一致；强制后端不兼容时有清晰错误，自动模式回退正确。
- Sprite、图集动画、Billboard、Mesh、Trail 的混合、排序、包围盒和可见性路径正确。
- 碰撞、出生/死亡/碰撞事件、子发射器与递归循环保护有测试。
- 编辑器可预览、单步、调试和保存；场景预览与独立资源预览清理互不影响。
- 压力测试验证容量边界、内存复用、批次数、CPU/GPU 时间和 RenderScene 清理。
