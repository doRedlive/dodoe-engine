# Cakery 编辑器对齐 Unity 编辑体验：差距评估与需求判定

状态：评估基线（只读源码核对，未编译/运行验证）；2026-12-25 补充工作区第一版落地状态与双布局模式需求（§2.4.3）
日期：2026-12-25（初版 2026-12-24）
范围：`engine/src/editor/`（当前目录结构为 `app/ backend/ core/ presentation/ scene/ services/ ui/`）、`engine/src/runtime/` 中与编辑器相关的能力、`engine/res/editor/`

> 说明：
> - [cakery-modify.md](cakery-modify.md)、[cakery-editor-followups.md](cakery-editor-followups.md)、[cakery-qt-architecture.md](../reference/editor/cakery-qt-architecture.md) 中部分结论已过时（目录还写着 `cakery/`，部分 P0 已修复），本文以当前源码为准。
> - 本文分两部分：**第一部分**是当前编辑器逐领域的现状差距评估；**第二部分**是站在“Unity 编辑器由哪些编辑工作面组成”的高度，判断 DodoeEngine 需要做什么、先补运行时再做、明确不做。
> - 工作区的停靠 / 隐藏 / 最大化 / Tab 组织方式（UE5 式交互）单独成文：[cakery-workspace-tab-system.md](cakery-workspace-tab-system.md)。**结论：保留 Qt + Qt Advanced Docking System，不迁 ImGui；视觉沿用现有“吸血鬼紫 + 圆角面板”风格，只借 UE5 的工作区操作逻辑。** 该文 §9 已记录第一版落地（View 注册表、Main Stack 文档 Tab、Tab 右键菜单、最大化、命名预设/项目级布局、面板内部状态持久化、场景崩溃恢复草稿）；本文 §2.4.3 补充“Unity 经典常驻 ↔ UE 可折叠”双布局模式需求（两篇文档同步维护）。

---

# 第一部分：现状差距评估（当前编辑器 vs Unity）

## 1.1 总体判断

Cakery 已经不是“编辑器原型”，而是一个**骨架完整、垂直切片可用的 Unity 式编辑器**：

- **架构层已到位**：`EditorSession` + `DomainEventBus` / `EditorCommandBus` + 9 个 Controller + 8 个 ViewModel（`presentation/`），面板基本不直接改文档；原子保存（`.tmp`→`.bak`→rename）、命令失败回滚与 `CompositeCommand`、多选批量命令、Gizmo 吸附、事务性历史合并、无边框窗口、ADS 停靠均已落地。
- **已有真实闭环**：
  - Hierarchy → Selection → GPU Object-ID Picking（不透明 Mesh）+ Sprite CPU 射线 + AABB 兜底 → 多选 Gizmo 变换 → Command/Undo；
  - 脚本 写 → `dotnet build` → 热重载 → Inspector 挂载 → Play；
  - 资产 GUID / `.meta` 管线（移动重命名保 GUID、缺失引用扫描）；
  - Prefab 实例化与导出；Tilemap 完整工具集；C# 代码编辑器（高亮/大纲/go-to-definition/查找替换）。

但离 Unity 的“顺手程度”还差三层：

| 层级 | 差距本质 | 典型表现 |
|---|---|---|
| 地基（P0） | 模型/管线不是 Unity 的工作方式 | 单文档单历史、资产操作不进 Undo、无构建、无独立 Game View、脚本编译错误不回流 |
| 核心工作流（P1） | 高频动作缺关键类型/入口 | Inspector 无数组/对象引用/mixed、无 Create 菜单/基元、Prefab Override 全缺、视口内键盘命令极少 |
| 体验打磨（P2） | 可配置性与状态反馈 | 快捷键/菜单配置是死代码、无 Preferences/布局预设/命令面板、无通知/自动保存、主题不完整 |
| 内容制作工具 | 按资产类型的专用编辑器整层缺失 | 材质/动画/粒子/UI/Sprite/音频全部走裸 JSON 或没有编辑器（详见第二部分） |

功能覆盖度（按 Unity 用户日常 checklist 主观估算）：

| 领域 | 覆盖度 | 一句话 |
|---|---|---|
| 外壳/菜单/布局/主题 | ~60% | 工作区第一版落地（预设/项目级布局/崩溃草稿）；配置驱动、偏好页与双布局模式缺位 |
| Hierarchy | ~65% | 树/重挂/多选/搜索有了，Prefab 标记、隐藏锁定、类型过滤缺 |
| Scene View | ~55% | 相机/Gizmo/点选可用，无显示开关、无创建、无框选 |
| Inspector | ~50% | 标量/向量/颜色/资源引用可用，复杂类型与元数据体系缺 |
| Project/资产 | ~50% | 基础浏览操作完整，Create/缩略图/依赖/导入设置粗糙 |
| Prefab | ~15% | 只有实例化 + 导出，Override/编辑模式/变体全无 |
| Play/调试 | ~60% | 独立 Game View Tab（共享单渲染面切换呈现）+ Step/Restart + 面板侧 Play 编辑保护；无同时双渲染/Enter Play Mode Options |
| 脚本工作流 | ~65% | 真编译真热重载 + 编译诊断回流到 Problems/Console 并可跳行；无调试器 |
| 文档/可靠性 | ~50% | 单文档、无自动保存/崩溃恢复/版本迁移 |
| 构建/设置/扩展 | ~15% | 无 Build、设置只有两页裸 JSON、插件协议缺 |
| 内容制作工具（材质/动画/粒子/UI…） | ~5% | 仅 Tilemap 成熟，其余几乎为零 |

## 1.2 逐领域现状

### 1.2.1 应用外壳与整体编辑体验

**已有**：硬编码菜单（File/Edit/Runtime/Settings/Tools/Window）、Play/Pause/Stop 工具栏、ADS 停靠 13 个面板、3 套主题、中英翻译、自绘无边框窗口、dirty 星号、关闭确认、项目选择器（最近/新建/模板卡/导入）。**工作区第一版已落地**（详见 [cakery-workspace-tab-system.md](cakery-workspace-tab-system.md) §9）：`EditorViewRegistry` 视图注册表、Main Stack 文档 Tab（Scene/Script 同组）、Tab 关闭按钮 + 右键菜单（Maximize/Auto Hide/Close Others/Close All）、面板最大化/还原、自动隐藏边缘条、版本化布局信封 v4 + 命名预设 + 项目级布局（`ProjectSettings/Editor/Workspace/`）+ 3 秒自动保存、`PanelStateStore`（Inspector 组件折叠按 uuid/类型、Hierarchy 展开按场景）、`CollapsibleSection` 原语、场景脏文档崩溃草稿恢复。

**工具栏对齐（2026-12-25 已完成第一轮）**：主工具栏从“品牌 + 运行控制 + 项目 chip + 两个图标”重构为 Unity/UE 式分组——`Tools`（Hand/Move/Rotate/Scale，从 Scene 栏上移）、`Handle`（Pivot/Center + World/Local，接入 `GizmoPivotCommand`/`GizmoSpaceCommand` 与 `SceneGizmoController` 本地轴/中心组数学）、`Snap`（磁吸开关 + Move/Rotate/Scale 步长下拉，复用已有 `GizmoSnapStepCommand`）、居中的运行控制组、右侧 `Layout` 下拉（预设/Layout Mode/Reset，与 Window 菜单共用 `populateLayoutMenu`）与 `Settings` 下拉（Game/Engine Settings、Tags and Layers）；应用名/项目名迁移到标题栏；Scene 视口栏精简为 2D 切换 + Frame Selected + 场景名；Game 栏移除重复的运行按钮；状态栏移除 Console/History/Terminal 按钮（由 Window 菜单承担）。美术风格保持吸血鬼紫 + 圆角底座，新增 `#toolbarGroup` 分段胶囊、`#toolbarSeparator`、工具语义色、Play/Pause 视口边框，并新增 `pivot/center/world/local/magnet/frame.svg` 图标与 `EditorIcons.h` accent；修正 `cakery-color.qss`/`cakery-light.qss`/`cakery-dark.qss` 中 `sceneToolbar` 的失配选择器。亮色下完整纳入 workspace 样式、渲染模式/Stats 等视口能力仍待后续。

**子窗口/子面板风格统一（2026-12-25 第二轮）**：新增可复用的 `EditorDialog` 壳（`FramelessChrome`，原 `IslandDialog` 复用/别名）：无边框、8px 圆角遮罩、统一标题/说明/关闭头、统一 footer、`editorDialog` 属性与 palette 主题 token。`NewProjectDialog` / `ProjectSettingsDialog` / `DirectoryPickerDialog` / `TagsAndLayersDialog` / `TilesetPreviewDialog` / `UnsavedChangesDialog` / `requestEditorText` 全部迁移到该壳；所有 `QInputDialog`（重命名/新建图层/Tilemap/Tileset、工作流模板/参数、布局保存、Tags And Layers 添加）替换为统一的 `requestEditorText` / `requestEditorMultilineText` / `requestEditorChoice`。项目模板卡片改为徽标 + 名称/标签/描述的分层卡片；`Template Library` 侧栏入口直接打开含模板选择的 `NewProjectDialog`；`Game Settings` / `Engine Settings` 面板补上标题/描述头、卡片容器与带分隔线的 footer，并补齐默认暗色主题下 `projectPrimaryButton` 的紫色主按钮样式；移除对话框/占位面板中的内联 `setStyleSheet` 硬编码颜色。

**关键缺失**：

