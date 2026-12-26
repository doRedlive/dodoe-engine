# Cakery / Runtime P1 后续项整理（2026-12-25）

状态：2026-12-25 已完成大部分 P1 项（详见文末「完成情况」）；剩余缺口见文末列表
来源：2026-12-25 对工作区未提交改动（编辑器层 + 运行时物理/脚本/平台层 + VoxelWorld 示例）的静态代码审查
范围：`engine/src/editor/`、`engine/src/runtime/`、`engine/res/editor/`、`tests/Projects/Showcase/Assets/Scripts/VoxelWorld/`

> 说明：本轮审查中的 P0（World 状态机与物理时间重置、`ComponentConnection` 生命周期、3D 查询 `entity==0`/raycast 契约、静态碰撞体归属清理、资产编辑器保存校验/未知字段/`.bak`/Play 保护、Gizmo 旋转与 Play 保护等）已修复。本文只收录剩余的 P1 项，按「正确性风险 → 架构与可维护性 → 复用与一致性」排序。

---

## 一、运行时（runtime）

### R1. 默认物理精度参数下调影响 2D+3D 且无配置入口

- **现状**：`PhysicsSystemCreateInfo::sub_step_count` 由 4 改为 1、`max_sub_steps` 由 4 改为 2（`engine/src/runtime/function/physics/physics_system.h`）；唯一构造点 `SystemContext` 使用默认值，无项目/配置覆盖；`PhysicsWorldCreateInfo::max_sub_steps`、`Physics2DWorld::m_max_sub_steps` 仍为 4，与系统层不一致。
- **影响**：Jolt 与 Box2D 共用该值，2D 堆叠/关节稳定性会变化；无基准或回归场景佐证。
- **建议**：
  1. 将物理精度提升为项目设置（`ProjectSettings`/ConfigLayer），2D/3D 可分别配置；
  2. 默认值对齐内部 `max_sub_steps`（或显式说明差异）；
  3. 补 2D 堆叠 / 3D 关节稳定性回归场景。
- **验收**：不改代码也能通过项目配置恢复旧默认值；内部默认值不再出现 2/4 双真源。

### R2. `MeshColliderAllowed` 规则过严与失败路径状态不同步

- **现状**：非凸 `MeshColliderComponent` 仅允许 `RigidbodyComponent::BodyType::Static`（`physics3d_backend_sync.cpp::MeshColliderAllowed`）；Jolt 仅禁止 Dynamic，Kinematic 合法。反序列化依赖 `ComponentDB` 注册顺序（MeshCollider 早于 Rigidbody），目前靠 `onConstructMeshCollider` 提前 return 兜底；`createMeshShape` 失败分支不写 snapshot，无效网格会每帧重试且无日志。
- **建议**：
  1. 允许 `Kinematic`（无 `RigidbodyComponent` 的语义与注释需对齐 Unity 描述或明确文档）；
  2. `createMeshShape` 失败原因纳入 snapshot 并一次性告警/节流；
  3. 在 `DeserializeNativeComponents` 或组件注册顺序上显式保证 Rigidbody 先于碰撞体，或同步阶段统一补齐；
  4. 补单测：Static/Kinematic/Dynamic/无 Rigidbody 下的允许/拒绝/告警次数/反序列化顺序。
- **验收**：非法组合只告警一次；失败网格不产生每帧重建。

### R3. `PlatformTool` 构建捕获：无超时、编码、并发与早退输出

- **现状**（`engine/src/runtime/platform/windows/platform_tool_win_impl.cpp`、`platform_tool.h`、`script_engine.*`）：
  - `WaitForSingleObject(..., INFINITE)` 无超时；MSBuild/Roslyn 常驻子进程会继承管道句柄，可能在进程退出后仍写句柄导致诊断丢失；未禁用 node reuse / shared compilation；
  - `STARTUPINFOA/CreateProcessA` 为 ANSI，中文/本地化诊断进入引擎 `String`（UTF-8）会乱码；
  - `g_last_build_output` 全局两步读取（`BuildCSharpAssembly` + `LastBuildOutput()`）非原子，并发构建互相覆盖（同时写同一 `.csproj`/`obj`）；
  - `CollectCSharpFiles` 失败、找不到 GreenCake、写 csproj 失败等早退路径不更新输出，`lastBuildOutput()` 会把上次诊断当本次失败原因。
