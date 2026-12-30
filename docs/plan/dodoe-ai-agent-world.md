# AI 世界与 NPC 学习系统方案

[文档中心](../README.md) · [方案目录](README.md) · [World、场景与实体](../reference/modules/world.md) · [C# 脚本](../reference/scripting/csharp-scripting.md) · [模拟](../reference/modules/simulation.md)

状态：方案阶段（2026-12-30），尚未实现。下文类型名、字段、接口与节奏参数均为候选设计，不代表当前 API；现有接口回到模块参考与源码核对。

## 1. 目标与原则

World 运行时维持一个可独立运行的世界，多个 NPC 通过自身能力（视觉、移动、抓取、进食等）感知和改变世界，并根据需求变化等数据产生的奖赏逐步学会在环境中行动。学习对象是单个 NPC 的小策略：首版为表格 Q-Learning，之后视需要升级到 DQN、PPO 或分层强化学习。它不是大语言模型的预训练；LLM 只作为后期可选的高层意图层。

三条原则：

1. **世界先于 AI。** World 在没有 NPC 时也能正常工作。厨房、农场、仓库属于世界，不属于 NPC，只按自己的规则产出和消耗资源。
2. **规则权威属于引擎。** AI 不直接操作实体、不直接改饥饿值或位置，只能提交行动意图；引擎检查距离、物品状态、身体条件和世界规则后决定是否执行。否则会出现凭空生成食物、穿墙取物、改数值骗奖励等问题，学习信号也失去意义。
3. **分层与生命周期分离。** World Runtime、Agent Body、Agent Intelligence、Learning、Social Learning、Evolution 六部分有各自的数据和更新节奏，不能做成一个 `AIController`。世界每模拟步更新；NPC 不需要每步甚至每帧做高层决策，更不应每帧调用 LLM。

“自由做任何事”指的是对世界提供的动作原语、对象和时机做自主选择，而不是动作语义无限。首版只做 1 个 World、1 个厨房、1 种食物（面包）、1 个 NPC、1 个饥饿需求、视觉感知和移动/抓取/进食三种能力；不做 LLM、神经网络、多 NPC 社会与代际进化。

## 2. 六层架构

| 层 | 职责 | 更新节奏 | 说明 |
|---|---|---|---|
| World Runtime | 物体、空间、时间、资源、设施和环境规则 | 每个模拟步 | 与 AI 状态分离 |
| Agent Body | 视觉、听觉等传感器与移动、抓取、使用物品、进食、交流等能力 | 每个模拟步 | 引擎执行并校验 |
| Agent Intelligence | 感知处理、世界模型、记忆、目标、规划、决策 | 感知每步；高层决策按间隔 | 产生行动意图 |
| Learning System | 奖赏计算、经验缓冲、策略更新、策略保存与恢复 | 收集每步；更新按批次 | 首版 Q-Learning |
| Social Learning | 观察、模仿、交流、知识传播、协作 | 低频 | M5 以后 |
| Evolution System | 个体差异、代际继承、变异、群体结构变化 | 代际或长周期 | 最后引入 |

## 3. 世界、身体与感知

### 3.1 World Runtime 与设施

世界状态与 AI 状态分开保存。厨房的产出节奏、原料消耗、库存上限属于世界组件：

```cpp
// 候选设计，非当前 API
struct FKitchenComponent {
    Float production_interval = 10.0f; // 秒
    Float production_timer = 0.0f;
    Int32 wheat_required = 2;
    Int32 bread_produced = 1;
    Int32 bread_stored = 0;
    Int32 max_storage = 5;
};
```

配套系统按世界时间推进：计时器到点、检查原料、扣原料、产出面包、发出 `FFoodProducedEvent`。以后增加农场、仓库、水井、工厂都是同一形态：新的世界组件、新的产出规则和事件；NPC 不需要知道设施内部逻辑。

### 3.2 Agent Body 与能力

智能层只能提交行动意图：

```cpp
enum class EActionType : UInt16 { MoveTo, PickUp, Drop, Consume, Rest, Talk };

struct FActionRequest {
    EActionType type = EActionType::MoveTo;
    glm::vec3 target_position{};
    UInt64 target_entity = 0;
};

struct FActionResult {
    Bool success = false;
    String failure_reason{};
};
```

能力由引擎系统执行并校验：目标是否可达、是否真的拿着食物、食物是否可食用、设施是否空闲等；成功后才改变世界状态（移动位置、转移物品、减少饥饿、发出消耗事件）。失败返回原因，同样可以作为感知或学习的输入。首版只做移动、抓取、进食三种能力，条件可以简化（例如到达半径内视为可达），但“AI 只提议、引擎决定成败”的边界不能省。

### 3.3 感知与世界模型

世界保存真实状态；传感器产生带误差的观测；NPC 的世界模型保存它对世界的理解，允许不完整甚至错误：

```cpp
struct FPerceivedObject {
    glm::vec3 relative_position{};
    Float distance = 0.0f;
    Float confidence = 0.0f;
    EPerceivedObjectType type = EPerceivedObjectType::Unknown;
};
```

厨房产出一个面包后，引擎知道实体 ID、精确位置和状态，但 NPC 只应拿到“前方约 2 米处有一个看起来像食物的物体”。第一次看见厨房时它不知道厨房能产出面包；只有经历过、观察过或听过其他 NPC 之后，世界模型里才会多出这条知识。世界模型提供更新感知、预测行动结果、从事件学习三类操作（均为候选）。

## 4. 核心机制与数据流

首版先定下六个核心机制：World Tick、Agent Tick、Action Request、World Event、Reward、Experience Buffer。

```text
World Tick
  ├─ 设施产出/消耗（厨房到点产出面包，发 World Event）
  ├─ 环境与需求衰减（NPC 饥饿随时间上升）
  └─ 应用 ActionResult 带来的世界变化
Agent Tick（每个 NPC）
  ├─ 传感器采样 → FPerceptionResult；更新世界模型和记忆
  ├─ 到达决策时刻：策略根据观测选择 ActionRequest
  ├─ 引擎校验并执行能力 → FActionResult（成功才改世界）
  └─ Reward 结算：比较行动前后的需求数据 → 写入 Experience Buffer
Learning（批次更新）
  └─ 从 Experience Buffer 抽样更新策略；周期保存 checkpoint
```

| 机制 | 首版职责 | 候选实现 |
|---|---|---|
| World Tick | 推进设施、资源、环境与需求衰减 | 引擎侧系统（C++ 或原型期 C#） |
| Agent Tick | 感知、更新模型、按间隔决策 | 感知每步；决策间隔独立于渲染帧 |
| Action Request | 意图 → 引擎校验 → 执行或失败 | 能力系统，失败带原因 |
| World Event | 产出、消耗、使用等事实按序广播 | 运行时目前没有通用事件总线，需要新增轻量队列或总线 |
| Reward | 由数据差计算，不写死事件加分 | 见第 5 节 |
| Experience Buffer | 保存 (obs, action, reward, next_obs, done)，供采样与回放 | 训练器侧（嵌入 Python），或引擎收集后转交 |

候选过渡记录：

```cpp
struct FExperience {
    std::array<Float, kObservationSize> observation{};
    UInt32 action = 0;
    Float reward = 0.0f;
    std::array<Float, kObservationSize> next_observation{};
    Bool done = false;
};
```

观测首版保持小而离散（饥饿档位、附近是否有食物、是否手持食物、到厨房的距离档位等），避免一开始陷入高维状态。

## 5. 奖赏、学习与决策

### 5.1 由需求差产生奖赏

不要把事件加分写死（例如“吃到食物 +10”），因为 NPC 不一定饿。用需求变化计算：

```cpp
Float ComputeHungerReward(Float hunger_before, Float hunger_after) {
    return hunger_before - hunger_after;
}
```

很饿时吃面包获得较高的需求满足奖赏；已经吃饱再吃不应产生正向奖赏，甚至可以因为过量进食扣分。多维奖赏结构可以预留，但不要永远简单相加：

```cpp
struct FAgentReward {
    Float need_satisfaction = 0.0f; // 需求满足（饥饿、精力、心情）
    Float goal_progress = 0.0f;     // 目标进展
    Float novelty = 0.0f;           // 新事物
    Float social = 0.0f;            // 社交
    Float risk = 0.0f;              // 风险与代价
    Float total = 0.0f;             // 按个体权重合成
};
```

不同 NPC 可以有不同权重，且任何一个维度都不应无限主导其他需求。防作弊来自两侧：规则校验（不能凭空生成食物、不能隔空进食）和奖赏设计（边际效用递减、饱食上限、行动冷却、机会成本）。

### 5.2 学习路线

先做 Q-Learning 验证闭环。状态 s、动作 a、奖赏 r、新状态 s'、学习率 α、折扣系数 γ：

`Q(s,a) ← Q(s,a) + α · [ r + γ · max Q(s', a') − Q(s,a) ]`

第一次去厨房没找到食物；第二次拿到面包；第三次吃掉、饥饿下降。经过多次经历，相关行动的价值逐渐提高。状态空间变大后再考虑 DQN、PPO 等函数逼近方法；它们需要更快模拟和更多样本，见 6.2。

### 5.3 策略与决策节奏

智能层通过统一策略接口选择动作，便于从规则打分替换到查表策略再到神经网络策略。高层决策不用每帧做：每个 NPC 有自己的决策计时器，学习更新按批次进行。

```cpp
class FDecisionPolicy {
public:
    virtual ~FDecisionPolicy() = default;
    virtual FActionRequest Select(const FObservation& observation) = 0;
};
```

## 6. 引擎集成与进程内训练

### 6.1 职责分工

| 内容 | 承载方 | 说明 |
|---|---|---|
| 世界规则、设施、资源、位置校验 | 引擎侧系统 | 目标形态为 C++ ECS 组件与系统；原型期可先用 C# 玩法层（`CakeSystem` + 托管组件）验证，再按热点迁入 C++ |
| 身体能力、感知、世界模型、奖赏计算、经验收集 | 引擎侧系统 | 与规则同侧，训练器不绕过规则 |
| 策略推理、训练循环、经验回放 | 嵌入 Python（PyTorch） | 进程内训练宿主，与引擎同进程运行 |
| LLM 高层规划（后期可选） | 外部模型服务 | 不在首版范围 |

原型期使用 C# 玩法层的理由：`CakeSystem`、`CakeBehaviour`、托管组件、`World.Query<T>()`、命令缓冲和程序集热重载已经可用（见 [C# 脚本](../reference/scripting/csharp-scripting.md)），改规则不用改 C++、不用重跑代码生成。观测、动作、事件、奖赏四项契约先定死，之后迁 C++ 只换实现。

仓库现状与缺口：

- 已有：World、Scene、Entity、组件与系统 ECS（[world.h](../../engine/src/runtime/function/world/world.h)、[systems](../../engine/src/runtime/function/world/systems)），C# 玩法脚本层（[System.cs](../../engine/src/scriptcore/Source/World/System.cs)、[World.cs](../../engine/src/scriptcore/Source/World/World.cs)）。
- 缺失：没有面向玩法逻辑的通用世界事件总线，也没有导航或寻路。首版用轻量事件队列和直线位移、到达判定，不依赖寻路。
- 嵌入 Python 现状：目前只有玩法与工具脚本入口（[python_script_extension.cpp](../../engine/src/runtime/function/script/python/python_script_extension.cpp)、[py_bindings.cpp](../../engine/src/runtime/function/script/python/py_bindings.cpp)），玩法入口与 C#、Lua 重复。决定保留 Python 运行时，把定位改为“进程内训练宿主 + 实验脚本”；玩法入口（`PythonScriptComponent`、`PythonScriptRunSystem`、`main.py`、`Behaviour` 等）移除。

### 6.2 进程内训练宿主（Python）改造

要边开引擎边训练，嵌入 Python 需要以下准备（当前均未完成）：

| 现状 | 需处理 |
|---|---|
| `DODOE_PYTHON_ENABLED` 默认 OFF，只有 `mode-renderer` 打开（[CMakePresets.json](../../CMakePresets.json)、[external/CMakeLists.txt](../../engine/external/CMakeLists.txt)） | 在 editor、sandbox preset 或新增的 ml preset 中打开 |
| [python313._pth](../../engine/external/python/python313._pth) 只有 `python_lib`、`python_dlls`、`.`，不导入 `site`；[CopyPythonStdlib.cmake](../../engine/scripts/cmake/CopyPythonStdlib.cmake) 排除 `site-packages` | 把训练用 `site-packages` 加入搜索路径；用外部 Python 3.13 执行 `pip install --target` 安装 torch（cp313 win_amd64 wheel）；目录不进 git |
| Debug 配置定义 `Py_DEBUG` 并链接 `python313_d.lib`（[runtime/CMakeLists.txt](../../engine/src/runtime/CMakeLists.txt)） | PyTorch wheel 只有 release ABI，`Py_DEBUG` 解释器无法导入。去掉 Debug 的 `Py_DEBUG`（Debug 也链 release 的 `python313.lib`），或训练改用 Release 配置 |
| 训练脚本没有读写世界观测、动作、奖赏的接口 | 新增 `dodoe.ml`（候选名）最小接口：批量观测、提交动作、取奖赏和事件、reset；第一版主线程同步调用即可 |
| 60 fps 每帧一步，步数远不够强化学习 | 把模拟步进从渲染帧解耦：每渲染帧执行 K 个逻辑步（可关渲染）；或先只做 Q 表、小型 MLP 等低样本方法 |

线程与 GIL 约束：

- 引擎主线程拥有 World；训练线程不能直接调用 `dodoe` 访问 World。
- 简单版：主线程每帧同步调用 Python `train_step`，先跑通闭环，同时统计帧耗时。
- 正式版：主线程收集 (obs, action, reward) 入队，后台 Python 线程做 PyTorch 前向和反向（算子执行时释放 GIL），新参数或版本号回传主线程推理；主线程不等待长任务。
- 训练器崩溃会带崩引擎进程；开发期接受，稳定后可按需拆出进程，只要观测、动作、奖赏契约不变即可迁移。

### 6.3 首版落点

首版在现有工程上验证数据流，不改渲染与物理：世界规则与身体能力放在玩法层（C# `CakeSystem` 与托管组件，或直接新增 C++ 组件与系统）；训练脚本放在项目 `Assets/Scripts` 之外由训练器加载；Agent 的运行期状态（世界模型、经验、策略）不做场景持久化，策略另存 checkpoint 文件。具体目录在进入实现时再定，原则是规则、身体、奖赏在引擎侧，策略与训练在 Python 侧。

## 7. 进阶：技能、群体与演化

### 7.1 分层学习与技能

基础能力是移动、观察、抓取、放下、进食、交流；组合行为（收集食物 = 观察 + 移动 + 抓取；运输物品 = 抓取 + 移动 + 放下；获取面包 = 探索 + 收集 + 进食）通过分层学习逐步形成。技能不能只是名字与子技能列表：

```cpp
struct FAgentSkill { // 候选
    UInt64 skill_id = 0;
    String name{};
    DynamicArray<UInt64> sub_skills{};
    Float success_rate = 0.0f;
    Float confidence = 0.0f;
    // 还需要：执行策略、前置条件、所需能力、预期结果、失败处理、适用环境
};
```

### 7.2 个体记忆、共享知识与群体演化

三层存储分开：个体记忆（每个 NPC 自己的经历、偏好、策略与技能）、共享知识（所有 NPC 可以学习和传播的公共知识，如厨房用法、农场位置、技能经验）、群体数据（能力分布、行为模式、技能传播、代际继承）。

演化系统（评估群体、选择个体、继承知识、变异特质、创建新一代，候选）最后引入。个体学习、文化传播、生物式代际进化是三种机制，先把前两种做扎实；进化不要频繁重置 NPC。

## 8. 里程碑与验收

| 阶段 | 开发内容 | 验收标准 |
|---|---|---|
| M1 World Runtime | 世界独立运行：厨房产出、资源、需求衰减、事件 | 没有 NPC 时世界也能循环运行；重启后状态可以干净重建 |
| M2 Agent Body | NPC 能感知、移动、抓取、进食 | 引擎校验生效：无效目标、超距、没拿到的食物都失败并给出原因；AI 无法绕开规则 |
| M3 Reward + RL | Q-Learning 闭环 | 第一次运行需要大量尝试才吃到面包；学习一段时间后更快、更稳定；重新启动能恢复学到的策略 |
| M4 Memory + World Model | 保留经历并利用过去的知识 | 重复进入同一环境时不再当作全新环境；能根据记忆选择已知有效位置 |
| M5 Skill + Social Learning | 组合技能、观察与模仿 | 能完成多步技能链，并从其他 NPC 的行为中复制有效步骤 |
| M6 Evolution | 群体长期差异与演化 | 代际变化可观测、可解释，不重置个体已学内容 |

首版从 M1 与 M2 的交界处开始，先验证完整链路：

```text
World 启动 → 厨房生产面包 → NPC 通过视觉发现面包 → 学习面包的位置与属性
→ 尝试移动和抓取 → 执行进食 → 引擎改变真实世界状态 → Reward 计算
→ Learning 更新策略 → NPC 下一次更可能选择有效行为
```

首版范围：一个 World、一个厨房、一种食物（面包）、一个 NPC、一个饥饿需求、视觉感知、移动与抓取与进食三种能力、一个事件系统。不做 LLM、不做复杂神经网络、不做多 NPC 社会、不做代际进化。

## 9. 边界、风险与待决

| 风险或待决 | 说明 | 首版对策 |
|---|---|---|
| 奖赏作弊 | 免费无限食物导致一直吃；改数值骗奖励 | 规则校验、需求差奖赏、边际递减与饱食上限、行动冷却 |
| 每帧决策或每帧调模型 | 决策与训练压垮帧时间 | 决策间隔独立于渲染帧；训练按批次；模拟步进可快进 |
| 吞吐不足 | 60 Hz 每帧一步远不够 PPO、DQN | 先做 Q 表或小型 MLP；需要时解耦模拟步进、加 K 步快进 |
| GIL 与线程 | 训练线程误触 World 导致崩溃或死锁 | 主线程只做收集和推理；训练线程只碰 PyTorch；队列通信 |
| 状态爆炸 | 观测维度越高越难学 | 首版观测小且离散；先验证闭环 |
| 无事件总线与寻路 | 现有引擎能力缺口 | 首版新增轻量事件队列；直线位移与到达判定，后续接地图寻路 |
| 原型到 C++ 的迁移 | 先用 C# 验证再迁 C++，契约定得晚会返工 | 先定观测、动作、事件、奖赏契约，再换实现 |
| 持久化 | 静态配置需要可编辑，策略与经验是运行期数据 | 静态配置走数据表或组件；策略写 checkpoint 文件 |
| 训练环境体积 | torch 数百 MB 到 GB 级 | 不进 git、不打进发布包；独立 setup 脚本安装 |
| Python 玩法残留 | 现役 `PythonScriptComponent` 等仍在 | 移除玩法入口；保留运行时、工具与训练接口 |

明确不做（当前方案）：在引擎进程内训练 LLM；首版引入神经网络；3D 物理与复杂渲染；把 Social、Evolution 提前到 M1 至 M3；用 Python 写世界规则；让 AI 通过 `GetEntity()`、`SetTransform()` 直接修改世界。

## 10. 参考

- [World、场景与实体](../reference/modules/world.md) · [C# 脚本](../reference/scripting/csharp-scripting.md) · [Physics、Animation、Time](../reference/modules/simulation.md)
- [脚本系统与扩展](../reference/scripting/scripting.md) · [Python 脚本（现状）](../reference/scripting/python-scripting.md)
- 源码入口：[world.h](../../engine/src/runtime/function/world/world.h) · [systems](../../engine/src/runtime/function/world/systems) · [python_script_extension.cpp](../../engine/src/runtime/function/script/python/python_script_extension.cpp) · [external/CMakeLists.txt](../../engine/external/CMakeLists.txt)
