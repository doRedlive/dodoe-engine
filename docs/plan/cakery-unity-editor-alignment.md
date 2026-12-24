# Cakery 编辑器对齐 Unity 编辑体验：差距评估与需求判定

状态：评估基线（只读源码核对，未编译/运行验证）
日期：2026-12-24
范围：`engine/src/editor/`（当前目录结构为 `app/ backend/ core/ presentation/ scene/ services/ ui/`）、`engine/src/runtime/` 中与编辑器相关的能力、`engine/res/editor/`

> 说明：
> - [cakery-modify.md](cakery-modify.md)、[cakery-editor-followups.md](cakery-editor-followups.md)、[cakery-qt-architecture.md](../reference/editor/cakery-qt-architecture.md) 中部分结论已过时（目录还写着 `cakery/`，部分 P0 已修复），本文以当前源码为准。
> - 本文分两部分：**第一部分**是当前编辑器逐领域的现状差距评估；**第二部分**是站在“Unity 编辑器由哪些编辑工作面组成”的高度，判断 DodoeEngine 需要做什么、先补运行时再做、明确不做。
> - 工作区的停靠 / 隐藏 / 最大化 / Tab 组织方式（UE5 式交互）单独成文：[cakery-workspace-tab-system.md](cakery-workspace-tab-system.md)。**结论：保留 Qt + Qt Advanced Docking System，不迁 ImGui；视觉沿用现有“吸血鬼紫 + 圆角面板”风格，只借 UE5 的工作区操作逻辑。**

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
| 外壳/菜单/布局/主题 | ~55% | 结构在，配置驱动与偏好体系缺位 |
| Hierarchy | ~65% | 树/重挂/多选/搜索有了，Prefab 标记、隐藏锁定、类型过滤缺 |
| Scene View | ~55% | 相机/Gizmo/点选可用，无显示开关、无创建、无框选 |
| Inspector | ~50% | 标量/向量/颜色/资源引用可用，复杂类型与元数据体系缺 |
| Project/资产 | ~50% | 基础浏览操作完整，Create/缩略图/依赖/导入设置粗糙 |
| Prefab | ~15% | 只有实例化 + 导出，Override/编辑模式/变体全无 |
| Play/调试 | ~35% | 无 Game View/Step/Restart，面板侧无 Play 保护 |
| 脚本工作流 | ~45% | 真编译真热重载，但无诊断回流、无调试器 |
| 文档/可靠性 | ~50% | 单文档、无自动保存/崩溃恢复/版本迁移 |
| 构建/设置/扩展 | ~15% | 无 Build、设置只有两页裸 JSON、插件协议缺 |
| 内容制作工具（材质/动画/粒子/UI…） | ~5% | 仅 Tilemap 成熟，其余几乎为零 |

## 1.2 逐领域现状

### 1.2.1 应用外壳与整体编辑体验

**已有**：硬编码菜单（File/Edit/Runtime/Settings/Tools/Window）、Play/Pause/Stop 工具栏、ADS 停靠 13 个面板、布局单文件持久化（`_workspace_v2.state`）、3 套主题、中英翻译、自绘无边框窗口、dirty 星号、关闭确认、项目选择器（最近/新建/模板卡/导入）。

**关键缺失**：

- **配置体系是死代码**：`EditorConfig::menusJson()/panelsJson()/layoutJson()/shortcut()` 零调用方（`services/EditorConfig.cpp:29-96`）；`editor.json` 中 `autoSaveIntervalSec/gridSnap/showGizmos` 无读取。菜单与快捷键全部硬编码在 `ui/shell/EditorWindow.cpp:237-434`。
- **菜单结构不完整**：缺 `GameObject`、`Component`、`Assets`、`View`、`Help/About`；`Edit` 只有 Undo/Redo；`File` 无 New Scene / Recent Scenes。
- **Undo/Redo 菜单不显示命令名**：静态 `tr("Undo")`（`EditorWindow.cpp:307-313`），而 `EditorHistory::undoLabel()/redoLabel()` 已存在未使用。
- 无 **Command Palette / 全局搜索**；`CommandRegistry` 只服务 AI/MCP，对人不可见。
- 无快捷键重绑定 UI、无冲突检测。
- **无多布局预设/切换**：只有一个全局布局文件，按应用名而非项目保存，仅 `closeEvent` 写入，崩溃即丢。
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