- **配置体系是死代码**：`EditorConfig::menusJson()/panelsJson()/layoutJson()/shortcut()` 零调用方（`services/EditorConfig.cpp:29-96`）；`editor.json` 中 `autoSaveIntervalSec/gridSnap/showGizmos` 无读取。菜单与快捷键全部硬编码在 `ui/shell/EditorWindow.cpp:237-434`。
- **菜单结构仍不完整**：已补 `GameObject` 菜单（Create Empty `Ctrl+Shift+N`、Camera、Point/Directional Light、Sprite、Particle Emitter、Audio Source，实体基于 `ComponentDB` 默认值创建并自动选中）；仍缺 `Component`、`Assets`、`View`、`Help/About`；`Edit` 只有 Undo/Redo；`File` 无 New Scene / Recent Scenes。
- **Undo/Redo 动态文本（2026-12-25 已完成）**：`ShellViewModel` 暴露 `undoLabel()/redoLabel()`（来自 `EditorHistory`），`EditorWindow::refreshUndoRedoActions()` 显示 `Undo <命令名>` / `Redo <命令名>`，Play 模式下禁用并随 `runtimeChanged` 刷新。
- 无 **Command Palette / 全局搜索**；`CommandRegistry` 只服务 AI/MCP，对人不可见。
- 无快捷键重绑定 UI、无冲突检测。
- **布局交互模式（2026-12-25 已落地，详见 §2.4.3）**：在 `Window > Layout > Layout Mode` 提供 `Classic (Unity-style)`（默认，面板常驻、无 pin/边缘条）与 `Collapsible (UE-style)`（面板可收起成边缘条）两种模式；布局信封升 v4 并携带 `layoutMode`（不兼容旧 v3/v2 布局文件，旧文件忽略并回退默认布局）；切换即时生效、不重启、不销毁面板。
- **Preferences 是占位弹窗**（`ProjectManagerWindow.cpp:649-655`）；语言切换、UI 字体缩放、自动保存、网格等无入口；模板库也是占位。
- **主题不完整**：亮色主题跳过 30KB 的 `cakery-workspace.qss`（`ThemeController.cpp:77-82`）；无跟随系统深浅色。
- **Play 状态视觉弱**：只有状态栏文字变色，无 Unity 式窗口/场景视图边框色；无 toast/通知中心；后台任务仅资产导入有一个不可取消的模态进度框。
- 项目选择器 `onOpenProject/onScanFolder/onRefresh/onShowInExplorer` 定义了但从未连接（死代码，`ProjectManagerWindow.cpp:1071-1264`）。
- `Terminal` 面板占位（`EditorWindow.cpp:1154-1161`）；`WorkflowPanel` 是命令审计/回放图，节点不可创建/连线/断点，不是可视化脚本编辑器。

### 1.2.2 Hierarchy

**已有**：父子树、拖拽 Reparent（防循环）、多选、Ctrl+A、F2 重命名、右键菜单（Create GameObject/New Tilemap/Create Child/Cut/Copy/Duplicate/Paste/Move to Root/Save As Prefab/Delete）、名称搜索（自动展开）、删除子树、F 聚焦。

**缺失**：

- **Prefab 实例视觉标记**：所有节点统一 `box.svg`（`HierarchyPanel.cpp:250`）；`EditorEntity` 无 prefab 字段（`EditorDocument.h:16-22`）。
- 无 Active 开关、无隐藏/锁定图标（模型无 active/locked 概念）。
- 搜索只支持名称子串：无 `t:` 类型过滤、无组件过滤、无 Find/Replace。
- 拖拽只取 `selected.first()`，多选拖拽丢失；拖到空白不能变根；不接受从 Project 拖入资产实例化。
- 展开折叠状态只在面板内存，重开场景丢失；无 Scene 根节点/多场景分组/DontDestroyOnLoad；无排序/固定；无 Expand/Collapse All。
- 右键菜单缺 Add Component / Create 基元 / Frame / Find References。
- **Play 时不显示运行时生成/销毁的实体**（快照只来自文档模型，`HierarchyViewModel.cpp:133-143`）。

### 1.2.3 Scene View 交互

**已有**：右键 Fly(WASDQE)、Alt+左 Orbit、中键 Pan、滚轮缩放、2D/3D 切换、F 聚焦；Q/W/E/R 四工具 + 工具栏按钮 + 吸附开关；三轴 Gizmo 平移/旋转/缩放、轴约束、平移平面手柄、吸附（0.25/15°/0.1）+ Ctrl 临时吸附、Esc 取消、多对象同时变换、一次拖拽一条 Undo；GPU Object-ID picking + Sprite CPU 射线 + AABB 兜底；Ctrl/Shift 多选、包围盒/枢轴高亮；拖资产进视口；Tilemap 全工具集。

**关键缺失**：

- **独立 Game View（2026-12-25 已落地第一版）**：Main Stack 新增固定 `Game` Tab（与 Scene 同组，窗口菜单可切换），`GameViewPanel` 工具栏含 Play/Pause/Step/Restart、Aspect 选择（Free/16:9/4:3/1:1，黑边内嵌适配）、状态文字；`RuntimeBackend` 新增 `ViewportPresentationCommand` 切换呈现模式：Scene Tab 恒定使用编辑器相机与网格/Gizmo/选择/拾取，Play 期间不再被接管；Game Tab 使用 0 号游戏相机、关闭编辑器叠加层、输入（键鼠）仅在 Play/Paused 的 Game 视图转发给运行时 Input。**实现约束**：当前运行时只有单个主 swapchain/RenderViewTarget，`EditorWindow` 复用同一个 `SceneSurface` 原生 HWND，按当前 Tab 把它定位到 Scene 或 Game 的占位区域（不重挂父窗口、不重建 swapchain）；`World::stepOnce` 支持暂停时单帧推进，`World::restart` 负责离场→恢复快照→重新捕获→入场，Stop 恢复场景快照的语义不变。**仍缺**：同时双视口渲染（需运行时可切换 per-surface framebuffer）、Stats overlay、Enter Play Mode Options。
- **Gizmo 无 Local/World、无 Pivot/Center、无屏幕空间缩放手柄、无中心缩放方块**：轴恒为世界轴（`SceneGizmoController.cpp:33-35`），手柄恒在实体原点；吸附步长 UI 无入口（仅脚本桥）。
- **视口内创建能力（2026-12-25 已完成基础版）**：右键菜单新增 `Create` 子菜单（Create Empty / Camera / Point & Directional Light / Sprite / Particle Emitter / Audio Source，创建后自动选中）；`DocumentController::createEntityWithComponent` 用 `ComponentDB` 默认值新建带组件实体。仍缺：真正带内置网格的 Cube/Sphere/Capsule 基元（运行时无内置 primitive mesh）、新建后自动聚焦/命名字典。
- **视口内键盘命令（2026-12-25 已完成基础版）**：Edit 模式下 Delete/Backspace 删除选中实体、Ctrl+D 复制、Ctrl+C 复制到剪贴板、Ctrl+V 粘贴、双击左键聚焦选中（Frame Selected）；仍仅在 Scene 视口聚焦时生效，Hierarchy 与其他面板行为独立。
- 仍无框选橡皮筋、无穿透/重叠循环选择（Alt+click）、无子网格选择。
- **没有任何显示开关**：网格常开不可关、无 Gizmos/图标/线框/碰撞/光照/相机遮挡开关、无 View 菜单；图标 billboard 未实现；右下角只有不可关的 FPS 标签。
- 相机能力窄：无 3D 正交/透视切换（FOV 固定 60）、无相机速度 UI/书签、无多视图。
- **Play 保护（2026-12-25 已完成基础保护）**：`EditorSession::canEditDocument()` 增加 `m_playState == PlayState::Edit` 判断，Play/Paused 时文档编辑命令（含 Inspector、Gizmo、Create、Undo/Redo、视图创建菜单）统一被拒绝；**Step/Restart（2026-12-25 已落地）**：Runtime 菜单与 Game 工具栏新增 Restart（`Ctrl+F5`）与 Step（`F10`，仅 Paused 可用），后端 `PlayAction::Restart/Step` 调用 `World::restart()/stepOnce()`；Play 期间 Scene Tab 保持编辑器视图，Game Tab 显示运行时相机。仍缺：Play 边框视觉、Enter Play Mode Options、可同时显示 Scene 与 Game 的双渲染。
- 场景打开不恢复相机/2D 模式/展开状态。
- 渲染侧 `picking_backend.cpp`、`DebugDraw::Flush()` 是死代码/空实现，与实际 picking 路径（`render_pick_pass`）并存，容易误导后续开发。

### 1.2.4 Inspector 与属性系统

**已有**：native（C++ 反射 `TypeMeta`）+ managed（C# 元数据 JSON）双来源；组件按类型缓存元数据；数值 scrub、bool、枚举下拉、颜色、Vector2/3/4、资产引用（拖入 + Picker + Missing + 内联缩略图）、嵌套 struct、`tag`/`layer`/`mask` 特例；Add Component 搜索分组、Remove、Copy/Paste Component（内存）、Reset、Move Up/Down；资源检视（预览图/Import Settings/技术详情）；拖拽交互合并 Undo；C# `[CustomEditor]` 远端 UI 树。**2026-12-25 新增**：组件清单改为**由 `ComponentDB` 动态枚举**（原生可添加组件列表 + `Entry::defaultJson` 默认值工厂；5 个 Joint2D 已在 `component_db.cpp` 注册；`RuntimeBackend::listNativeComponentTypes/isNativeComponentAddable/getNativeComponentDefault` → `EditorSession`/`DocumentController` → `InspectorViewModel`，已删除硬编码 23 项模板）；**多选 Mixed 初版**：多选时只显示 common 的原生与托管组件，字段级差异由 `InspectorComponentModel::mixedFields` 标注（`EditorJsonWidget` 在标签后缀与字符串输入占位符显示 `—`，编辑后对全部选中实体应用该字段），多选下强制整面板重建以刷新 mixed 状态。

**关键缺失**：