- **建议**：
  1. 改为 `BuildCSharpAssembly(..., String* out_output)` 返回值模式，并对构建串行化（文件级 mutex/任务队列）；
  2. `CreateProcessW` + UTF-16/UTF-8 转码；
  3. 增加超时 + 终止进程树（Job Object）；禁用 MSBuild node reuse 与共享编译；
  4. 所有早退路径清空/写入明确错误文本；
  5. `ScriptEngine::lastBuildOutput()` 改为返回值或加锁（当前返回 `const String&`，易被后台构建线程写入）。
- **验收**：并发两次构建不串台；超时能取消；非 ASCII 路径/诊断可读。

### R4. VoxelWorld 脱离引擎物理，静态碰撞体 API 零调用方

- **现状**：`tests/Projects/Showcase/Assets/Scripts/VoxelWorld` 下 `Physics3D|Rigidbody|Collider` 命中为 0；新增的 Lua `createStaticBoxCompound/createStaticMeshCollider/createStaticConvexCollider/destroyStaticCollider` 目前无任何示例/测试调用；`createStaticBoxCompound` 注释写明 “one physics body per chunk”，显然为体素分块准备。
- **影响**：Showcase 失去 3D 物理演示价值；新 API 未经验证；纯 Lua 下 `isSolid` 把越界墙/地板算实体而 `raycast` 只判 `inBounds`（`voxel.lua`），射线可穿过碰撞体不可穿越的边界墙。
- **建议**：
  1. 提供单独 demo 或让 VoxelWorld 改用 `createStaticBoxCompound/createStaticMeshCollider` 做压力验证（若 API 有缺陷则修 API）；
  2. 统一 `voxel.isSolid` 与 `voxel.raycast` 的边界语义；
  3. 补 Lua 侧 DDA / AABB 扫掠边界用例（若保留纯 Lua 路径）。
- **验收**：新静态碰撞体 API 至少有一个真实调用方与回归用例。

### R5. 物理查询性能与 P2 清理项（顺带）

- `QueryBodyFilter::ShouldCollide` 每个候选 body 都做 `JoltBodyToLogicalHandle` + `FindBody` 哈希查找，命中后循环内再做一次；可考虑缓存 JoltBodyID→LogicalBody* 或在 AllHit 场景下仅在收集后过滤；
- `PhysicsStats` 未统计静态碰撞体数量；
- `Entity::activeInHierarchy(entt::registry&, entt::entity)` 旧重载已无调用方，成员版与新静态版逻辑分叉（成员版无环保护），建议合并为一个实现；新静态重载缺 `DODOE_API`（如 runtime 以 DLL 导出需确认可见性）；
- `Registry` 仍保留大量 `entt::entity` 重载、`raw()`、`storage()`，`ComponentConnection` 定义需额外 include `registry_connection.h`；长期目标是把 `ComponentConnection` 定义藏进 `Registry`，让 `Registry` 成为唯一持有 entt 的类；
- `WarmupComponentsPools` 仅预热 Distance/Revolute Joint2D，新增注册的 Fixed/Slider/Wheel 未预热。

---

## 二、编辑器（editor）

### E1. 资产编辑器与运行时 schema 双写漂移

- **现状**：`ui/assets` 已引入资产编辑器注册表 + VM，但 `.domat/.doaniclip/.doanim/.dopfx` 各自在 `presentation/assets/*ViewModel` 中维护解析/校验规则，与运行时 `material.cpp`、`particle_effect_asset.cpp` 等重复；扩展名列表散落在 `asset_manager.cpp`、`asset.cpp`、`ProjectViewModel.cpp`、`EditorWindow.cpp`、`EditorIcons.h`、`ParticleEffectEditor.cpp` 多处。
- **建议**：
  1. 运行时提供单一资产类型/扩展名注册表，编辑器与资产库共用；
  2. 校验规则只保留一份（VM 复用运行时校验或共享 schema）；
  3. 新增编辑器只改注册表，不改 `EditorWindow` 构造器。
- **验收**：同一份非法资产在运行时与编辑器给出相同结论；新增扩展名只需改一处。

### E2. 两套注册表 + 多份并行容器，`EditorViewRegistry` 被部分绕过

