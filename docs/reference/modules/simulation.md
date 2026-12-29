# Physics、Animation、Time

[运行时目录](README.md) · [2D 与 3D 示例](../../guides/showcase.md) · [动画](#animation) · [时间与固定步](#time)

## 目录

| 目录 | 关键类型 |
|---|---|
| `engine/src/runtime/function/physics/` | `PhysicsSystem`、`PhysicsWorld`、`Physics2dWorld`、debug draw |
| `engine/src/runtime/function/animation/` | animation、clip、skeleton、controller、manager |
| `engine/src/runtime/function/time/` | `TimeSystem` |
| `engine/src/runtime/function/world/systems/` | physics、animation、camera 等 World system |

## Physics

`PhysicsSystem` 管理 2D/3D physics world，按固定步长驱动 `Physics2DWorld::simulate` 与 `PhysicsWorld::simulate`（accumulator 只在 `PhysicsSystem` 中维护一份）。`PhysicsWorld` 使用 Jolt，`Physics2DWorld` 使用 Box2D v3；两者分别创建刚体、collider、contact 与 query。World 中的 `Physics2DRunSystem`、`Physics3dRunSystem` 将 entity component 与 physics object 同步。

模块文件按职责划分（`engine/src/runtime/function/physics/`）：

- `physics_world.*` + `physics_world_body.cpp` + `physics_world_shapes.cpp` + `physics_world_query.cpp`：3D 世界生命周期、刚体属性、collider（单个逻辑 body 对应一个 Jolt body，多个 collider 合成 compound shape）、查询。
- `physics_types.h` / `physics_jolt_util.h` / `physics_shape_builder.*` / `physics_contact_listener.*` / `physics_debug_renderer.*` / `physics_world_impl.h`：3D 公共类型、Jolt 转换与过滤、形状构建、接触事件队列、调试渲染桥与内部状态。
- `physics_jolt_context.*`：Jolt 进程级注册/注销（引用计数）。
- `physics2d_world.*` + `physics2d_types.h` + `physics2d_backend.*` + `physics2d_backend_joints.cpp` + `physics2d_backend_query.cpp` + `physics2d_snapshots.h`：2D 世界与 ECS 同步（生命周期/关节/查询与事件分离）。
- `physics3d_backend.*` + `physics3d_backend_sync.cpp` + `physics3d_snapshots.h`：3D ECS 同步（生命周期与查询 / 刚体与 shape 同步分离）。

几点约束：

- 3D 查询结果与接触事件中的 `body` 字段是 `PhysicsWorld::createBody` 返回的逻辑 body handle，`PhysicsWorld::getBodyUserData(handle)` 返回创建时传入的 `user_data`（ECS 层为 entity key）。
- 3D 接触事件：Begin 在接触建立时推送；Hit（persist）仅在传感器接触或相对法向速度超过阈值（`PhysicsWorldCreateInfo::hit_event_speed_threshold`，默认 1 m/s）时推送；End 在接触移除时推送。
- 2D 的 `restitution_threshold` 字段保留用于数据/脚本兼容，Box2D v3 的恢复速度阈值是 world 级的（`b2World_SetRestitutionThreshold`）。
- `Physics2DWorld::enableDebugDraw` 默认为关闭；调试绘制（逐线段生成渲染图元）开销较大，需显式开启。

相关组件包括 `RigidbodyComponent`、`Rigidbody2DComponent`、box/sphere/capsule/cylinder/convex hull/mesh collider、2D collider、`Joint3DComponent` 与 2D joint 组件。contact phase 和 body type 由 physics API 枚举定义。

### 第一次验证碰撞

在 2D 测试场景中准备一个静态地面和一个位于上方的动态方块。两者各有 Transform、`Rigidbody2DComponent` 和 `BoxCollider2DComponent`。给它们加可见的图形以便对照。地面选 Static，方块选 Dynamic，方块的 `gravity_scale` 保持 1。确保两者形状在水平方向重叠、碰撞层允许相撞，并且没有脚本每帧写死方块位置。

进入 Play，预期方块下落并停在地面附近。完全不动时，先查 [刚体类型](../../../engine/src/runtime/function/world/components/rigidbody2d_component.h) 与时间步进。穿过地面时，查形状、传感器和过滤条件。接触位置与图形不一致时，比对碰撞体大小和偏移。改用 3D 时还需启用对应系统，射线检测可参考 [Lua 查询](../scripting/lua-scripting.md#3d-碰撞查询)。

P1 能力补充：

- 3D 约束：`PhysicsWorld` 提供 Fixed/Point/Distance/Hinge/Slider/SwingTwist 约束（`createConstraint`/`destroyConstraint`/`setConstraintMotor`/`takeBrokenConstraints`），支持限位、马达、弹簧、`break_impulse` 断裂检测与 `collide_bodies` 开关；ECS 层通过 `Joint3DComponent`（`target_entity` + 局部锚点/轴向）驱动，约束断裂后保持失效直到组件参数变化。
- 布娃娃：实体挂 `AnimationDriveModeComponent`（`Ragdoll` 或 `Partial`）且带 `Skeleton` 的蒙皮网格时，`Physics3DBackend::syncRagdolls` 按骨骼生成 capsule/sphere 刚体与 SwingTwist 约束，并把物理姿态写回 `AnimationPoseComponent`/`MeshRendererComponent`；`Partial` 模式按 `ragdoll_blend` 与动画姿态混合。
- 新形状：3D 支持 Cylinder、ConvexHull、TriangleMesh、HeightField；ECS 提供 `CylinderColliderComponent`、`ConvexHullColliderComponent`、`MeshColliderComponent`（从 `Mesh` 资源 CPU 顶点/索引现场烘焙，`convex` 为 true 时烘焙成 ConvexHull，否则为静态 TriangleMesh）。
- 物理材质：新增 `PhysicsMaterial` 资源资产（`.dopmat`，`AssetType::PhysicsMaterial`），字段包括 friction/restitution/combine mode/restitution threshold/rolling_friction；3D collider 组件通过 `UUID material` 引用材质资产，3D 用自定义 combine 回调融合摩擦/弹性，`PhysicsContactListener` 按材质阈值在低速时清空 restitution；rolling friction 目前近似为额外角阻尼。
- 碰撞矩阵：`PhysicsLayerTable::Self()` 管理 32 层名称与对称碰撞矩阵（支持 JSON 读写），3D 与 2D 的有效 mask 都会按该矩阵求交后写入 shape filter/query。

### 已知缺口与后续工作

以下按 P1 清单列出当前尚未完成或仅为近似实现的部分。

#### P1-8 CharacterController（完全未做）

- 3D：尚未接入 `CharacterVirtual` / move-and-slide、ground check、斜坡与台阶处理、最大坡度、皮肤宽度、推动刚体、跳跃/重力集成，也没有 ECS 组件与请求组件。
- 2D：没有角色控制器封装（Box2D 侧未接）。
- 没有对应的脚本绑定与自动化测试。

#### P1-7 3D 关节与布娃娃的剩余项

- 约束类型还没有覆盖 `ConeConstraint`、完整 `SixDOFConstraint`（当前用 `SwingTwist` 替代）、Wheel / Gear / RackPinion / Path 等 Jolt 其余约束。
- `Distance` / `Point` / `Fixed` 没有马达或位置驱动；`Distance` 的 `spring_frequency` / `spring_damping` 只作用于 limits spring，不是通用驱动器语义。
- Hinge / Slider 目前只支持 Velocity 模式马达，尚未支持 Position / PositionAndVelocity 模式；Screw 类螺旋驱动未实现。
- `break_impulse` 使用 solver 返回的 lambda 冲量阈值，不是力/力矩阈值，也没有连续冲击累积或磨损模型。
- ECS 层关节断裂后只是将 `Joint3DComponent` 标记失效并停止重建，没有对外事件/回调/组件字段，脚本和游戏逻辑无法直接得知关节已断；`takeBrokenConstraints` 仅暴露在 C++ `PhysicsWorld`/backend 内部。
- `Joint3DComponent::type` 是嵌套枚举，现有脚本 codegen 对这类字段会跳过，因此 Lua / Python / C# 目前无法通过 `type` 字段切换约束类型；只有 C++ 和场景数据能设置。
- 缺少关节运行时修改/查询接口：运行时改 `target_entity`、重建约束、读取当前约束冲量、查询是否断裂等均未暴露。
- 布娃娃（`physics3d_backend_ragdoll.cpp`）目前是启发式简易实现：
  - 骨骼形状、长度、半径按“到第一个子骨骼的距离”估算，没有逐骨骼碰撞体/关节限位配置。
  - SwingTwist 限位固定为 twist ±0.5 rad、cone 0.6 rad，不能按骨骼定制。
  - 只通过 `collide_bodies=false` 禁止父子骨骼互撞，相邻以外的骨骼仍可能自碰撞，没有布娃娃整体碰撞过滤组。
  - 没有起身/恢复动画/重置逻辑、没有受击冲量接口、没有骨骼级 `ragdoll_blend`（只有整体 `AnimationDriveModeComponent.ragdoll_blend`）。
  - 姿态同步假设 `AnimationPoseComponent` 为骨架空间并通过实体 `TransformComponent` 转换到世界空间；如果后续动画空间约定变化，需要同步调整 ragdoll 实现。
  - 没有布娃娃相关的 Lua/Python/C# 绑定与测试。

#### P1-9 新形状与 MeshCollider 的剩余项

- `HeightField` 只有 `PhysicsWorld` C++ API 与 shape builder，没有 ECS 组件、资源/序列化、编辑器入口。
- 没有独立的 `TriangleMeshColliderComponent`（目前只能通过 `MeshColliderComponent(convex=false)` 得到 TriangleMesh）。
- ConvexHull 没有顶点去重、退化面清理、最大顶点数限制和凸包可视化。
- 没有多材质子网格碰撞：`Mesh` 的子网格/材质索引没有映射到物理材质，整个 MeshCollider 只有一个材质引用。
- `MeshColliderComponent` 的缩放直接取实体 `TransformComponent.scale`，没有组件级独立 scale 字段；缩放变化会触发全部 shape 重建。
- Mesh 烘焙目前只是“运行时从 `MeshData` CPU 顶点/索引即时烘焙”：
  - 没有离线 baked collision mesh 资产、缓存、依赖图、mtime 失效与导入设置。
  - 没有异步/后台 cooking；大网格首次创建或缩放变化会在同步链路直接构建 Jolt shape，可能造成卡顿。
  - 网格资源未加载时会 `requestLoad` 并在后续帧重试，加载完成前没有碰撞体。
  - TriangleMesh 只适合静态 body，组件挂在 Dynamic 刚体上时没有保护/警告，质量属性语义不可靠。
  - 没有从 SkinnedMesh 绑定姿态或当前动画姿态烘焙静态碰撞体的选项。
  - 没有碰撞体 debug 可视化工具。

#### P1-10 物理材质与碰撞矩阵的剩余项

- PhysicsMaterial 资产已提供 `.dopmat`、`PhysicsMaterialAsset` / `PhysicsMaterial` 与 ResourceManager/AssetManager 接入，但还缺：
  - 编辑器资产创建/检查器 UI、扩展名导入设置、资产浏览器新建 `.dopmat` 的入口。
  - Lua / Python / C# 对 `PhysicsMaterial` 资源的创建/读写绑定。
  - 热重载/资产内容修改后的失效机制：collider snapshot 只比较材质 UUID 和“是否已应用”，加载后修改材质参数不会自动重建已有 shape，需要改组件参数或重启/手动重建。
  - combine mode 当前规则是 body1 材质优先，除非 body1 为默认 `GeometricMean` 再看 body2；不是按优先级逐项裁决，也未与 2D/不同后端统一。
  - `rolling_friction` 目前只是把值近似加进 Jolt 刚体角阻尼（`angular_damping + rolling_friction`），不是基于接触的滚动阻力，物理行为不精确。
  - `restitution_threshold` 通过 `PhysicsContactListener` 在 Begin/Persisted 时按相对法向速度清零 restitution，并将 Jolt 全局 `mMinVelocityForRestitution` 调到极小值；高速持续接触、manifold reduction、传感器等边界情况尚未系统测试。
  - 2D 尚未接入 PhysicsMaterial：2D collider 仍用组件内联 `friction` / `restitution`；Box2D v3 的 `rollingResistance` 未映射；2D 的 `restitution_threshold` 仍只是兼容字段（Box2D v3 是 world 级阈值）。
- Layer 表与碰撞矩阵已实现 `PhysicsLayerTable::Self()`（32 层名称、对称矩阵、JSON 读写、3D/2D mask 求交），但还缺：
  - 项目级持久化/资产接入：尚未绑定 Project 设置或项目序列化流程，不会在工程加载/保存时自动读写，目前只能 C++ 调用 `loadFromJson` / `saveToJson`。
  - 编辑器 UI 与 Lua / Python / C# 脚本绑定。
  - 运行时修改矩阵/层名不会自动重建已有 shape 的 filter/mask（snapshot 不包含解析后的 mask），需要改层/mask 字段或重建 shape/重启。
  - 默认全连通（`0xFFFFFFFF`），没有内置默认层命名/项目模板。

#### 跨项遗留与工程收尾

- **Codegen**：新增/修改了反射组件与字段，首次构建必须让 `DodoPreCompile` 重新生成 `_generated` 下的反射、序列化和脚本绑定；若构建目录未自动触发，可能报 `all_serializer.h` 找不到新组件类型。
- **脚本绑定**：此前 P1-11/P1-12 新增的查询/动力学 API，以及本轮新增的形状、关节、材质、层表 API，均未补 Lua / Python / C# 绑定，目前只有 C++ 可用。
- **测试**：缺少自动化测试，至少应覆盖约束限位/马达/断裂、布娃娃行为、Mesh/ConvexHull/HeightField 创建、材质 combine、层矩阵过滤与 restitution threshold。
- **文档**：API 细节、编辑器用法和示例尚未补齐（本文件只记录模块现状与缺口）。
- **构建验证**：本轮改动未实际执行构建与运行，仅做了静态检查和 IDE 诊断；首次编译风险点主要是新 `.cpp` 文件（不在旧 compile_commands 中，IDE lint 覆盖不到）与 codegen 生成物。
- **性能优化**：shape snapshot 目前包含 `ConvexHull points` 数组逐元素比较（大数组每帧比较）、MeshCollider 重建会重新烘焙网格、布娃娃骨骼同步每帧做矩阵逆/分解，后续可以优化。

#### 建议的后续顺序

1. 完成 P1-8 CharacterController（3D + 2D，含组件、请求、ground check、move-and-slide）。
2. 补齐 7/9/10 的可用性缺口：脚本绑定、编辑器/项目持久化（Layer 表 + PhysicsMaterial）、MeshCollider 资产烘焙或异步/缓存、HeightField ECS 组件、2D 材质映射。
3. 补自动化测试 + 实际构建验证，再优化 snapshot 比较与烘焙性能。

## Animation

[AnimatorComponent](../../../engine/src/runtime/function/world/components/animator_component.h) 保存 `controller`、`speed` 和 `play_on_awake`，运行时状态、参数与事件队列放在组件持有的 `AnimatorInstance` 中。运行时拆分为 `Animator2DRunSystem`（无 MeshRenderer 的实体）和 `Animator3DRunSystem`（带 MeshRenderer 的实体），只负责资源采样与输出，状态机、层、混合树权重、过渡打断都在 `AnimatorInstance`。

| 步骤 | 2D 逐帧动画 | 3D 骨骼动画 |
|---|---|---|
| 准备 | 在 `.doaniclip` 中设置帧和正的持续时间，控制器状态引用该片段 | 准备动画片段、带骨骼的网格和对应状态 |
| 挂载 | 实体上放 Animator 和 SpriteRenderer，`controller` 引用 `.doanim` | 实体上放 Animator 和 MeshRenderer，确认骨骼能从组件或 Mesh 解析 |
| 播放 | `dt × 1000 × animator.speed × state.speed` 推进毫秒计时，按总时间取帧 | 按秒采样局部姿态，计算世界矩阵和蒙皮矩阵，更新 `AnimationPoseComponent` |
| 输出 | 动画帧写入 `animation_sprite_override`，精灵系统优先读取它 | 检查 `skinning_matrices`、骨骼数量和物理姿态混合 |

先用两个不同图像、每帧 250 毫秒的循环片段验证。在两级速度都为 1 时，每半秒完成一轮。只显示第一帧时，检查实体激活、控制器、状态索引、帧资源、播放标志和速度。停止播放后若基础精灵重新出现，说明动画覆盖已清除。2D 分支按帧纹理的资产 ID 与 `sub_object_id` 查找 Sprite：`sub_object_id` 为 0 时使用纹理默认切片，非 0 时对应 `.meta` 中 `sprites[].local_id` 指定的图集切片。

状态切换沿 `AnimatorInstance::evaluateTransitions`（`animator_instance.cpp`）排查。每个 layer 独立评估：先评估 Any State 过渡，再评估当前状态（或过渡中被允许的打断来源状态）的过渡，忽略显式自过渡和越界目标；`has_exit_time` 与 `Conditions` 同时存在时两者都需满足（归一化时间为 `state_time / 片段时长`）。命中后清除已使用的 Trigger，重置计时和帧号。循环需要片段与状态同时允许（2D 看 `Anim2DClip.loop` 与 `AnimatorState.loop` 的与，3D 看 `AnimClip.loop` 与状态）。`transition.duration > 0` 时 3D 骨骼动画会从旧状态姿态逐骨 crossfade 到新状态；2D 帧动画仍按硬切处理。过渡进行中按过渡的 `interruption_source`（None/Source/Destination/SourceThenDestination/DestinationThenSource）与 `ordered_interruption` 决定可被打断的来源；`Play/CrossFade` 产生的过渡默认允许 Destination 打断。首次进入播放时会切到各 layer 的 `default_state`（无 layer 时用控制器 `default_state`）。对照 [片段编辑测试](../../../tests/unit/editor/test_anim2d_clip_view_model.cpp) 与 [控制器测试](../../../tests/unit/editor/test_animator_controller_view_model.cpp) 检查编辑数据。

Layer 与 `AvatarMask`：`AnimatorController.layers` 每层有 `weight`、`speed`、`blend_mode`（Override/Additive）、`mask_index` 和 `default_state`；`masks` 按骨骼名启用/屏蔽（`use_all_bones=false` 时只有 `bones` 列表内的骨骼生效）。3D 系统按层依次合成：Override 层按权重覆盖，Additive 层以绑定姿态为参考叠加位移/旋转/缩放增量；2D 由权重最高的 Override 层决定精灵帧。Layer 未配置时等价于单层 Base。过渡的 `layer` 字段指定所属层。

BlendTree：`AnimatorState.use_blend_tree` 为 true 时使用 `blend_tree`。1D（`Simple1D`）按单参数阈值线性插值；2D 模式用 `parameter`/`parameter_y` 两个参数，按子节点 `(threshold, threshold_y)` 做三角重心/最近线段插值；`Direct` 用每个子节点的 `parameter` 作为权重并归一化。子节点可分别设置 `speed`。`speed_parameter` 指定参数驱动状态速度倍率（状态速度为 `state.speed × layer.speed × 参数值`，再乘组件 `speed`）。

脚本侧除 `play/stop/resume` 外，还提供 `crossFade(stateName, duration)`（C#/Lua/Python），等价于带过渡时长的状态切换；C# 的 `AnimatorComponent` 扩展方法包含 `Play/Stop/Resume/CrossFade` 与参数读写 `SetFloat/GetFloat/SetInt/GetInt/SetBool/GetBool/SetTrigger/ResetTrigger`。Lua 额外提供 `getCurrentFrame()`，返回当前第一图层活动片段的帧序号，便于按当前图集切片尺寸调整 Transform 缩放。

`pending_events` 中的事件 `time` 统一为毫秒（从片段起点计时，编辑器与运行时一致）。每个动画 tick 开头清空上一帧事件，脚本系统在各自的 Update 之后按键分发：C# 先找同名无参方法，找不到时调用 `CakeBehaviour.OnAnimationEvent(string)`；Lua 调用同名实例方法；Python 调用同名方法。

## Time

[TimeSystem](../../../engine/src/runtime/function/time/time_system.cpp) 的 `getDeltaTime()` 返回原始帧间隔乘时间倍率。`getUnscaledDeltaTime()` 返回原始间隔，`getCurrentTime()` 累加未缩放时间。负倍率会重置为 1。传入脚本的 `dt` 按秒计，匀速移动时用速度乘 `dt`。

[PhysicsSystem::step](../../../engine/src/runtime/function/physics/physics_system.cpp) 累积时间，每够一个固定步先调用固定更新回调，再模拟对应世界。一个显示帧可能触发零次或多次固定更新。2D 和 3D 有各自的子步上限，达到整体上限时只保留不足一步的余量。

例如固定步设为 20 毫秒，初始余量为零且上限足够。第一帧 12 毫秒不触发，第二帧再来 33 毫秒，累计 45 毫秒，会触发两次并剩下 5 毫秒。一次性按键可在帧更新里记录，在固定更新中消费一次，避免同一次输入重复施力。