- **复杂类型仍不完整**：数组/List 已可编辑（`EditorJsonWidget::buildArrayField`：字符串/数值/布尔/对象/嵌套点数组元素行 + `−` 删除与 `+ Element` 追加，`valueAt` 支持数字段索引，元素字段路径如 `points.0` 贯穿多选提交）；**仍缺**：字典不能增删 key；无 Curve/Gradient；无多行文本；无通用 flags；枚举存字符串时退化 QLineEdit（`EditorJsonWidget.cpp` 数组分支已改动，枚举字符串分支未改）。
- **场景对象引用字段**：`target_entity` / `parent_uuid` 已改为实体下拉选择（`InspectorViewModel` 在组件含这些键时收集场景实体列表 → `EditorJsonWidget::buildEntityReferenceField`，含 None/Missing 项）；**仍缺**：Hierarchy 拖入赋值与 ping 定位；修改 `parent_uuid` 未走 Reparent 命令，直接改值可能与层级同步脱节。
- **Mixed 覆盖不完整**：mixed 目前只标记顶层字段（嵌套 struct 子字段、矢量各轴、数组元素不细分），只做视觉标记与“改字段写全部选中”，尚未做控件级 `—` 占位（数值/布尔/枚举/颜色仍显示主对象值+标签后缀）。
- **字段元数据极薄**：`InspectorFieldMetadata` 只有 name/type/hidden/readOnly/tooltip/range/enumValues（`EditorTypes.h:106-117`）——无 Label、Group/Header、Space、排序、按轴范围、属性验证；`META(...)` 只生成 `Enable` 属性；`FieldAttributes::registerDefaults()` 只有 5 条 Range；`inspectors.json` 仅 2 条且 `TransformComponent.internalId Hidden` 是空操作；C# 侧无 Range/Tooltip，托管组件资源引用退化为填数字 GUID。
- **对象头不完整**：无 Active 复选框、无 Tag/Layer/Static、无 Prefab 状态/Open/Overrides；多选时顶部仅一行文字。
- **Prefab Override 视觉/操作全缺**（无加粗/蓝竖线/Revert/Apply）。
- 组件无法启用/禁用、无法拖拽重排、不支持同类型多实例；折叠状态按索引不按 UUID，切对象会串（`InspectorPanel.h:53-54`）。
- 属性搜索是“整段显隐”的文本兜底，会误匹配字段值内容，且增量刷新路径下过滤框不重建（`InspectorPanel.cpp:442-483,739-742`）。
- 键入式输入不合并 Undo，选色/复位都记为 “Update Component”；Copy Component 不跨面板、不走系统剪贴板。
- 资产引用字段无 ping 定位；多选拖入被忽略；Sprite 子资产只自动取第一个。
- 资产检视缺 Reimport 按钮、依赖/Used By 列表、缺失引用红色提示。

### 1.2.5 Project / 资产管线 / Prefab

**已有**：目录树 + 网格（纵向切分）、导航历史、搜索、类型过滤、Icon/List 切换、重命名(F2)、拖拽移动保 GUID、剪切/复制/Duplicate、删除确认+当前文档引用检查、Find References、Show in Explorer、复制路径/GUID、外部文件拖入导入、异步刷新+进度框、QFileSystemWatcher（目录级）、Import Settings 通用 JSON+Apply、部分类型缩略图、Tileset 预览、Create（Folder/Scene/C# Script）。

**关键缺失**：

- **Create 菜单只有 3 项**：无 Prefab/Material/Shader/AnimatorController/AnimationClip/Tileset/InputAction/ParticleEffect/UIDocument/Cubemap 等；脚本模板仅 `CakeBehaviour.cs.mustache`。
- **Prefab 工作流几乎空白**：只能拖入实例化 + 右键导出；双击无隔离编辑模式、无 Override 高亮/Apply/Revert、无变体、无嵌套管理、无实例视觉标记。
- **Import Settings 无按类型专用 UI**：纹理/模型/音频选项是裸 JSON；无 Preset；`AssetManager::reimportAsset` 只接受部分类型。
- **资产操作不进 Undo、删除永久（无回收站）、不写系统剪贴板**；文件夹复制/移动/删除被显式禁用；无文件夹递归导入；同名拖入静默跳过。
- **缩略图在 UI 线程同步生成**（`ProjectPanel.cpp:1377,1477-1518`），覆盖窄（音频无波形、动画无首帧、Shader 无预览）。
- **搜索仅文件名子串**：无 `t:`/`l:`/GUID 语法，`AssetDatabase::list(filter)` 未接入；无排序选项、无缩放滑块、无单/双栏、路径与视图状态不持久化、无最近/收藏、无可点面包屑。
- **拖放链路断层**：Project→Hierarchy 无效；多选拖入 Inspector 字段被忽略；音频/材质等拖入视口静默无反馈；外部文件拖入视口静默失败。
- 文件依赖数据有但不展示；外部改动只监听目录不监听文件内容，无冲突/重导入提示。
- 缺失管线高阶能力：Asset Labels/Collections、Addressables/AssetBundle、Packages、Source Control、Font/ScriptableObject/Shader/Animation 导入（`AssetType::Shader` 枚举存在但无流程）；`.cs` 不进 AssetDatabase。

### 1.2.6 Play Mode、调试与可观测性

**已有**：Play/Pause/Resume/Stop（F5/F6/Shift+F5）、World 暂停、进出 Play 双保险快照、Stop 弹出 Discard/Keep/Cancel、Play 时 Inspector 轮询运行时值、Play 时视口输入转游戏输入。

**缺失**：独立 Game View / 分辨率比例 / Step 单帧 / Restart / Enter Play Mode Options；Play 时 Hierarchy 不显示运行时实体、Inspector 面板侧无编辑保护、无 Play 边框视觉；Console 无命令行入口（Terminal 占位）、无堆栈、无双击跳转、无条数上限、无 3 类计数/级别开关/Collapse/Error Pause；无 Profiler/内存/Frame Debugger UI（`queryRenderGraphSnapshot` 无消费方、`core/benchmark` 只挂命令/MCP）；无崩溃报告/minidump。

### 1.2.7 文档模型与可靠性

**已有**：保存/Save As、dirty 星号、关闭/切场景未保存确认、原子写入（写完删 `.bak`）、UUID 唯一/父级存在/环检测/组件格式校验。

**关键缺失**：**多文档/多场景完全缺失**（单 `EditorDocument`、单 `EditorSelection`、单 `EditorHistory`，`EditorDocumentModel.h:58-62`、`EditorSession.h:189-192`，打开新场景直接清空选择与历史 `EditorSession.cpp:210-211`）；无文档自动保存（已有工作区布局 3 秒自动保存 + 场景脏文档崩溃草稿恢复，但脚本无草稿、无多版本保留备份，仅原子写 `.bak`）、无文件版本号与迁移；新建场景只写文件不切换；资产操作不在 Undo；History 面板无点击跳转、无只读/锁定；`EditHistory` 事务/检查点/回滚无 UI；无 undo/redo 数量上限；测试仅覆盖命令/文档/TileCoord 3 个无头文件，UI/Presenter、脚本编译热重载、Gizmo 合并、崩溃恢复无回归测试。

### 1.2.8 脚本、设置、构建、扩展

- **脚本**（亮点但体验薄）：多标签编辑器、高亮、括号/缩进、查找替换、符号大纲、轻量 go-to-definition、Ctrl+滚轮缩放、QCompleter 补全、**真实 `dotnet build` + 热重载状态机**、Play 期延迟构建。**2026-12-25 编译诊断回流已落地**：`PlatformTool::BuildCSharpAssembly` 通过 stdout/stderr 管道捕获 `dotnet build` 输出（`PeekNamedPipe` 循环避免 MSBuild/Roslyn 常驻子进程导致读阻塞）；`ScriptEngine::lastBuildOutput()` 保存最近一次输出；`RuntimeBackend::processScriptReload` 发出 `script_build_diagnostics` 事件（开始构建时清空、构建/重载结束后带输出）；`EditorSession` 解析 Roslyn `path(line,col): error|warning CSxxxx: message [proj]` 为 `ScriptDiagnostic` 并发布 `ScriptDiagnosticsEvent`；`ScriptPanel` 底部新增可折叠 `Problems` 列表（按错误/警告着色，点击/回车按路径解析（Assets/项目根）后 `jumpTo` 打开文件并跳到 1-based 行/列）；`EditorWindow` 把诊断同时追加到 Console（`Scripts` 来源，Error/Warning 级别，自动展开 Console）；状态条失败提示改为 “Update failed (see Problems)”。**仍缺**：编辑器内波浪线/行内标记、Error List 独立面板与筛选、断点/调试器/签名提示/格式化/折叠；新脚本不自动挂载、不查重名。
- **设置**：只有 `SettingsPanel` 两个通用 JSON 表单（Game Settings：`app_mode` + 6 项渲染；Engine Settings：脚本字体等）；缺 Physics/Input/Quality/Scripting/Player 完整分页、类型校验、默认还原；`TagsAndLayersDialog` 无 Sorting Layers、保存后不通知 Inspector 刷新。
- **构建发布（最弱项）**：无 Build Settings/Build Profile/平台切换/一键打包；`.doproj` 中 `Platform/BuildConfig/HotReload/SandboxMode` 只写不读。
- **扩展**：只有 C# `[CustomEditor]/[EditorWindow]/ToolAction`，无资产导入器/面板/偏好页/PropertyDrawer 插件协议，无插件管理。

## 1.3 “Unity 用户日常动作”对照表