- **现状**：`EditorViewRegistry` 只管描述符、`AssetEditorRegistry` 只管后缀工厂；`EditorWindow` 另维护 `m_viewDocks/m_assetEditors/m_editorWindowDocks`；脚本窗口绕过注册表直接建 Dock；`openDocumentTab` 运行时自造 `EditorViewDescriptor`，而资产编辑器 viewId 来自 `viewIdForPath`（大小写敏感）；`m_assetEditors` 关闭后不释放，反复打开会累积；`EditorViewDescriptor::singleton/mainStackHome`、`EditorViewKind::Stage` 无读点。
- **建议**：
  1. 合并为一个视图注册中心：`EditorViewRegistry` 持有描述符 + 工厂，`AssetEditorRegistry` 作为“按路径派生 viewId + 工厂”的扩展；
  2. 资产编辑器注册 lambda 移出 `EditorWindow` 构造器（`EditorApplication` 或独立 `AssetEditorFactories`）；
  3. 支持后缀集合/复合后缀、重复后缀告警、`viewId` 路径规范化；
  4. Dock 关闭时释放对应编辑器 widget+VM；清理死字段。
- **验收**：新增视图/内容编辑器不需要修改 `EditorWindow`；关闭再打开不增长内存。

### E3. `EditorWindow` 面板/菜单/快捷键描述分散且配置驱动失效

- **现状**：一个面板需同时改 `createPanels` 的 `setFeature`、`registerViews` 的 `addTool`、`populatePanelMenus` 的静态数组（再加脚本窗口特判）；Runtime 菜单动作与播放按钮组两套实现；Settings 菜单与工具栏 settings 菜单重复硬编码；快捷键全部硬编码，`EditorConfig::shortcut()/menusJson()/panelsJson()/layoutJson()` 与 `res/editor/config/*.json` 无调用方；layoutMode 门控散落 7 处并直接戳 ADS 私有按钮（`TitleBarButtonAutoHide`）/裸指针 `reinterpret_cast`；“Default Layout”直接改 `m_layoutMode` 绕过 `setLayoutMode`；`m_resetLayoutAction`、`EditorLayoutController::deletePreset` 死代码；吸附状态在 UI/Command/Controller 三处各一份且不随配置恢复。
- **建议**：
  1. 引入声明式 `PanelDescriptor`（id/title/factory/viewId/feature/菜单分组）作为唯一真源，菜单/快捷键由描述符派生；
  2. 启用或删除 `EditorConfig` 与 `res/editor/config/*.json`；
  3. 把 collapsible 能力收敛到 `EditorViewDescriptor` 派生函数 + 单一 `applyModeToDock`；
  4. snap 状态收敛进 Session/ViewController 并持久化；
  5. 菜单与工具栏共用动作工厂。
- **验收**：新增一个面板只改描述符一处；布局预设/模式切换不再绕过统一入口。

### E4. 主题/QSS 与图标资源问题

- **现状**：`ThemeController::apply` 在 light 主题下跳过 `cakery-workspace.qss`（282 条规则），但 `cakery-light.qss` 又覆盖只有 workspace 定义的选择器 → light 工作区规则整体缺失/半孤儿；颜色在 dark/light/color/workspace 四个文件硬编码复制；本轮新增的 `gameViewPanel/*`、`assetEditor*`、`inspectorArray*` 等在 QSS 中零命中，`gameViewportHost[playState]` 仅暗色有；内联 `setStyleSheet` 深色硬编码残留（`MaterialEditor.cpp`、`ParticleEffectEditor.cpp`、`EditorJsonWidget.cpp` 等）；`@CHEVRON_DOWN@` 与 `EditorIcons.h` 硬拼 `applicationDirPath()` 绕过 `EditorResourceLocator`；`res/editor/icons/` 与 `pictures/Icons/` 两套图标目录并存。
- **建议**：
  1. light 主题纳入 workspace 样式或统一收敛选择器；
  2. 颜色 token 化（构建期注入模板或统一 palette 变量），减少 4 文件同步维护；
  3. 为新增 objectName 补齐 QSS，清理内联样式；
  4. 资源定位统一走 `EditorResourceLocator`，合并图标目录。
- **验收**：亮/暗主题切换后工具栏、Game/Scene 边框、资产编辑器、Inspector 数组样式一致无缺色。

### E5. View 绕过既有服务（缩略图/颜色选择/未保存确认）