- **没有独立 Game View**：只有一个 `RenderViewTarget`，Play 是把 Scene 视口相机换成 0 号相机（`RuntimeBackend.cpp:1917-1919`）；无分辨率/比例锁定、无 Stats overlay 扩展。
- **Gizmo 无 Local/World、无 Pivot/Center、无屏幕空间缩放手柄、无中心缩放方块**：轴恒为世界轴（`SceneGizmoController.cpp:33-35`），手柄恒在实体原点；吸附步长 UI 无入口（仅脚本桥）。
- **视口内无创建能力**：右键菜单只有 Frame/四工具/2D（`SceneSurface.cpp:197-219`）；`CreateEntityCommand` 只能建空对象，无基元。
- **视口内键盘命令极少**：仅 Q/W/E/R/F/Esc；Delete/Ctrl+D/Ctrl+C/V 只在 Hierarchy 焦点有效。
- 无框选橡皮筋、无穿透/重叠循环选择（Alt+click）、无双击聚焦、无子网格选择。
- **没有任何显示开关**：网格常开不可关、无 Gizmos/图标/线框/碰撞/光照/相机遮挡开关、无 View 菜单；图标 billboard 未实现；右下角只有不可关的 FPS 标签。
- 相机能力窄：无 3D 正交/透视切换（FOV 固定 60）、无相机速度 UI/书签、无多视图。
- **Play 保护不完整**：`canEditDocument()` 不检查 `playState`（`EditorSession.cpp:631-635`），Inspector 等面板在 Play 期间仍可改文档；无 Step/Restart；无 Enter Play Mode Options。
- 场景打开不恢复相机/2D 模式/展开状态。
- 渲染侧 `picking_backend.cpp`、`DebugDraw::Flush()` 是死代码/空实现，与实际 picking 路径（`render_pick_pass`）并存，容易误导后续开发。

### 1.2.4 Inspector 与属性系统

**已有**：native（C++ 反射 `TypeMeta`）+ managed（C# 元数据 JSON）双来源；组件按类型缓存元数据；数值 scrub、bool、枚举下拉、颜色、Vector2/3/4、资产引用（拖入 + Picker + Missing + 内联缩略图）、嵌套 struct、`tag`/`layer`/`mask` 特例；Add Component 搜索分组、Remove、Copy/Paste Component（内存）、Reset、Move Up/Down；资源检视（预览图/Import Settings/技术详情）；拖拽交互合并 Undo；C# `[CustomEditor]` 远端 UI 树。

**关键缺失**：

- **多选无 Mixed Value**：全显示主对象值，修改即覆盖（`mixed` 仅出现在 layer 字段一处）。多选时非 common 的 managed 组件还会错误显示。
- **复杂类型不可编辑**：数组/List（对象数组、字符串数组、`points` 等）退化为只读文本；字典不能增删 key；无 Curve/Gradient；无多行文本；无通用 flags；枚举存字符串时退化 QLineEdit（`EditorJsonWidget.cpp:838-869`）。
- **场景对象引用字段完全缺失**：`target_entity`/`parent_uuid` 是手填数字的整数 spin，无 drag/picker/ping。
- **组件清单硬编码 23 项**（`InspectorViewModel.cpp:23-94`），未用组件注册表 `ComponentDB`（约 40 个组件，`component_db.cpp:189-229`）：3D Rigidbody、MeshRenderer、球/胶囊碰撞体、AudioSource/Listener、Spot/Directional/SkyLight、Decal、Foliage、InstancedMesh、UIDocument、Lua/Python 等**无法添加**；反而 Inspector 模板里的 5 个 Joint2D 在 ComponentDB 中**未注册**。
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