| Unity 里的习惯动作 | Cakery 当前结果 |
|---|---|
| 场景里右键 → Create Empty/Cube/Camera/Light | 右键菜单没有 Create；Hierarchy 只能建空对象 |
| 选中物体按 W/E/R/F/Del/Ctrl+D | W/E/R/F 可用，Del/Ctrl+D/Ctrl+C/V 无效（仅 Hierarchy 焦点时有效） |
| 视口双击物体聚焦 | 无 `mouseDoubleClickEvent` |
| 框选多个物体 / Alt+click 穿透选择 | 均无 |
| 切换 Local/World、Pivot/Center | 无，轴恒为世界轴、手柄恒在自身原点 |
| View 菜单关掉 Grid/Gizmos/图标 | 无 View 菜单，网格常开 |
| 多选在 Inspector 改字段 | 无 “—”，直接覆写所有对象 |
| 编辑数组/List（`+`/`-`、拖排序） | 只读文本 |
| 把场景对象拖进 `target` 引用字段 | 无对象引用字段，只能手填数字 |
| Add Component 添加 Rigidbody/AudioSource/MeshRenderer | 列表硬编码，约一半原生组件不可添加 |
| 点组件标题开关组件、拖组件排序 | 均无 |
| 改完脚本保存，编译错误红条 + 跳行 | 状态条提示 + Script 面板可折叠 Problems 列表（红/黄着色，点击跳行）+ Console 错误行；编辑器内无波浪线 |
| 删/改资产后 Ctrl+Z | 不撤销，删除永久 |
| 双击 Prefab 进入编辑模式；实例 Override 加粗/蓝线/Revert/Apply | 全无 |
| 点 Play 切到 Game 窗口、单步、重开 | 独立 Game Tab（与 Scene 共享单渲染面切换呈现）+ Game 工具栏/Runtime 菜单 Step/Restart |
| Console Collapse、看堆栈、双击跳源码、底部输命令 | 均无，Terminal 占位 |
| 改快捷键、换布局、打开 Preferences | 快捷键不可改（配置死代码）、无布局预设、Preferences 占位 |
| 崩溃后重开恢复场景 | 无自动保存/恢复；布局只在正常关闭时写 |
| 双击 `.mat`/动画/粒子/UI 资产做编辑 | 只有裸 JSON 或没有入口（见第二部分） |

---

# 第二部分：编辑工作面需求判定（需要 / 先补运行时 / 不做）

核心结论：**Cakery 现在只有 5 个通用工作页面板 + 1 个成熟内容工具（Tilemap），缺的是“按资产类型划分的专用编辑工具”整层。所有非场景资产都走 `EditorJsonWidget` 裸 JSON 编辑，这是对齐 Unity 体验最大的缺口。**

## 2.1 Unity 编辑工作面总表

依据 Dodoe 运行时能力（2D 精灵/帧动画、Animator 状态机、Tiled Tilemap、3D 蒙皮动画、材质系统、CPU 粒子、2D/3D 物理、音频、Runtime UI 骨架、C# 热重载、Prefab 实例化），逐项判定：

| 编辑工作面 | Unity 对应 | Dodoe 运行时支撑 | 判定 |
|---|---|---|---|
| 材质 & Shader 参数编辑 | Material Inspector + Shader Graph | **半成品**：仅 1 个 GBuffer 模板；模板/实例/参数覆盖框架存在（`material_system.cpp:45-55`） | **需要，P1 核心**（先补运行时模板） |
| 动画编辑 | Animation 时间轴 + Animator 状态机 | **已支撑**：`Anim2DClip` + `AnimatorController` + 播放系统完整（`anim2d_clip.h`、`animator_controller.h`、`animator_run_sys.cpp`） | **需要，P1 最高优先** |
| 粒子编辑 | Particle System 面板 + 曲线/渐变 + 预览 | **已支撑 CPU 路径**：`.dopfx` 强类型模型完整（`particle_effect_asset.h:25-181`、`particle_run_sys.cpp`） | **需要，P1** |
| Prefab 编辑 | Prefab Mode + Override/Apply/Revert | 一半：`PrefabInstanceComponent.overrides` 字段级 diff 设计（[dodoe-prefab-system.md](dodoe-prefab-system.md)） | **需要，P1**（依赖多文档） |
| UI 编辑 | UI Builder / Canvas | **仅骨架**：输入未接、文本未实现、无样式表/绑定（[runtime-ui-framework.md](runtime-ui-framework.md)） | **需要但先补运行时**，编辑器 P2 |
| Sprite 切片/图集/九宫格 | Sprite Editor + Sprite Atlas | `SpriteAsset` 有 slice/pivot/PPU 字段但渲染未用；无图集打包 | **切片/Pivot 需要 P1 轻量；图集 P2；2D 骨骼不做** |
| Tilemap 进阶 | Rule Tile/动画瓦片/Tilemap Collider | 无碰撞/动画/规则瓦片 | **暂缓**（编辑器侧已闭环，等运行时） |
| 音频编辑 | Audio Mixer + 波形/试听 | 仅 Source/Listener + master volume，无总线（`audio_system.h:20`） | **只做 Source 试听/波形预览；Mixer 不做** |
| 物理可视化/专用检视 | Physics Debugger、物理材质 | 2D/3D 物理已具备；3D 有 `setDebugDraw`，2D 无调试入口；Joint2D 未注册进 `ComponentDB` | **做碰撞体线框 + 专用检视，P1**；物理材质/3D 关节不做 |
| 光照/后处理 | Lighting 窗口 + Volume | 无烘焙/无 Lightmap/无 Volume，后处理是全局固定 pass | **不做 Lighting/烘焙**；只做 RenderSettings 面板 + 场景显示调试 |
| 3D 模型/动画资产检视 | Model/Animation 检视 + 导入设置 | Assimp 导入网格与 `.doanim`；无混合/层/IK（`animator_run_sys.cpp:120-162`） | **只读时间轴/事件检视，P2**；混合/BlendTree 等运行时补齐 |
| 地形/导航 | Terrain、NavMesh | 完全不存在 | **明确不做** |
| Timeline/过场 | Timeline + Cinemachine | 完全不存在 | **明确不做**（除非做剧情向项目） |
| Shader Graph | 可视化节点 shader | 无运行时编译、无热重载（`shader_library.cpp:89-173`） | **不做**；做文本 shader + 热重载 + 参数反射表单 |
| 构建发布 | Build Settings/Profile | 无 | **必须做**，可先轻量版 |
| Preferences/快捷键/布局/命令面板 | Preferences、Shortcut Manager、Layouts、Search | 有骨架，均硬编码 | 快捷键与偏好**需要**；命令面板**可缓** |
| 测试运行器/VCS/Package Manager/Addressables | 各自独立面板 | 均无 | **均不做**（`.meta` + git 友好即可） |

## 2.2 重点内容制作工具逐项需求

### 材质编辑（Material）

- **Unity 体验**：选中 `.mat` 后在 Inspector 选 Shader，下方是参数表（颜色/浮点/向量/贴图槽带缩略图、Range、开关），底部实时材质预览球；支持属性 Copy/Paste、Reset、按属性动画。
- **Dodoe 现状**：`MaterialAsset` 只有 8 个 PBR 字段（color/emissive/metallic/roughness + 4 张贴图）；`MaterialSystem` 的模板/实例/参数覆盖/permutation 框架存在，但 `registerBuiltinTemplates()` 只有 `GBuffer` 模板且参数只有 4 张贴图；Shader 有 51 条清单且可反射（`ShaderReflectionData` 含 CB 变量/纹理/Sampler），但 `ShaderLibrary` 只在启动加载一次，无热重载。
- **需要做的**：
  - 运行时：补常用材质模板（Lit/Unlit/Sprite/粒子/UI、Forward/Deferred）+ scalar/color/vector 参数定义；Shader 热重载 + 材质失效重建（`invalidateForShader` 已有入口）。
  - 编辑器：**Material 专用编辑器**，从 `ShaderReflectionData` 自动生成参数表单（不手写字段表），贴图槽带缩略图/拖入，底部预览球（离屏 RenderViewTarget），改动实时生效，Copy/Paste/Reset 走 Undo。
  - **不做 Shader Graph**；shader 源码编辑走文本 + 热重载 + 编译错误回显。
  - **2026-12-25 第一版已落地** `.domat`：新增 `MaterialEditor`——左侧 CPU 着色预览球（`MaterialSpherePreview`：基础色/自发光/金属度/粗糙度实时驱动的高光、Fresnel 边缘与地面阴影；离屏 `RenderViewTarget` 真渲染预览留作后续）、右侧 Base Color（RGBA）与 Emissive 取色、Metallic/Roughness 数值、4 个贴图槽（Base Color/Normal/Metallic Roughness/Emissive 下拉选纹理资产，含 None/Missing）；读写结构与 `MaterialAsset::loadFromSource/saveToSource` 一致，QSaveFile 原子保存。**2026-12-25 MVVM 化**：`MaterialEditor` 改为薄 View + `MaterialViewModel`（见 §2.4.2），JSON 解析/序列化/校验/原子保存在 VM，已补无头单测。**仍缺**：模板/Shader 参数反射表单与热重载联动、属性 Copy/Paste/Reset 走 Undo、预览球使用真实材质管线渲染。

### 动画编辑（Animation / Animator）