- **现状**：
  - `EditorJsonWidget` 自建 `std::thread` 解码缩略图 + 进程级无界 `gThumbnailMutex/gThumbnailCache`，不走 `AssetController::queryThumbnail` → `RuntimeBackendThumbnail`；`Anim2DClipEditor::spritePixmap` 直接 `QPixmap.load`；
  - `MaterialEditor`/`ParticleEffectEditor` 仍用阻塞 `QColorDialog::getColor`，未复用 `selectEditorColor`；
  - 资产编辑器关闭确认另写 `QMessageBox`，未复用 `UnsavedChangesDialog`；
  - `EditorDialog` 每个实例 `qApp->installEventFilter(this)` 做全局清焦点，与 `EditorWindow`、`ThemeController` 的全局 filter 叠加；对话框壳 objectName 仍混用 `pm*` 与 `editorDialog*` 两套命名；`TagsAndLayersDialog` 在自带滚动区里再嵌同名滚动区。
- **建议**：
  1. 缩略图统一走 `AssetController::queryThumbnail`（附带缓存上限与取消）；
  2. 颜色选择统一 `selectEditorColor`，保存确认统一 `UnsavedChangesDialog`；
  3. `EditorDialog` 去掉每实例全局 eventFilter 或按需安装；
  4. 收口对话框壳命名与滚动布局。
- **验收**：新增编辑器不需要再自建文件/图像/对话框工具。

### E6. Inspector 字段体系与 mixed 语义

- **现状**：
  - `InspectorViewModel::commitComponentValue` 多选时用索引去 `documentModel()` 取 typeName/写组件，而展示实体可能来自运行时快照，组件顺序/数量不同会写错组件；
  - mixed 仅比较组件顶层 key，嵌套对象/向量/数组不细分；数值/布尔/枚举 mixed 仍显示主选中值（仅 label 后缀提示）；
  - 字段类型仍按 key 名硬编码：`target_entity/parent_uuid/layer/mask/id/tag/color`，`InspectorFieldKind::UUID` 已存在未用；`EditorJsonWidget::valueAt` 数组下标无边界检查；数组“添加”固定复制末尾/插 `0.0`，类型可能不匹配；
  - `InspectorPanel` 组件归类依赖 `type.contains("Collider"/"Light"/"Renderer")` 字符串启发。
- **建议**：
  1. 多选提交改为按 uuid+typeName 定位（或文档/运行时快照统一来源）；
  2. mixed 递归到任意字段路径，并为数值/布尔/枚举提供控件级 `—` 占位；
  3. 字段控件选择走 `InspectorFieldMetadata`（kind/range/enum），逐步移除 key 名特判；
  4. `valueAt` 补边界检查；数组新增按元素类型生成默认值；组件分类下沉到 `ComponentDB` 元数据。
- **验收**：新增字段类型只改元数据；多选编辑不会写错组件。

### E7. 历史合并与 Play 保护残余

- **现状**：
  - `EditorHistory::beginMerge/endMerge` 不支持嵌套，但 Inspector 交互编辑与 Gizmo 拖拽共用同一历史，并行使用会提前结束外层合并；
  - `EditorSession::updateComponent` / `updateComponentOnEntities` 在历史执行返回空（含失败）时返回 `true`，错误契约弱于其它写路径；
  - Play 期间项目/资产写入（`ProjectViewModel` 导入/重命名/删除/新建目录/写脚本、`AssetController`、`TilemapEditController`）仍无保护；Inspector 等面板无 Play 禁用态（当前只靠命令被拒并产生提示噪声）；`m_playDocumentEdited` 仅靠脚本重载触发，`stopPlayWithPrompt` 的 Keep/Discard 分支大多不可达，需确认预期。
- **建议**：
  1. 历史合并改为引用计数支持嵌套；
  2. 明确 `updateComponent*` 失败/无变化语义（失败返回 false，无变化返回 true 并注释）；
  3. 补齐资产/项目写入的 Play 保护与面板级禁用态（与文档命令一致）；
  4. 复核 Play 文档修改检测来源与 Stop 提示可达性。
- **验收**：Gizmo 拖拽中 Inspector 改字段不会破坏合并；Play 下所有写入口行为一致。

### E8. 多 VM 公共工具重复与风格不统一