**关键缺失**：**多文档/多场景完全缺失**（单 `EditorDocument`、单 `EditorSelection`、单 `EditorHistory`，`EditorDocumentModel.h:58-62`、`EditorSession.h:189-192`，打开新场景直接清空选择与历史 `EditorSession.cpp:210-211`）；无自动保存、崩溃恢复、保留备份、文件版本号与迁移；新建场景只写文件不切换；资产操作不在 Undo；History 面板无点击跳转、无只读/锁定；`EditHistory` 事务/检查点/回滚无 UI；无 undo/redo 数量上限；测试仅覆盖命令/文档/TileCoord 3 个无头文件，UI/Presenter、脚本编译热重载、Gizmo 合并、崩溃恢复无回归测试。

### 1.2.8 脚本、设置、构建、扩展

- **脚本**（亮点但体验薄）：多标签编辑器、高亮、括号/缩进、查找替换、符号大纲、轻量 go-to-definition、Ctrl+滚轮缩放、QCompleter 补全、**真实 `dotnet build` + 热重载状态机**、Play 期延迟构建。缺失：**编译错误不回显**（`CreateProcessA` 无 stdout 管道，`platform_tool_win_impl.cpp:125-161`，失败只落 engine.log）；无 Error List/波浪线/行号跳转；无断点/调试器/签名提示/格式化/折叠；新脚本不自动挂载、不查重名。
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
| 改完脚本保存，编译错误红条 + 跳行 | 仅状态条 “Update failed (Console)”，错误在 engine.log 无行号 |
| 删/改资产后 Ctrl+Z | 不撤销，删除永久 |
| 双击 Prefab 进入编辑模式；实例 Override 加粗/蓝线/Revert/Apply | 全无 |
| 点 Play 切到 Game 窗口、单步、重开 | 同一 Scene 视口切相机；无 Step/Restart |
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

### 动画编辑（Animation / Animator）

- **Unity 体验**：Animation 窗口是时间轴；Animator 窗口是节点状态机（拖状态、连线过渡、Inspector 配条件/Exit Time/过渡时长、参数列表、Play 高亮当前状态）。
- **Dodoe 现状**：数据模型和播放都已完成——`Anim2DClip`（帧、duration、events、loop）、`AnimatorController`（float/int/bool/trigger 参数、state、transition+conditions+exit_time+duration、default state）、`AnimatorRunSystem` 跑帧步进/循环/事件/条件过渡/trigger 清零/3D 蒙皮采样。**缺的只有编辑器 UI**。运行时缺口：`transition.duration` 是空字段（硬切无混合）；无 AnyState/层/BlendTree/IK/Root Motion；3D 关键帧只有线性+slerp。
- **需要做的**：
  - **Animator 状态机编辑器**（P1 首批）：节点画布（可复用 `WorkflowGraphView` 的 QGraphicsView 基建但重做节点/端口/连线语义）、过渡条件编辑、参数表、默认状态、clip 选择、状态机内预览；写回 `.doanim`；Undo。
  - **2D 逐帧动画时间轴**（P1）：帧时序/循环/帧率、事件标记、Sprite 拖入、时间标尺 scrub、预览同步高亮当前帧；与 Animator 状态机打通。
  - **3D 动画检视**（P2，只读优先）：通道列表 + 时间轴 + 事件 + 播放预览。
  - **不做** BlendTree、Avatar/Mask、Layer 混合、Timeline。

### 粒子编辑（Particle）

- **现状**：`.dopfx` 强类型模型完整（多发射器、shape、bursts、lifetime/speed/size/rotation、gravity/drag、单平面碰撞、color/size over life、事件、sprite/mesh/trail）、CPU 播放完整（含 stats）；GPU 后端直接拒绝（`particle_run_sys.cpp:295-298`）；无 `ParticleModuleRegistry`（plan 中的规划项）。
- **需要做的**：粒子资源专用编辑器（模块折叠表单 + **曲线/渐变编辑控件** + 发射器列表 + 视口/预览区实时播放控制 + 即时生效 + Undo）；可先用反射字段分组，不必等 registry。GPU 后端不做 UI。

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
- **决策**：保留 Qt + ADS，不迁移 ImGui；视觉基线保持现有吸血鬼紫（`#191a21` 系底 + `#bd93f9` 强调）与圆角面板（9px/6px/18px 工具栏圆角），**只借 UE5 的交互逻辑，不抄其皮肤**。
- 与下文的资产编辑器注册表合并为同一个 `EditorViewRegistry`：`AssetEditor` 作为 `kind=Document` 的 Tab 视图注册，`home=MainStack`。