- **Unity 体验**：Animation 窗口是时间轴；Animator 窗口是节点状态机（拖状态、连线过渡、Inspector 配条件/Exit Time/过渡时长、参数列表、Play 高亮当前状态）。
- **Dodoe 现状**：数据模型和播放都已完成——`Anim2DClip`（帧、duration、events、loop）、`AnimatorController`（float/int/bool/trigger 参数、state、transition+conditions+exit_time+duration、default state）、`AnimatorRunSystem` 跑帧步进/循环/事件/条件过渡/trigger 清零/3D 蒙皮采样。**缺的只有编辑器 UI**。运行时缺口：`transition.duration` 是空字段（硬切无混合）；无 AnyState/层/BlendTree/IK/Root Motion；3D 关键帧只有线性+slerp。
- **需要做的**：
  - **Animator 状态机编辑器**（P1 首批）：节点画布（可复用 `WorkflowGraphView` 的 QGraphicsView 基建但重做节点/端口/连线语义）、过渡条件编辑、参数表、默认状态、clip 选择、状态机内预览；写回 `.doanim`；Undo。**2026-12-25 第一版已落地**：新增 `ui/assets/AssetEditorRegistry`（按扩展名注册资产专用编辑器）+ `AssetEditorPanel` 基类 + `AnimatorControllerEditor`（`.doanim`，Project 双击打开到 Main Stack 文档 Tab，dirty 星号 + 关闭前 Save/Discard/Cancel）：状态节点画布（可拖动/选中自动布局，默认状态 ★ 标记）、边与条件标签、状态属性（名称/Loop/Speed/Clip 下拉选择 `.doaniclip` 资产/设为默认/删除）、参数表（Float/Int/Bool/Trigger + 默认值）、过渡面板（From/To/Exit Time/Exit Time 值/Duration + 条件表 Parameter/Mode/Threshold），QSaveFile 原子写回与 `AnimatorController::loadFromJson` 兼容的 JSON（位置存附加键 `editor_state_positions`）。**仍缺**：Undo/Redo 接入、状态机内播放预览、AnyState/Layer、条件拖线创建过渡。
  - **2D 逐帧动画时间轴**（P1，**2026-12-25 第一版已落地** `.doaniclip`）：新增 `Anim2DClipEditor`——`TimelineStrip` 时间轴（按帧时长分块、毫秒刻度、事件菱形标记、可点击/拖拽 scrub 定位并自动选中所在帧）、中央帧预览（按资产 uuid 读取贴图并缩放）、播放/暂停（QTimer 33ms 步进，Loop 开关）、帧列表（帧序号/资源名/时长，可增删/上移下移，接受 Project 拖入的 `application/x-cakery-asset` 直接替换或追加帧）、每帧 Sprite 下拉与时长、事件表（时间/函数名增删编辑，保存按时间排序）、帧默认 ms 与 Loop 写入 JSON；读写结构与 `Anim2DClip::loadFromJson/saveToJson` 一致，QSaveFile 原子保存。**2026-12-25 MVVM 化**：`Anim2DClipViewModel` 承担解析/序列化/校验/帧事件意图/原子保存并带无头单测，`Anim2DClipEditor` 为薄 View。**仍缺**：与 Animator 状态机内预览打通、Sprite 九宫格/切片吸附、事件波浪线校验。
  - **3D 动画检视**（P2，只读优先）：通道列表 + 时间轴 + 事件 + 播放预览。
  - **不做** BlendTree、Avatar/Mask、Layer 混合、Timeline。

### 粒子编辑（Particle）

- **现状**：`.dopfx` 强类型模型完整（多发射器、shape、bursts、lifetime/speed/size/rotation、gravity/drag、单平面碰撞、color/size over life、事件、sprite/mesh/trail）、CPU 播放完整（含 stats）；GPU 后端直接拒绝（`particle_run_sys.cpp:295-298`）；无 `ParticleModuleRegistry`（plan 中的规划项）。
- **需要做的**：粒子资源专用编辑器（模块折叠表单 + **曲线/渐变编辑控件** + 发射器列表 + 视口/预览区实时播放控制 + 即时生效 + Undo）；可先用反射字段分组，不必等 registry。GPU 后端不做 UI。**2026-12-25 第一版已落地** `.dopfx`：新增 `ParticleEffectEditor`——左侧发射器列表（新增/复制/删除，自动生成 UUID），右侧表单：基础字段（名称/上限/space/shape/renderer/looping/duration/emission_rate/prewarm/shape_radius/cone_angle/shape_extent/align/cast_shadows）、Ranges & Motion（lifetime/speed/size/rotation 区间、direction min/max、start_color 取色、gravity、drag、restitution、collision、sorting layer/order）、Bursts 表格、**Size Over Life 曲线编辑器** `ParticleCurveWidget`（折线采样绘制、点击加点、拖动改点、右键删点）、**Color Over Life 渐变编辑器** `ParticleGradientWidget`（渐变条实时采样、点击条加键、拖动标记改时间、右键删键 + 选中键取色/时间/删除）、Sprite/Mesh/Material 引用下拉；直接编辑 `.dopfx` JSON 并保留未知字段，保存前按时间排序 bursts/color_over_life/size_over_life，QSaveFile 原子写。**2026-12-25 MVVM 化**：`ParticleEffectViewModel` 承担解析/序列化（保留未知字段、保存前排序）、发射器/路径字段/Bursts/曲线/渐变/引用意图、校验与原子保存并带无头单测，`ParticleEffectEditor` 改为薄 View（表单绑定走 VM 路径意图，曲线/渐变拖拽临时态留在 View）。**仍缺**：视口实时粒子预览与播放控制、模块折叠分组与 registry、Undo。

### Prefab 编辑（Prefab Mode + Override）

- **现状**：`dodoe-prefab-system.md` 已定 Unity 同款字段级 override；组件字段与运行时实例化在，编辑器只做了拖入 + 导出。
- **需要做的**：实例标记/蓝字 + Override 字段可视化（加粗/蓝线/Revert/Apply）、双击进入隔离编辑模式、保存时自动 diff；**依赖多文档模型**（隔离编辑本质是打开第二个文档）。

### UI 编辑（UI Builder）

- 运行时 UI 目前是骨架（输入路由无调用方、Label 无逐字排版、无样式表/绑定/页面路由）。[runtime-ui-framework.md](runtime-ui-framework.md) 目标是 Flexbox + `.uis` + 绑定，**不要照搬 UGUI 的 Canvas/RectTransform**。
- **判定**：先按 plan 推进运行时框架到可交互出图；编辑器侧先做“`.ui` 文档实时预览 + 属性面板”，P2 再做画布设计器。

### Sprite 与 Tilemap

- **Sprite**：运行时 `SpriteAsset` 有 `pixelsPerUnit/pivot/slice`，但渲染只用 UV 子矩形、九宫格未消费、无图集打包。先做 **Sprite 导入设置专用 UI**（切片/Pivot/PPU/预览）+ 九宫格（运行时补消费）；Sprite Atlas 打包与 2D 骨骼**不做**（除非项目需要）。
- **Tilemap**：编辑器已是最成熟内容工具；规则瓦片/动画瓦片/瓦片碰撞卡在运行时，**先不做**。

### 音频与物理

- **音频**：只做低成本高收益的 `AudioSource` 专用检视（clip 拖入、试听、播放/停止、波形）+ 音量/音高/循环/空间混合；AudioMixer/总线**不做**。
- **物理**：运行时 2D/3D 物理齐全，3D 有 `PhysicsDebugger/DebugDraw` 但编辑器没接，2D 无调试入口；Joint2D 组件未注册进 ComponentDB 而 Inspector 有模板。补：碰撞体/刚体/关节专用检视 + 视口碰撞体线框可视化 + Joint2D 注册；物理材质资产、3D 关节**不做**。

## 2.3 明确不做清单

| 不做的项 | 原因 | 何时重新评估 |
|---|---|---|
| Shader Graph / 可视化 shader | 自研成本极高；文本 GLSL + 反射参数面板已覆盖大部分 | 有大量非程序美术要调复杂效果时 |
| Timeline / Cinemachine | 无动画序列数据与相机栈 | 做剧情/过场驱动的项目 |
| 地形 Terrain | 无运行时 | 做开放世界 3D 时 |
| NavMesh 寻路 | 无运行时 | 做 3D 敌人寻路时 |
| 光照贴图烘焙 / 探针 / Volume 后处理栈 | 渲染器是固定 pass + 全局 `RenderSettings` | 渲染侧引入相机栈和烘焙后 |
| VFX Graph / GPU 粒子 | GPU 粒子后端直接拒绝 | 粒子量级超 CPU 承载后 |
| 2D 骨骼 / Sprite Skin | 无运行时 | 做骨骼 2D 动画时 |
| 物理材质资产 / 3D 关节 | 无运行时数据 | 物理玩法变复杂后 |
| 音频总线 / 混音器 | 仅 master volume | 有音频设计需求时 |
| 自研 IDE（Roslyn 级补全/调试器） | Unity 也外包给 Rider/VS | 永远不做；做外链 IDE + 编译诊断回流 |
| Addressables / AssetBundle | 无热更分包需求 | 有线上更新需求后 |
| Package Manager / Asset Store / 完整 VCS 面板 | 工程生态级投入 | 出现插件生态后 |

## 2.4 比单个面板更重要的共同底座

### 2.4.1 Workspace / Tab 系统（先于内容编辑器）

对齐 Unity 体验的核心之一是 UE5 式的工作区操作逻辑：**所有编辑器页面（Scene、Prefab Stage、材质、动画、粒子、UI、Script……）默认作为 Tab 停靠进与 Scene 相同的主 Tab 栈；辅助面板可停靠在边缘、可叠组、可拖出浮动、可隐藏/自动隐藏、可最大化与还原，整个布局可保存为命名预设**。这决定内容编辑器的打开方式，必须先于它们落地。

- 详细规格（术语、W1–W15 交互规则、验收场景、持久化分层、UI 原语）见 [cakery-workspace-tab-system.md](cakery-workspace-tab-system.md)。
- **决策**：保留 Qt + ADS，不迁移 ImGui；视觉基线保持现有吸血鬼紫（`#191a21` 系底 + `#bd93f9` 强调）与圆角面板（9px/6px/18px 工具栏圆角），**只借 UE5 的交互逻辑，不抄其皮肤**。该文第一版已落地（见其 §9）；面板级折叠按 §2.4.3 区分 `classic`（Unity 式常驻，默认）与 `collapsible`（UE 式可折叠）两种布局模式。
- 与下文的资产编辑器注册表合并为同一个 `EditorViewRegistry`：`AssetEditor` 作为 `kind=Document` 的 Tab 视图注册，`home=MainStack`。

### 2.4.2 资产编辑器与预览

材质预览球、粒子预览、动画预览、音频波形、Sprite 切片预览都依赖同一个当前缺失的机制：**“按资产类型的自定义编辑器注册表 + 统一的资源预览/编辑区”**。Unity 里是 `AssetType → 专属 Inspector/Preview`；Cakery 现在所有资产走 `EditorJsonWidget`，没有任何 `AssetType` 判别分支。建议作为 P1 前置任务：