- **现状**：4 个资产 VM 各自复制 `ReadNumber/ReadInt/ReadBool/ReadString/ReadU64/NearlyEqual` 与扩展名判断，精度阈值不一致（1e-6/1e-4/1e-5）；`ParticleEffectViewModel` 为裸 `Json` + 点分路径代理，其余三个是强类型快照；`ScriptDiagnostic.severity` 用 `int`，`EditorWindow` 以 `0/1/2` 判断；`AnimatorControllerViewModel::removeParameter/renameParameter` 不清理/更新条件里的参数引用；`Anim2DClipViewModel::assignSprite` 越界 index 追加帧与 `setFrameSprite` 契约不一致；`frameIndexAt` 空时长返回末帧；`AnimatorControllerEditor::refreshClipCombo` 未做 extension 为空回退；`AssetEditorPanel` 四个子类重复标题/状态/Save 按钮模板。
- **建议**：
  1. 抽 `presentation/assets/AssetJsonHelpers.h`，统一精度与扩展名判断；
  2. 明确 VM 风格（强类型快照优先），粒子 VM 逐步收敛；
  3. `ScriptDiagnostic` 用 enum；修参数删除/重命名时的条件引用；修越界/空时长边界并更新测试契约；
  4. 公共 header/保存按钮/状态上提到 `AssetEditorPanel`。

---

## 三、测试缺口（跨运行时与编辑器）

- 运行时：本轮修复涉及但尚无单测/回归：
  - `ComponentConnection` 构造/析构/`release`/move 后回调、Registry 先于 connection 销毁、同组件多连接、`detach` 后不再回调；
  - `PhysicsWorld::addBoxCompoundShape` 全部有效/含无效 extents/`RebuildBodyShape` 失败回滚后的 `shape_to_body`/计数一致性；
  - 静态碰撞体归属：多 Registry、`detach`、`World::restart`、Play 快照恢复后的句柄有效性与不泄漏；
  - 3D `raycast/sphereCast/overlap*` 的 layer/mask 与实体 0 / 静态碰撞体区分，`QueryBodyFilter` 与后过滤集合一致性；
  - `World::restart/stepOnce` 在 Runtime/Pause/Simulation 各转移下 `onRuntimeStart/Stop` 配对、快照重置、accumulator 清零、Pause Step 触发一次 FixedUpdate；
  - `PlatformTool` 输出捕获的失败/早退/大输出/非 ASCII/并发；
  - `MeshColliderAllowed` 各组合。
- 编辑器：
  - `AssetEditorRegistry`（后缀归一化、viewId 稳定性）、`AssetEditorViewModel` 错误路径与 `.bak` 清理（本轮仅补了材料未知字段、粒子重复 ID、非法文档保存 3 个用例）；
  - `SceneGizmoController`（Local/World 旋转、Pivot/Center、吸附、多选父子联动）零单测；
  - `EditorJsonWidget` 字段级刷新/数组增删/实体引用、`InspectorViewModel` 多选 mixed/运行时刷新；
  - `EditorSession::canEditDocument` Play 保护、`RuntimeBackend::ViewportPresentationCommand`/`PlayActionCommand`。

---

## 四、建议排期顺序

1. **R1 + R2**（物理默认参数与 MeshCollider 规则，影响既有场景行为，先定论）；
2. **R3**（构建捕获健壮性，直接影响脚本工作流体验）；
3. **E1 + E2**（资产 schema/扩展名单一来源 + 注册中心合并，是后续所有内容编辑器的前置）；
4. **E3 + E4**（`EditorWindow` 声明式描述符与主题收敛）；
5. **E5 + E6 + E7 + E8**（复用既有服务、Inspector 字段/mixed、历史合并与 Play 保护、VM 工具收口）；
6. **R4 + R5** 与测试缺口随各模块改动一并补齐。

---

## 五、完成情况（2026-12-25 本轮）