### 2.4.2 资产编辑器与预览

材质预览球、粒子预览、动画预览、音频波形、Sprite 切片预览都依赖同一个当前缺失的机制：**“按资产类型的自定义编辑器注册表 + 统一的资源预览/编辑区”**。Unity 里是 `AssetType → 专属 Inspector/Preview`；Cakery 现在所有资产走 `EditorJsonWidget`，没有任何 `AssetType` 判别分支。建议作为 P1 前置任务：

1. **资产专属编辑器机制**：`AssetEditorRegistry`（AssetType → 专用 Inspector/编辑器组件），Material/Anim/Particle/UI/Tilemap 各自注册；无注册者回退到反射 JSON 面板（保底，不作为主流）。
2. **Preview 区域**：Inspector 底部或资产编辑器 Tab 内的预览分区，基于 `RenderViewTarget` 离屏渲染；材质预览球、粒子/动画/UI/Sprite 预览共用。**多文档模型**是其隔离编辑的前提。
3. **运行时必须同步补的短板**：
   - 材质模板扩到常用集 + 标量/颜色参数定义 + Shader 热重载；
   - `ComponentDB` 注册 Joint2D（现编辑器模板有、运行时未注册：`component_db.cpp:189-229` vs `InspectorViewModel.cpp:64-82`）；Inspector 组件清单改从 `ComponentDB` 动态枚举（34 个可添加组件里约一半 UI 加不了）；
   - 2D 物理调试绘制入口（3D 有 `setDebugDraw`，2D 无）。
4. **属性系统元数据 + 数组/对象引用/mixed**：目前价值被低估——动画关键帧、粒子曲线、材质参数、数组等所有专用编辑器都会撞上它，优先级高于“面板补按钮”。
5. **编译/诊断回流**：粒子、材质、shader、脚本都依赖“错误能回到编辑器”。

---

# 第三部分：落地路线

## 3.1 优先级

**Phase 0（底气：模型与机制）**

1. 多文档/场景标签模型（文档/选择/历史按文档隔离），为 Prefab Mode 与资产隔离编辑铺路。
2. **Workspace / Tab 系统**：View 注册表 + Main Stack 文档 Tab（Scene 与内容编辑器同组）+ 面板隐藏/自动隐藏边缘条 + 最大化/还原 + 命名布局预设与容错持久化；保留现有紫色圆角视觉（见 [cakery-workspace-tab-system.md](cakery-workspace-tab-system.md)）。
3. `AssetEditorRegistry` + Preview 区域（资产编辑器注册为 Main Stack 的 Document Tab）。
4. Inspector 数组/对象引用/mixed；组件清单改由 `ComponentDB` 枚举；Joint2D 注册。
5. 材质模板补齐 + Shader 热重载。
6. 资产操作命令化（重命名/移动/删除/复制进 Undo）+ 回收站 + 文件夹操作。

**Phase 1（核心内容制作工具，按运行时已支撑程度排序）**

1. **Animator 状态机编辑器 + 2D 动画时间轴**（运行时已就绪，收益最大）。
2. **Material 专用编辑器 + 预览球**。
3. **粒子编辑器 + 曲线/渐变 + 预览**。
4. **Prefab Mode + Override 高亮/Apply/Revert**。
5. **Sprite 切片/Pivot 导入设置**。
6. 独立 Game View + Step/Restart + 面板侧 Play 编辑保护。
7. 脚本编译诊断回流（捕获 `dotnet build` 输出 → Console + Error List + 行号跳转）。
8. Create 体系：场景右键/GameObject 菜单 + 基元。

**Phase 2（体验与工程化）**