1. **资产专属编辑器机制**：`AssetEditorRegistry`（AssetType → 专用 Inspector/编辑器组件），Material/Anim/Particle/UI/Tilemap 各自注册；无注册者回退到反射 JSON 面板（保底，不作为主流）。**2026-12-25 第一版已落地**：`ui/assets/AssetEditorRegistry.{h,cpp}`（扩展名 → 工厂；`viewIdForPath` 基于 SHA1 稳定生成，`AssetEditorPanel` 基类约定 `assetPath/isDirty/save` + `dirtyChanged/saved` 信号），`ProjectPanel` 新增 `assetOpenRequested(path)` 信号 → `EditorWindow::openAssetEditor(path)` 以 Main Stack 文档 Tab 打开（`openDocumentTab`），关闭走 dirty 确认；首个注册编辑器为 `.doanim` → `AnimatorControllerEditor`。Material/AnimClip/Particle/UI 编辑器后续逐个注册即可；2026-12-25 已再注册 `.doaniclip` → `Anim2DClipEditor`、`.domat` → `MaterialEditor`、`.dopfx` → `ParticleEffectEditor`（`ProjectViewModel` 资产扩展名表补充 `.dopfx`/`.dopmat`）。**资产编辑器 MVVM 化（2026-12-25 第一批）**：新增 `presentation/assets/AssetEditorViewModel.{h,cpp}`（Qt 无关基类：资产缓冲、`load/save/loadFromJson/toJson/validate`、dirty/lastError、`dirtyChanged/saved` 信号、`.tmp→.bak→rename` 原子写）与 `MaterialViewModel.{h,cpp}`（`MaterialSnapshot`/`MaterialTextureRef`/`MaterialTextureSlot` + set 意图 + 纹理扩展名判定）；`AssetEditorPanel` 改为可接收 `Scope<AssetEditorViewModel>` 的薄 View 外壳（默认实现 `assetPath/isDirty/save` 委托 VM）；`AssetEditorRegistry` 支持 `(suffix, viewModelFactory, viewFactory)` 新式注册并保留旧式 `AssetEditorFactory` 作为未迁移编辑器的临时兼容；`MaterialEditor` 已改为纯 View（控件事件只转发 VM 意图、`changed` 信号驱动刷新，不再直接读写文件或持有 Json）；新增无头单测 `tests/unit/editor/test_material_view_model.cpp`（解析/序列化/意图与 dirty/clamp/原子保存回读/错误处理/扩展名）。**仍待迁移**：无。**2026-12-25 第二批**：新增 `presentation/assets/Anim2DClipViewModel.{h,cpp}`（帧/事件结构、`totalDurationMs`/`frameIndexAt`、帧增删移/换图/时长/拖入替换与追加、事件增删改、保存时事件按时间排序、精灵扩展名判定），`Anim2DClipEditor` 改为薄 View（选中帧/事件与播放头保留在 View，时间轴/帧列表/预览/事件表全由 VM 快照驱动），`.doaniclip` 注册改为新式 VM+View 工厂；新增无头单测 `tests/unit/editor/test_anim2d_clip_view_model.cpp`。**2026-12-25 第三批**：新增 `AnimatorControllerViewModel.{h,cpp}`（参数/状态/过渡/条件模型、默认状态与删除状态时的过渡重索引、状态画布坐标与 `layoutChanged` 信号、`editor_state_positions` 读写、条件/参数/状态意图、`validate` 检查、`IsClipAssetExtension`），`AnimatorControllerEditor` 改为薄 View（画布/选中/表单元控件状态保留在 View，拖动节点只发 `layoutChanged` 重画连线，VM `changed` 经 `scheduleRefresh` 防重入地在下一事件循环重建 Inspector/画布），`.doanim` 注册改为新式 VM+View 工厂；新增无头单测 `tests/unit/editor/test_animator_controller_view_model.cpp`。**2026-12-25 第四批**：新增 `ParticleEffectViewModel.{h,cpp}`（保留未知字段的 `m_root` 文档 + 发射器增删复制/改名、路径化数值/整数/布尔/三维矢量/颜色读写、`sprite/mesh/material` 引用读写、Bursts/SizeOverLife/ColorOverLife 列表读写与 clamp/排序、`validate`），`ParticleEffectEditor` 改为薄 View（发射器列表/曲线与渐变的拖拽临时态留在 View，表单绑定全部走 VM 路径意图）；**旧式 `AssetEditorFactory`/无 VM 的 `AssetEditorPanel(QWidget*)` 构造已删除**，`AssetEditorRegistry` 只接受 `(viewModelFactory, viewFactory)`。新增无头单测 `tests/unit/editor/test_particle_effect_view_model.cpp`。
2. **Preview 区域**：Inspector 底部或资产编辑器 Tab 内的预览分区，基于 `RenderViewTarget` 离屏渲染；材质预览球、粒子/动画/UI/Sprite 预览共用。**多文档模型**是其隔离编辑的前提。
3. **运行时必须同步补的短板**：
   - 材质模板扩到常用集 + 标量/颜色参数定义 + Shader 热重载；
   - ~~`ComponentDB` 注册 Joint2D~~（已注册：`Distance/Fixed/Revolute/Slider/WheelJoint2DComponent`）；~~Inspector 组件清单改从 `ComponentDB` 动态枚举~~（已改，含默认值工厂）；
   - 2D 物理调试绘制入口（3D 有 `setDebugDraw`，2D 无，**仍缺**）。
4. **属性系统元数据 + 数组/对象引用/mixed**：目前价值被低估——动画关键帧、粒子曲线、材质参数、数组等所有专用编辑器都会撞上它，优先级高于“面板补按钮”。
5. **编译/诊断回流**：粒子、材质、shader、脚本都依赖“错误能回到编辑器”。

### 2.4.3 双布局模式：Unity 经典常驻（默认）↔ UE 可折叠（2026-12-25 补充需求）

**动机**：工作区第一版把 UE5 的全套可折叠交互全局打开了（标题栏 pin/自动隐藏按钮、左右底边缘条、Tab 右键 Auto Hide），这对以 Unity 为肌肉记忆的用户反而是干扰——“面板常驻、基本不收起、没有边缘条、只在 Window 菜单里关/开”才是 Unity 的默认预期；同时 UE 式“把不常用面板收成边缘条换 Scene 面积”也确有价值。结论：**两种交互同时保留，做成一个可切换的布局模式（Layout Mode），而不是二选一；默认用 Unity 式（Classic），需要时切到 UE 式（Collapsible）。**

**模式定义**（`layoutMode` 正交于布局预设）：

| 能力 | `classic`（Unity 式经典，**默认**） | `collapsible`（UE 式可折叠） |
|---|---|---|
| 面板级折叠（自动隐藏 / 边缘条） | **禁用**：无标题栏 pin/自动隐藏按钮、无左右底边缘条；布局中不出现 auto-hidden 面板 | **启用**：Tool 面板可收起为左/右/底边缘条，点击弹出浮层，pin 后恢复常驻 |
| Window 菜单 | 仅“显示/隐藏”勾选（关闭后从工作区移除、记住 home，重新勾选回原位） | 勾选 + Auto Hide 项 / 面板头自动隐藏按钮 |
| Tab 右键 / 面板头按钮 | Maximize/Restore、Close、Close Others/All | 同上 + Auto Hide / Pin |
| 最大化/还原、Tab 拖拽停靠、拖出浮动、Main Stack 文档 Tab、`Ctrl+W` | 全部保留 | 全部保留 |
| 面板内分区折叠（Inspector 组件卡、Project 过滤区等 `CollapsibleSection`） | 保留（与面板级折叠无关，Unity 式“折叠”指的就是面板内 section） | 保留 |
| 默认几何 | 两者共用同一套 Unity 式默认几何：Hierarchy 左、Inspector 右、Scene 中、Project/Console/History/… 底部 Tab 组 | 同左（首版不强制单独建 UE 风格几何；Project “Content Drawer”化等留作后续可选项） |
| 默认可见性 | 所有 Tool 面板常驻可见（Window 菜单勾选项全选） | 沿用上次的可见/自动隐藏状态 |

**切换规则**

- 入口：`Window > Layout > Layout Mode` 两个互斥勾选项 `Classic (Unity-style)` / `Collapsible (UE-style)`（可选在状态栏/工具栏加一个快捷切换按钮；快捷键重绑定后续接入）。
- **即时生效，不重启编辑器、不重建 `CDockManager`、不销毁任何面板/ViewModel**（树展开、搜索词、滚动、选择、未保存编辑全部保留）。
- `classic → collapsible`：位置/尺寸/可见性/最大化状态完全不变，仅开启折叠能力（标题栏出现 pin 按钮、Window 菜单与 Tab 右键出现 Auto Hide、Tool 面板恢复 `DockWidgetPinnable`）。
- `collapsible → classic`：**先把所有处于 auto-hidden 的面板钉回原停靠区（pin/展开）**，清除边缘条与自动隐藏浮层，再关闭折叠能力；普通“已关闭/隐藏”的面板保持关闭；位置/尺寸/最大化状态不变。
- 与“最大化/隐藏”的组合语义沿用 W8 正交规则（最大化期间也允许切换模式，退出最大化按切换后的最新状态还原）。

**持久化与兼容**

- 布局信封（现 `*_workspace_v4.json`、命名预设、项目级 `ProjectSettings/Editor/Workspace/layout_v1.json`）顶层带 `layoutMode: "classic" | "collapsible"`，信封版本为 v4；**不兼容旧 v3/v2 布局文件**，旧文件忽略并回退默认布局（无 v3 迁移分支）。
- 布局预设各自携带 `layoutMode`：切换预设时同时应用该预设的模式；新建预设记录当前模式；`Default Layout` = `classic` 默认布局；`Reset Layout` 重置为当前模式的默认几何并保持当前模式。
- 首次启动（无布局文件）= `classic` + Unity 式默认布局；模式切换立即落盘（不等 3 秒防抖）。