- **R1**：物理精度改为 `ProjectSettings::getSection("Physics")` 配置（`gravity/fixed_dt/worker_threads/sub_step_count_2d|3d/max_sub_steps_2d|3d`），`PhysicsSystemCreateInfo` 按 2D/3D 分别携带 `PhysicsWorldPrecision`，默认对齐内部值（2D 4/4，3D 1/4），删除系统层 2/4 双真源。**缺**：2D 堆叠 / 3D 关节稳定性场景与单测。
- **R2**：`MeshColliderAllowed` 允许 Static/Kinematic（仅拒绝 Dynamic）；`createMeshShape` 记录失败/加载中状态与失败快照，非法组合与无效网格只告警一次，pending load 不刷屏；`DeserializeNativeComponents` 保证先反序列化 `RigidbodyComponent` 再处理碰撞体。**缺**：组合矩阵单测。
- **R3**：`BuildCSharpAssembly(..., String* out_output, timeout_ms)` 返回值式输出；构建串行化；`CreateProcessW` + UTF-8/ACP/OEMCP 解码；Job Object + 超时终止进程树；禁用 MSBuild node reuse / shared compilation；所有早退路径写入明确输出；`ScriptEngine::lastBuildOutput()` 加锁返回值。**缺**：捕获路径（失败/早退/大输出/非 ASCII/并发）单测。
- **R4**：`voxel.lua` 统一 `isSolid` 与 `raycast` 边界语义（边界墙/地板在射线中截断，不再穿透）。**缺**：静态碰撞体 API 的真实脚本调用方与回归用例。
- **R5**：`PhysicsStats` 增加静态碰撞体计数；删除旧 `entt::entity` 版 `activeInHierarchy`、静态重载补 `DODOE_API`、成员版补环检测；`WarmupComponentsPools` 补 Fixed/Slider/Wheel Joint2D。**缺**：`QueryBodyFilter` 缓存优化与 `Registry` 全面封装 entt。
- **E1**：新增 `runtime/resource/asset/asset_type_registry.h`（类型/扩展名/导入器/只读/可导入单一来源），`Asset`、`AssetManager`、`ProjectViewModel`、`ParticleEffectEditor` 改为复用。**缺**：VM 校验规则与运行时校验仍双写。
- **E2**：`AssetEditorFactories` 移出 `EditorWindow` 构造器；支持多后缀注册与重复后缀告警；`viewIdForPath` Windows 路径归一化；关闭资产编辑器时销毁 dock 并释放 map/描述符；移除 `singleton/mainStackHome/Stage` 死字段。**缺**：`EditorViewRegistry` 与 `AssetEditorRegistry` 完全合一。
- **E3**：`EditorConfig` 的 `shortcuts`、`gridSnap/gridSize/showGizmos/autoSaveIntervalSec` 接入；Default Layout 走 `setLayoutMode`；删除 `m_resetLayoutAction` 死字段；snap 状态收敛到 `ShellViewModel`（去 UI 三份）。**缺**：声明式 `PanelDescriptor`、`menus.json/panels.json` 接管菜单与面板注册、collapsible 能力统一门控。
- **E4**：light 主题改为「dark 基础 → workspace → light 覆盖」；`@CHEVRON_DOWN@` 走 `EditorResourceLocator`；图标统一从 `editor://icons/` 解析（已复制图标到 `res/editor/icons/`）；新增 `assetEditor*/gameView*/inspectorArray*` 等 QSS，清理多处静态内联颜色。**缺**：颜色 token 化仍由多文件维护。
- **E5**：材质/粒子颜色选择改用 `selectEditorColor`；关闭资产编辑器改用 `UnsavedChangesDialog`；缩略图统一走 `AssetController::queryThumbnail`（新增图片资产缩略图分支与 256 上限缓存）；`EditorDialog` 全局 eventFilter 改为 show/hide 按需安装；`TagsAndLayersDialog` 去掉嵌套滚动区并在保存后刷新 Inspector/Hierarchy。**缺**：部分动态颜色内联样式与 `pictures/Icons` 旧目录清理。
- **E6**：mixed 递归到嵌套字段路径；数值/浮点/布尔/枚举控件级 `—` 占位；`valueAt` 补数组边界；空数组添加按字段类型生成默认值；元数据新增 `EntityReference/LayerMask` 并在反射侧标注；多选提交按显示组件类型名定位文档组件。**缺**：组件分类仍为字符串启发、`UUID` 类型未用。
- **E7**：`EditorHistory` 合并改引用计数支持嵌套；`updateComponent*` 以 revision 判断无变化语义；Play 期间阻止资产/脚本/瓦片/场景导入导出等写命令与 `AssetController` 文件写操作。**缺**：面板级 Play 禁用态、Stop Keep/Discard 来源复核。
- **E8**：新增 `AssetJsonHelpers.h` 统一解析/精度/扩展名判断并接入四个资产 VM；`ScriptDiagnostic.severity` 改枚举；参数重命名/删除同步过渡条件引用；`Anim2DClip` 越界 assign 与空时长 `frameIndexAt` 修正；`refreshClipCombo` 扩展名回退；`AssetEditorPanel` 上提公共标题/状态/Save 按钮。**缺**：`ParticleEffectViewModel` 仍为裸 Json 代理。
- **测试**：新增 `test_asset_editor_registry.cpp`，更新 `test_anim2d_clip_view_model.cpp`（越界/空时长）与 `test_animator_controller_view_model.cpp`（参数引用同步）；运行时 P1 回归测试仍缺。