1. 属性元数据体系升级（Label/Group/Header/Space/按轴 Range/验证；C# Range/Tooltip）；对象头补 Active/Tag/Layer/Static；组件开关/拖拽排序/折叠持久化。
2. 视口体验：框选+穿透、Local/World、Pivot/Center、屏幕空间缩放、显示开关/View 菜单、视口内完整键盘命令、双击聚焦、Gizmo 吸附步长 UI。
3. 配置驱动菜单/快捷键 + Preferences 页 + Command Palette；动态 Undo 文本（多布局预设归入 Workspace/Tab 系统）。
4. 文档可靠性：自动保存/崩溃恢复/版本号迁移/保留备份；Console 完整化（堆栈/跳转/条数/3 类计数/级别开关/Collapse/命令输入）。
5. Project 面板：Create 菜单补全、按类型 Import Settings、搜索语法/排序/缩放/面包屑、异步缩略图、依赖/Used By。
6. UI 设计器（跟随 `runtime-ui-framework`）、3D 动画只读时间轴、音频 Source 试听/波形、物理碰撞体可视化、Build Settings 面板。

**Phase 3（专业级，按需）**

Profiler/内存/Frame Debugger（Tracy 集成）、插件/扩展协议、Asset Labels/Collections、Addressables、VCS 集成、编辑器自动化测试（Presenter/ViewModel 单测 + 打开真实项目 e2e + 命令回放）。

## 3.2 顺带清理的“隐形坑”

- `EditorConfig` 的菜单/面板/布局/快捷键接口与 `editor.json` 的 `autoSaveIntervalSec/gridSnap/showGizmos`：要么接入，要么删掉。
- `inspectors.json` 的 `TransformComponent.internalId Hidden` 是空操作；`FieldAttributes` 默认表只有 5 条。
- `ProjectManagerWindow` 的 `onOpenProject/onScanFolder/onRefresh/onShowInExplorer` 未连接。
- `RT/service/editor/picking_backend.*` 无人调用且 `ReadObjectIdBuffer` 返回空；`DebugDraw::Flush()` 空实现——与实际 picking 路径并存会误导后续开发。
- `WorkflowPanel` 是审计/回放工具而非节点式脚本编辑器，文档中应明确命名与定位。
- 建议同步更新 `docs/reference/editor/cakery-qt-architecture.md` 与 `docs/plan/cakery-editor-followups.md` 的目录与已完成项。

---

## 附：主要证据索引

| 主题 | 关键文件 |
|---|---|
| 外壳/菜单/快捷键/布局 | `engine/src/editor/ui/shell/EditorWindow.cpp`、`EditorLayoutController.cpp`、`ProjectManagerWindow.cpp`、`engine/src/editor/services/EditorConfig.cpp`、`ui/common/ThemeController.cpp` |
| Hierarchy | `ui/panels/HierarchyPanel.cpp`、`presentation/hierarchy/HierarchyViewModel.cpp`、`core/document/EditorDocument.h` |
| Scene View / Gizmo / Picking | `ui/shell/SceneSurface.cpp`、`scene/SceneGizmoController.cpp`、`backend/EditorCamera.cpp`、`backend/RuntimeBackendPicking.cpp`、`runtime/function/render/render_pipeline/passes/render_pick_pass.cpp` |
| Inspector / 属性 | `ui/panels/InspectorPanel.cpp`、`ui/inspector/EditorJsonWidget.cpp`、`presentation/inspector/InspectorViewModel.cpp`、`services/FieldAttributes.cpp`、`core/bridge/EditorTypes.h` |
| Project / 资产 / Prefab | `ui/panels/ProjectPanel.cpp`、`presentation/project/ProjectViewModel.cpp`、`services/AssetDatabase.cpp`、`services/AssetFileOperations.cpp`、`services/PrefabService.cpp`、`runtime/resource/asset/asset_manager.cpp` |
| 文档 / 历史 / 调试 | `core/document/EditorDocumentModel.h`、`core/document/EditorDocumentSerializer.cpp`、`core/EditorSession.cpp`、`core/history/EditorHistory.cpp`、`core/console/CommandRegistry.cpp`、`ui/panels/ConsolePanel.cpp` |
| 内容工具运行时支撑 | `runtime/function/animation/anim2d_clip.h`、`animator_controller.h`、`world/systems/animator_run_sys.cpp`、`runtime/function/render/material/material_system.cpp`、`runtime/resource/asset/types/particle_effect_asset.h`、`world/systems/particle_run_sys.cpp`、`runtime/function/ui/*`、`runtime/core/meta/component_db.cpp` |