**实现落点（基于当前源码）**

- **不运行时翻转 ADS 全局静态 flag**：`CDockManager::setAutoHideConfigFlag` 明确要求在创建 `CDockManager` 前设置（`DockManager.h:346-358`），且 `AutoHideFeatureEnabled=false` 时 `restoreState` 会直接忽略/丢弃 auto-hide 容器（`DockContainerWidget.cpp:1131-1136`）。做法：**`AutoHideFeatureEnabled` 保持开启，在 Cakery 层按模式做能力门控**：
  - `EditorWindow` 新增 `layoutMode()` / `setLayoutMode(mode)`；有效折叠能力 = `descriptor.autoHideable / pinnable && mode == Collapsible`，统一作用于 `toggleAutoHideView`、Window 菜单、Tab 右键菜单构造与面板头按钮。
  - 进入 `classic`：对所有 dock 执行 `area->setAutoHide(false)`（等价 pin 回常驻，见 `DockWidget.cpp:1330-1365`）、`setFeature(DockWidgetPinnable, false)`，并把各 DockArea 标题栏的 `TitleBarButtonAutoHide` 按钮隐藏；`restoreState` 之后统一做一次相同的 normalize（防预设/快照带 auto-hidden 条目）。
  - 进入 `collapsible`：恢复 `DockWidgetPinnable` 与标题栏按钮可见，其余不动。
  - `EditorLayoutController`（`encodeEnvelope/decodeEnvelope`、`kWorkspaceEnvelopeVersion = 4`）增加 `layoutMode` 字段。
- 验收：`classic` 下没有任何 pin/自动隐藏入口与边缘条；`collapsible` 下把 Hierarchy 收起为边缘条 → 切回 `classic` 后 Hierarchy 自动回左栏常驻且尺寸不变；两模式下 `Window` 菜单、Tab 右键、`Ctrl+Shift+Space` 最大化、`Ctrl+W`、预设切换、重启恢复均符合上表。

---

# 第三部分：落地路线

## 3.1 优先级

**Phase 0（底气：模型与机制）**

1. 多文档/场景标签模型（文档/选择/历史按文档隔离），为 Prefab Mode 与资产隔离编辑铺路。
2. **Workspace / Tab 系统**（第一版已落地，见 [cakery-workspace-tab-system.md](cakery-workspace-tab-system.md) §9）：View 注册表 + Main Stack 文档 Tab + 面板隐藏/自动隐藏边缘条 + 最大化/还原 + 命名布局预设/项目级布局/崩溃恢复草稿；保留现有紫色圆角视觉。**已补充**：双布局模式 `classic`（Unity 式，默认）↔ `collapsible`（UE 式）切换与布局信封 v4（§2.4.3）。
3. `AssetEditorRegistry` + Preview 区域（资产编辑器注册为 Main Stack 的 Document Tab）。
4. Inspector 数组/对象引用/mixed；组件清单改由 `ComponentDB` 枚举；Joint2D 注册。（2026-12-25 已完成：组件清单改由 `ComponentDB` 枚举 + Joint2D 注册 + 多选 common 过滤与顶层字段 mixed 标记 + 数组/List 可编辑 + `target_entity`/`parent_uuid` 实体下拉选择；**剩余**：字典/Curve/Gradient/多行文本、Hierarchy 拖入赋值与 Reparent 联动、mixed 控件级占位、嵌套字段 mixed。）
5. 材质模板补齐 + Shader 热重载。
6. 资产操作命令化（重命名/移动/删除/复制进 Undo）+ 回收站 + 文件夹操作。

**Phase 1（核心内容制作工具，按运行时已支撑程度排序）**

1. **Animator 状态机编辑器 + 2D 动画时间轴**（运行时已就绪，收益最大）。（2026-12-25：Animator 状态机编辑器 `.doanim` 与 2D 逐帧动画时间轴 `.doaniclip` 第一版均已落地，2026-12-25 两者均已迁移为 VM+View。）
2. **Material 专用编辑器 + 预览球**。（2026-12-25 第一版已落地 `.domat`：表单 + 4 贴图槽 + CPU 预览球；真实离屏渲染预览/模板参数后续。）
3. **粒子编辑器 + 曲线/渐变 + 预览**。（2026-12-25 第一版已落地 `.dopfx`：发射器表单 + Bursts + Size 曲线编辑器 + Color 渐变编辑器 + 资源引用；实时预览未做。）
4. **Prefab Mode + Override 高亮/Apply/Revert**。
5. **Sprite 切片/Pivot 导入设置**。
6. 独立 Game View + Step/Restart + 面板侧 Play 编辑保护。（2026-12-25 第一版已完成：Main Stack 独立 `Game` Tab + 工具栏 Play/Pause/Step/Restart + Aspect 黑边适配 + `ViewportPresentationCommand` 呈现模式切换 + `World::stepOnce/restart` + 面板侧 Play 编辑保护；Scene 在 Play 中保持编辑器视图。**剩余**：真正同时双渲染（per-surface framebuffer 重构）、Stats overlay、Enter Play Mode Options。）
7. 脚本编译诊断回流（捕获 `dotnet build` 输出 → Console + Error List + 行号跳转）。（2026-12-25 第一版已完成：管道捕获输出 → 解析 Roslyn error/warning → `ScriptPanel` Problems 列表可点击跳行 + Console 追加 + 构建中清空；**剩余**：编辑器内波浪线、独立 Error List 面板、点击 Console 条目跳转。）
8. Create 体系：场景右键/GameObject 菜单 + 基元。（2026-12-25 基础版已完成：`GameObject` 菜单 + 场景右键 `Create` 子菜单，新建空对象/相机/点光/平行光/ Sprite/粒子发射器/音频源，`DocumentController::createEntityWithComponent`；内置网格 Cube/Sphere 基元待运行时提供 primitive mesh。）

**Phase 2（体验与工程化）**

1. 属性元数据体系升级（Label/Group/Header/Space/按轴 Range/验证；C# Range/Tooltip）；对象头补 Active/Tag/Layer/Static；组件开关/拖拽排序/折叠持久化。
2. 视口体验：框选+穿透、Local/World、Pivot/Center、屏幕空间缩放、显示开关/View 菜单、视口内完整键盘命令、双击聚焦、Gizmo 吸附步长 UI。（2026-12-25：视口 Delete/Ctrl+D/C/V 与双击聚焦已完成；其余未做。）
3. 配置驱动菜单/快捷键 + Preferences 页 + Command Palette；动态 Undo 文本（多布局预设、双布局模式切换入口归入 Workspace/Tab 系统，见 §2.4.3）。（2026-12-25：Undo/Redo 动态命令名已完成；其余未做。）
4. 文档可靠性：自动保存/崩溃恢复/版本号迁移/保留备份；Console 完整化（堆栈/跳转/条数/3 类计数/级别开关/Collapse/命令输入）。
5. Project 面板：Create 菜单补全、按类型 Import Settings、搜索语法/排序/缩放/面包屑、异步缩略图、依赖/Used By。
6. UI 设计器（跟随 `runtime-ui-framework`）、3D 动画只读时间轴、音频 Source 试听/波形、物理碰撞体可视化、Build Settings 面板。

**Phase 3（专业级，按需）**

Profiler/内存/Frame Debugger（Tracy 集成）、插件/扩展协议、Asset Labels/Collections、Addressables、VCS 集成、编辑器自动化测试（Presenter/ViewModel 单测 + 打开真实项目 e2e + 命令回放）。（2026-12-25：已开始补无头 VM 单测：`test_material_view_model.cpp`、`test_anim2d_clip_view_model.cpp`、`test_animator_controller_view_model.cpp`、`test_particle_effect_view_model.cpp`。）

## 3.2 顺带清理的“隐形坑”

- `EditorConfig` 的菜单/面板/布局/快捷键接口与 `editor.json` 的 `autoSaveIntervalSec/gridSnap/showGizmos`：要么接入，要么删掉。
- `inspectors.json` 的 `TransformComponent.internalId Hidden` 是空操作；`FieldAttributes` 默认表只有 5 条。
- `ProjectManagerWindow` 的 `onOpenProject/onScanFolder/onRefresh/onShowInExplorer` 未连接。
- `RT/service/editor/picking_backend.*` 无人调用且 `ReadObjectIdBuffer` 返回空；`DebugDraw::Flush()` 空实现——与实际 picking 路径并存会误导后续开发。
- `WorkflowPanel` 是审计/回放工具而非节点式脚本编辑器，文档中应明确命名与定位。
- 建议同步更新 `docs/reference/editor/cakery-qt-architecture.md` 与 `docs/plan/cakery-editor-followups.md` 的目录与已完成项。

## 3.3 性能数据流与线程模型（2026-12-25 补充）

### 3.3.1 根因（已排查）

编辑器"点一下慢半拍 / Inspector 加组件整面板刷新"的根因是**每次编辑触发全局重算 + UI 线程与引擎 tick 竞争**，不是 Qt 本身：

- `EditorSession::notifyDocumentChanged()` 每次命令都把整份文档深拷贝并序列化为 JSON 发给后端，`RuntimeBackend::reconcileScene()` 全量扫描实体（存在 O(N²) 的线性查找与嵌套删除扫描）、无条件重写所有组件并重建层级，且每次打两条 INFO 日志。
- `CompositeCommand` 等一次动作内可产生多次 `DocumentChangedEvent`，每次都驱动 Hierarchy/Inspector 全量刷新。
- `HierarchyViewModel::rebuildSnapshot()` 用 `findEntity()` 线性查找父节点（O(N²)）；`HierarchyPanel::refresh()` 每次 `clear()` 后重建全部 `QTreeWidgetItem`——即使只是在 Inspector 改一个字段。
- `EditorJsonWidget::setValue()` 直接 `rebuild()` 删除并重建该组件的全部字段控件；Inspector 增量追加分支结束时的 `setUpdatesEnabled` + `update()` 会触发整块面板重绘。
- `EditorWindow` 的 16ms `QTimer` 在主线程里驱动 `Application::stepFrame()`（world update + renderTick + submitFrame；`RenderThread::submitFrame` 在帧队列满时阻塞主线程）。
- 巨型合并 QSS 与宽泛后代/属性选择器放大了动态创建/销毁控件的样式匹配成本。

### 3.3.2 P0 已落地（2026-12-25）

- **事件批处理**：`EditorDocumentModel` 新增 `beginBatch()/endBatch()`（revision 照常递增，只延迟 `m_changed` 触发）；`EditorHistory::execute/undo/redo` 统一包一层 batch，`CompositeCommand` 与一次命令内的多次模型修改只产生一次 `DocumentChangedEvent`；`HierarchyViewModel::createChildEntity/moveToRoot` 显式批量。
- **Hierarchy 增量**：`rebuildSnapshot()` 改用 `UnorderedSet<UInt64>` 做父节点存在性判断（去掉 O(N²) 查找），并比较新旧快照，结构/名称未变时不再通知面板；`HierarchyPanel::refresh()` 改为按 uuid 复用已有 `QTreeWidgetItem` 的就地 diff 更新（文本、父子关系、顺序、展开、失效项深度优先清理），不再整树 `clear()` 重建。
- **Inspector 字段级更新**：`EditorJsonWidget::setValue()` 增加字段级刷新路径——标量（int/float/bool/string）、枚举、layer、实体引用、Vector、Color 在结构不变时只原位更新已有控件（`QSignalBlocker`），只有结构/类型变化或未支持的字段（资产引用、通用数组等）才回退 `rebuild()`；`InspectorPanel` 增量追加分支去掉整面板 `setUpdatesEnabled(false)`，`restoreViewState` 不再强制整面板 `update()`。
- **后端 reconcile 收敛**：用 `UnorderedMap`/`UnorderedSet` 去掉 reconcile 的线性查找和删除扫描；层级未变化（含 Tilemap `layer_order` 比较）时跳过 `rebuildHierarchy()`；移除每次 reconcile 的 INFO 日志。
- **明确不做**：P0 不限制/节流引擎 tick（保持全速），线程解耦见 §3.3.4。

### 3.3.3 P1 待做（性能数据流与体验）

1. **后端增量同步**：把 `notifyDocumentChanged()` 的整份文档 JSON 改为命令级增量 patch（或脏实体集合 + 组件级 diff），只同步变化实体/组件；`reconcileScene` 只对变化组件做 `readJson`/`markDirty`。需要重点验证外部脚本/Play 改动不会被跳过。
2. **Inspector 折叠懒建**：`CollapsibleSection` 折叠态不构建 `EditorJsonWidget` body，首次展开时再建（注意折叠期间模型值变化在展开时取最新值）；大数据量组件/多选场景收益明显。
3. **同步查询异步化/缓存**：`listNativeComponentTypes`、`getNativeComponentDefault`、`inspectComponent`、`getCustomInspectorUI`、`queryTilemapState`、`queryAssetThumbnail`、`queryRenderSettings` 等目前是 UI 同步调用后端，迁移为项目打开/脚本重载时缓存或带 request-id 的异步响应（线程模型的前置条件）。
4. **QSS 开销收敛**：收窄/去掉宽泛后代与属性选择器，减少动态 `unpolish/polish`；必要时按面板拆分样式作用域；减少 Inspector/Hierarchy 动态控件的样式重复计算。
5. **定时器与事件过滤清理**：Inspector 200ms runtime 轮询仅在 Play 时启动；不可见面板停定时器；审查 `qApp` 级 `eventFilter`（EditorWindow、ThemeController、EditorDialog）在热路径上的开销。
6. **Profile 验证**：利用已有 `DO_PROFILE_SCOPE_CATEGORY` 埋点（sessionTick / reconcileScene / submitFrame 等）在大场景下做前后对比与回归基线。

### 3.3.4 目标线程模型（2026-12-25 定稿）

原则：**不是把 Qt 编辑器搬到子线程**（Qt GUI 必须在主线程），而是**把引擎逻辑/模拟搬到独立引擎线程，编辑器留在主线程**；渲染线程保持独立。这样引擎 tick 可以全速/按渲染节奏运行，不被人为限时，也不阻塞输入与重绘。

```
Qt 主线程（UI/编辑器）                 引擎线程                        渲染线程（已有）
控件/面板/ViewModel                  Application::stepFrame 循环
EditorDocumentModel/选择/历史   ──命令+文档patch──▶   World/Scene/脚本/音频/输入
                                ◀──事件+查询结果──    RuntimeBackend/相机/拾取
                                     ┊ 渲染提交
        ──HWND/视口 resize metrics──▶  └──────────▶ RenderThread
```

- **线程归属**
  - UI 主线程：全部 Qt 控件/面板、ViewModel、`EditorDocumentModel`、`EditorSelection`、`EditorHistory`、Controller。
  - 引擎线程：`SystemContext`/`Application` 循环、运行时 `World`/`Scene`、脚本运行时、音频、输入、相机/Gizmo 运行时状态、`RuntimeBackend` 及其 `m_reconciledDocument`。
  - 渲染线程：保持现有 `RenderThread`（提交队列 + 帧同步）。
- **跨线程只传值消息，不共享对象**
  - UI → 引擎：编辑命令、文档 patch、相机/选择/Gizmo 命令、视口 metrics、带 request-id 的查询；非阻塞入队。
  - 引擎 → UI：后端事件（拾取、`transform_changed`、脚本状态/诊断、Play 状态、`asset_references_missing` 等）、查询响应、Play 时运行时 Inspector 快照；经线程安全队列或 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 派发到主线程后再修改文档/控件。
  - **UI 不阻塞等引擎**（同步点应清零，场景加载/Play 快照用不可变副本双缓冲）；引擎不阻塞等 UI。
- **关键约束**
  - `EditorSession::handleBackendEvent` 中改文档/选择/历史的逻辑必须回主线程执行；引擎线程只产生事件消息。
  - `SceneSurface` 的 HWND、swapchain 创建/显示/销毁、QWidget 操作只能在主线程；引擎线程只按 `ViewportMetrics::sequence` 消费尺寸（现有 `submitViewportMetrics` 已验证该设计）。
  - 脚本桥（C#）里触达编辑器 UI/文档的调用改为投递到 UI 线程的请求，不得阻塞引擎 tick。
  - 关闭顺序：停引擎循环 → join 引擎线程 → 停止渲染线程 → 销毁 UI；`McpServer` 等既有线程独立管理。
- **实施顺序**
  1. 完成 §3.3.2/§3.3.3 的 P0/P1 数据流修复（线程化前必须，否则跨线程消息放大且 UI 仍卡）。
  2. 把 `EditorSession` 抽成消息边界（命令队列 + 事件队列 + 查询异步化），仍单线程每帧本地消费，行为等价。
  3. 把"消费命令队列 + `stepFrame` 循环"整体迁到独立引擎线程，并接入上述跨线程队列与关闭顺序。

---

## 附：主要证据索引

| 主题 | 关键文件 |
|---|---|
| 外壳/菜单/快捷键/布局 | `engine/src/editor/ui/shell/EditorWindow.cpp`、`EditorLayoutController.cpp`、`ProjectManagerWindow.cpp`、`engine/src/editor/services/EditorConfig.cpp`、`ui/common/ThemeController.cpp` |
| 工作区 / 双布局模式 | `ui/shell/EditorViewRegistry.{h,cpp}`、`ui/shell/EditorLayoutController.{h,cpp}`、`ui/shell/EditorWindow.cpp`、`ui/common/PanelStateStore.{h,cpp}`、`ui/common/DocumentRecovery.{h,cpp}`、`engine/external/qt-ads/src/{DockManager.h,DockAreaWidget.cpp,DockContainerWidget.cpp,DockWidget.cpp}` |
| Hierarchy | `ui/panels/HierarchyPanel.cpp`、`presentation/hierarchy/HierarchyViewModel.cpp`、`core/document/EditorDocument.h` |
| Scene View / Gizmo / Picking | `ui/shell/SceneSurface.cpp`、`scene/SceneGizmoController.cpp`、`backend/EditorCamera.cpp`、`backend/RuntimeBackendPicking.cpp`、`runtime/function/render/render_pipeline/passes/render_pick_pass.cpp` |
| Inspector / 属性 | `ui/panels/InspectorPanel.cpp`、`ui/inspector/EditorJsonWidget.cpp`、`presentation/inspector/InspectorViewModel.cpp`、`services/FieldAttributes.cpp`、`core/bridge/EditorTypes.h` |
| Project / 资产 / Prefab | `ui/panels/ProjectPanel.cpp`、`presentation/project/ProjectViewModel.cpp`、`services/AssetDatabase.cpp`、`services/AssetFileOperations.cpp`、`services/PrefabService.cpp`、`runtime/resource/asset/asset_manager.cpp` |
| 文档 / 历史 / 调试 | `core/document/EditorDocumentModel.h`、`core/document/EditorDocumentSerializer.cpp`、`core/EditorSession.cpp`、`core/history/EditorHistory.cpp`、`core/console/CommandRegistry.cpp`、`ui/panels/ConsolePanel.cpp` |
| 内容工具运行时支撑 | `runtime/function/animation/anim2d_clip.h`、`animator_controller.h`、`world/systems/animator_run_sys.cpp`、`runtime/function/render/material/material_system.cpp`、`runtime/resource/asset/types/particle_effect_asset.h`、`world/systems/particle_run_sys.cpp`、`runtime/function/ui/*`、`runtime/core/meta/component_db.cpp` |
