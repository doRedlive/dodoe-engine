# Cakery Workspace / Tab 系统规格（UE5 式工作区交互，保留现有视觉风格）

状态：第一版已落地（2026-12-24；见文末 §9 实现状态）；2026-12-25 补充 §4.1“双布局模式”（Classic / Collapsible）
日期：2026-12-25（初版 2026-12-24）
范围：`engine/src/editor/ui/shell/`、`engine/src/editor/ui/panels/`、`engine/src/editor/ui/common/`、`engine/src/editor/core/application/`、`engine/src/editor/presentation/`、`engine/res/editor/themes/`、`engine/res/editor/config/`

相关文档：[cakery-unity-editor-alignment.md](cakery-unity-editor-alignment.md)（差距评估与需求判定）、[cakery-editor-followups.md](cakery-editor-followups.md)、[dodoe-prefab-system.md](dodoe-prefab-system.md)

> 一句话：把 Cakery 从“固定布局的 13 个面板”升级为 **UE5 式可注册、可停靠、可隐藏、可最大化、按 Tab 组织的工作区系统**，中心 Tab 栈同时承载 Scene 与所有内容编辑器。**借的是 UE5 的操作逻辑，不是它的配色与皮肤**；视觉继续沿用当前“吸血鬼紫 + 圆角面板”的 Cakery 风格。

---

## 1. 目标与非目标

**目标**

- 打开任意编辑器页面（Scene、Prefab Stage、Material、Animator、Particle、UI、Script……）默认作为 **Tab 停靠进与 Scene 相同的主 Tab 栈**，而不是弹窗或新建平级 Dock。
- 辅助面板（Hierarchy、Inspector、Project、Console 等）可停靠在任意边、叠成 Tab 组、拖出浮动再拖回、可隐藏/自动隐藏、可从 Window 菜单恢复原位置。
- 任意 Tab/面板可最大化与还原；最大化是几何覆盖，不改变 Dock 树与隐藏状态。
- 整个工作区（Dock 树、尺寸、可见/隐藏、最大化、Tab 顺序）可保存为命名布局预设、切换、重置、按项目恢复。
- 保持现有视觉风格与主题体系，不引入新 UI 框架。
- 提供两种可切换的**布局模式**（§4.1）：`classic`（Unity 式：面板常驻、无面板级折叠/边缘条，默认）与 `collapsible`（UE 式：面板可收起为边缘条）；切换即时生效、不重启、不丢面板状态。

**非目标**

- 不迁移到 ImGui，不更换 Qt/ADS。结论依据：本编辑器的高频工作面（动态 Inspector 表单、C# 文本编辑、资产网格、输入法/中文、本地化、无障碍、停靠布局）是 retained-mode 的强项；Dear ImGui 更适合视口内叠加层与运行时调试工具（可另铺），Unity（UIElements）、Unreal（Slate）、Godot（Control）也不用 Dear ImGui 做编辑器外壳。ImGui 可在后续单独作为 Scene/Game 视口内的 HUD、Gizmo 读数、Stats 与 Play 调试层引入，不替换本规格。
- 不照搬 UE5 的方角/灰色皮肤；不改变现有紫色 + 圆角设计语言。
- 本文不实现具体内容编辑器（材质/动画/粒子等），只定义它们接入工作区的契约。
- 不做多进程/多主窗口；浮动窗仍属同一进程同一 DockManager。

---

## 2. 视觉基线（保留，不随工作区改造变化）

工作区交互改造 **不得改变** 现有外观语言。新增控件必须复用以下既有设计 token（来源 `engine/res/editor/themes/cakery-workspace.qss`、`cakery-color.qss`、`cakery-common.qss`、`cakery-dark.qss`）：

| 类别 | 既有值（保留） |
|---|---|
| 基底/画布 | `#191a21`（工作区底）、`#21222c`（面板/标题栏/树列表底）、`#242424`（基线 QWidget 底） |
| 卡片/抬升 | `#282a36`、`#262833`（Inspector 分区卡）、`#2b2d39`（分区头/工具栏）、`#2d2f3b`（输入框） |
| 交互 | hover `#343746`、选中/边框 `#44475a`、弱化文字 `#6272a4`、次级文字 `#9b9db4`/`#a9abbd`、主文字 `#f8f8f2` |
| 强调色（吸血鬼紫） | `#bd93f9`（焦点边框、选中、主按钮、Tab 高亮、hover 描边），悬停 `#d6b7ff` |
| 语义色 | 轴色 `#ff5555` / `#50fa7b` / `#8be9fd`；运行按钮 `#50fa7b` / `#f1fa8c` / `#ff79c6` |
| 圆角 | 面板卡 `9px`（`#inspectorSection`）、头部/菜单/弹出/输入 `6px`（部分输入 `5px`）、小标签 `3px`、工具栏底部 `18px` 大圆角、滚动条/树项 `6px` |
| 字体 | `Segoe UI / Microsoft YaHei UI` 12px 基准；小标签 11px；等宽 `Consolas`（场景名 11px、轴标签 10px） |
| 主题文件结构 | `cakery-dark.qss`（基线布局/几何）+ `cakery-color.qss`（纯配色覆盖）+ `cakery-workspace.qss`（工作区密集特化）+ `cakery-common.qss`（公共表单/菜单/弹出）+ `cakery-light.qss`（亮色覆盖，待补全） |

**规则**

1. 新原语（见 §5.5）通过 `setObjectName()` / 动态属性 + QSS 取样式，沿用 `ThemeController::apply` 的拼接顺序；**禁止在控件内散落 `setStyleSheet()`**。
2. 新原语不得引入方角或新配色；如需新的语义色，先加进主题文件并以“主题 token”方式引用。
3. 亮色主题修复时把 `cakery-workspace.qss` 的规则同步纳入（当前 `ThemeController.cpp:77-82` 在亮色下跳过了 workspace 样式），但**暗色紫色圆角是默认与基准**。
4. Tab 头、边缘隐藏条、面板标题按钮、最大化的浮动覆盖层也必须是圆角紫色风格（不是 ADS/Qt 默认外观）。

### 2.1 工具栏分组与状态 token（2026-12-25 补充）

工具栏改为 Unity/UE 式分组后，新增原语与 token（样式落点 `cakery-workspace.qss`，亮色对应覆盖在 `cakery-light.qss`）：

| 原语 | 属性/选择器 | 规格 |
|---|---|---|
| 分组容器 | `QWidget#toolbarGroup` | `#21222c` 底、`1px #343746` 描边、`7px` 圆角；主工具栏内按钮 `28×28`、icon `16px` |
| 组内按钮 | `QToolButton#toolbarToolButton` / `#runtimeToolButton` | 默认透明；hover `#343746` + `#44475a`；checked `#44475a` + `#bd93f9`；工具语义色沿用 translate `#8be9fd` / rotate `#ff79c6` / scale `#ffb86c` |
| 组间分隔 | `QWidget#toolbarSeparator` | `1px × 18px`、`#44475a` |
| 下拉按钮 | `QToolButton#toolbarMenuButton` / `#workspaceToolbarButton` | `28×28`，`InstantPopup`，hover `#343746` |
| 视口栏 | `QWidget#sceneToolbar` + 组内 `#toolbarGroup` | 底 `#21222c`、`border-bottom 1px #343746`；组底 `#282a36`；只保留视图开关（2D / Frame Selected）与场景名 |
| Play 状态 | `#sceneViewportHost[playState]` / `#gameViewportHost[playState]` | `playing` → `2px #50fa7b`；`paused` → `2px #f1fa8c`；`edit` → 无边框 |

说明：暗色（`cakery-dark` / `cakery-color`）由 `cakery-workspace.qss` 提供上述样式；亮色目前不加载 workspace 样式，因此同一组规则在 `cakery-light.qss` 中以浅色 token 重复定义，避免亮色工具栏失去分组外观。亮色下完整纳入 workspace 样式仍待后续专门一轮处理。

---

## 3. 术语与状态模型

| 概念 | 定义 |
|---|---|
| **View（视图）** | 可被打开的最小单位。声明稳定 `viewId`（如 `scene`、`hierarchy`、`asset.material`、`asset.prefab`、`asset.animator`、`asset.particle`）、标题、图标、类型（Tool / Document / Stage）、单例还是按资产多例、默认停靠位（home）、工厂、dirty 来源、关闭策略 |
| **Main Stack（中心 Tab 栈）** | 主工作区 Tab 组。Scene 与所有编辑器页面（Prefab Stage、材质、动画、粒子、UI、Script、资产编辑）默认叠放于此，以 Tab 切换 |
| **Tool Dock（辅助工具坞）** | 围绕 Main Stack 的工具面板：Hierarchy/Outliner（左）、Inspector/Details（右）、Console/Project（底）、History/Workflow/Tile 系列等 |
| **DockLayout（布局树）** | 分裂区（左/右/底/中心）+ Tab 组 + Tab 顺序 + 区域尺寸 + 隐藏/自动隐藏 + 最大化状态；可整体序列化为布局预设 |
| **Hidden / Auto-hide（隐藏）** | 面板仍在 Dock 树中、保留停靠位与尺寸，只是不可见；可从边缘条、Window 菜单、快捷键恢复。**隐藏不销毁 View 状态** |
| **Auto-hide Edge（边缘条）** | 自动隐藏的面板在左/右/底边收成一条可点击的竖条/横条（图标 + 竖排标题）；点击弹层展开，pin 后恢复常驻 |
| **Maximize（最大化）** | 临时几何覆盖：当前聚焦 Tab 占满整个 Workbench，其他 Dock 区不绘制；Dock 树与隐藏状态保持不变；退出后完全还原 |

状态分层（互不污染）：

| 层 | 内容 | 存储位置/键 |
|---|---|---|
| L1 工作区布局 | Dock 树、尺寸、Tab 顺序、隐藏/自动隐藏、最大化 Tab、布局模式 `layoutMode`（`classic` / `collapsible`） | 用户+项目级布局文件（支持命名预设、版本号） |
| L2 面板内分区展开状态 | Inspector 组件/类别折叠、Project 过滤区、自定义面板 section | 按面板类型（必要时叠加实体/资产 uuid）；当前 Inspector 的“按索引内存记忆”改为按 uuid 持久化 |
| L3 树节点展开 | Hierarchy、Project 目录树 | 按场景 / 按项目 |
| L4 文档列表（可选） | 上次打开的内容编辑器 Tab | 会话恢复开关控制；默认不恢复或只恢复场景 |

---

## 4. 交互规则（规范条款）

- **W1 打开（Open）**：统一入口 `openView(viewId, args)` / `openAssetEditor(assetId)`。
  - 若该视图（或该资产的编辑器）已打开：激活/切到已有 Tab（必要时展开其所在 Dock、取消隐藏；若当前处于最大化模式则切换最大化的 Tab 而不退出最大化）。
  - 若未打开：按 View 的 home 创建并停靠，不弹新窗口、不新建平级 Dock。
- **W2 默认停靠**：Document/Stage 型 View 默认落入 **Main Stack**（与 Scene 同组 Tab）；Tool 型 View 默认落入注册的 home 区（左/右/底/主栈）。首次打开没有 Main Stack 时创建之。
- **W3 单例与文档型**：
  - Tool 型：单例，重复 `openView` 即聚焦。
  - Document 型：以 `(viewType, assetId)` 唯一；重复双击同一 `.mat` 只聚焦已有 Tab，不重复开。
  - Stage 型（如 Prefab Stage）：单例或按资产唯一，独立文档快照。
- **W4 打开内容编辑器不改布局**：打开 Material/Animator 等只是 Main Stack 多一个 Tab；不改变侧边停靠、尺寸、隐藏状态。
- **W5 关闭（Close）**：Tab 头关闭按钮 / 右键 Close / `Ctrl+W`。
  - 关闭 Tool 面板：从 Dock 树移除，但记住其上次 home 与尺寸；下次打开回原位。
  - 关闭 Document Tab：若有 dirty，走未保存确认（Save/Discard/Cancel）；确认后卸载文档（按文档模型策略）。
  - 关闭最后一个 Main Tab 的行为：不允许 Main Stack 为空（自动回到 Scene），或关闭最后一个 document 后激活 Scene Tab——实现时二选一并写测试。
- **W6 隐藏/展开（Hide / Auto-hide）**：
  - 每个工具面板标题/头按钮提供“收起/自动隐藏”与“关闭”；`Window` 菜单提供显隐勾选。
  - 隐藏态 a) 自动隐藏：收起为边缘条，点击/悬停展开为浮层（不推挤其他区域），pin 后恢复常驻 Dock；b) 普通隐藏：从工作区消失，保留 home 记忆，恢复时回到原停靠区、原尺寸、原 Tab 顺序。
  - 面板隐藏期间内部状态（树展开、搜索关键字、滚动、选择）保留；不得因为隐藏而重建 ViewModel。
- **W7 最大化/还原（Maximize / Restore）**：
  - 作用于当前焦点 Tab（默认 Scene）；最大化时隐藏其他 Dock 区与边缘条，保留主工具栏/标题栏；
  - 退出最大化完全还原之前的 Dock 树几何、尺寸、隐藏状态与 Tab 序列；
  - 同一时间最多一个最大化目标；支持快捷键（默认 `F11` 留给全屏，候选 `Ctrl+Shift+Space`，可配置）与 Tab 右键菜单 / 面板头按钮。
- **W8 组合不变式（正交性，验收重点）**：
  - `隐藏(P)` 与 `最大化(Q)` 相互独立、可同时成立；
  - 合法场景示例：**Scene 最大化 + Hierarchy 停靠在左侧且处于隐藏**；退出最大化后 Hierarchy 仍在左侧、仍然隐藏、尺寸与之前一致；
  - 最大化期间隐藏/恢复某面板也允许，退出最大化时按最新隐藏状态还原；
  - 切换布局预设时，以该预设快照的隐藏/最大化状态为准。
- **W9 拖拽与停靠**：Tab 可组内换序、拖到其它区吸附、叠成 Tab 组、拖出成浮动窗、从浮动窗拖回；空 Dock 区自动坍塌；浮动窗保留圆角紫色边框与自绘标题栏；关闭浮动窗按 W5 语义（区分“关闭”与“停靠回原位”）。
- **W10 Tab 头语义**：图标 + 标题 + dirty 星号 + 关闭按钮（hover 才显）；右键菜单：`Maximize / Restore`、`Dock in Place`、`Close`、`Close Others`、`Close All`；中键关闭；标题过长省略并给 tooltip；激活 Tab 高亮（现 `ads--CDockWidgetTab[activeTab="true"]` 样式）。
- **W11 布局预设与恢复**：
  - `Window > Layout` 菜单（或工具栏布局下拉）：`Default Layout`、用户命名的 `Save Layout As...`、切换、`Reset Layout`；
  - 预设保存 L1 工作区布局（面板位置/尺寸/可见性/隐藏/最大化/Tab 顺序），不保存文档内容与 L2/L3 状态；
  - 启动恢复“上次会话布局”优先，其次默认；布局文件带版本号；写入原子化 + 变更防抖 + 非正常退出也能恢复（不再仅在 `closeEvent` 写盘）；
  - 未知 view / 损坏文件：跳过未知项或回退默认布局，并在 Console 给警告，不崩溃。
- **W12 Window 菜单规范**：按 Tool / Document Editors / Layouts 分组列出所有注册的 View；Tool 用勾选项反映显示/隐藏；新增“锁定布局（Lock Layout）”可选项。
- **W13 边缘条**：自动隐藏的面板固定在左/右/底边栏上，带图标和竖排标题；点击弹出浮层，pin 后恢复常驻；多个自动隐藏项并列显示。
- **W14 键盘与焦点**：`Ctrl+W` 关闭当前 Tab；`Ctrl+Tab`/`Ctrl+Shift+Tab` 循环 Main Stack；`Ctrl+Shift+W` 关闭所有文档 Tab；最大化/还原快捷键可配置；Tab 获得焦点时快捷键作用域正确（不与 ScriptPanel/Hierarchy 的快捷键冲突）。
- **W15 错误与空态**：打开不存在的资产/失败编辑时的提示；布局恢复失败的回退提示；隐藏所有面板后 Workbench 仍需保有 Main Stack（Scene）。

### 4.1 双布局模式（W16–W20，2026-12-25 补充）

**目标**：同时保留 Unity 式“面板常驻、无面板级折叠”的默认体验与 UE5 式“面板可收起为边缘条”的体验，作为正交于布局预设的 `layoutMode` 切换。需求背景与验收细节见 [cakery-unity-editor-alignment.md](cakery-unity-editor-alignment.md) §2.4.3。

| 能力 | `classic`（Unity 式，**默认**） | `collapsible`（UE 式） |
|---|---|---|
| 面板级自动隐藏 / 边缘条 / 标题栏 pin 按钮 | 禁用（无入口、无边缘条；布局中不出现 auto-hidden 面板） | 启用 |
| 最大化/还原、拖拽停靠/浮动、Main Stack 文档 Tab、面板内 `CollapsibleSection` | 保留 | 保留 |
| 默认几何 | 两者共用同一套 Unity 式默认几何（Hierarchy 左、Inspector 右、Scene 中、Project/Console/History 底部 Tab 组） | 同左（UE 风格几何/Content Drawer 化留作后续可选项） |

- **W16 切换入口与方式**：`Window > Layout > Layout Mode` 互斥勾选 `Classic (Unity-style)` / `Collapsible (UE-style)`；`WorkspaceController::setLayoutMode(mode)` 统一入口（可另在状态栏/工具栏提供快捷按钮）。切换即时生效：**不重启、不重建 `CDockManager`、不销毁任何 View/ViewModel**（树展开、搜索词、滚动、选择、未保存编辑全部保留）。
- **W17 Classic 约束**：`classic` 模式下不提供任何面板级自动隐藏入口（标题栏 pin、Window 菜单 Auto Hide、Tab 右键 Auto Hide 均隐藏/禁用）；若从 `collapsible` 切换过来，**先将所有 auto-hidden 面板 pin 回原停靠区**（锚点丢失则回 home），再关闭折叠能力；普通隐藏（已关闭）状态、尺寸、最大化不变。
- **W18 Collapsible 开启**：从 `classic` 切到 `collapsible` 只开启折叠能力（恢复 `DockWidgetPinnable`、标题栏/菜单入口），几何与可见性完全不变；何时收起由用户决定。
- **W19 持久化**：布局信封顶层新增 `layoutMode: "classic" | "collapsible"`（信封版本 v4，文件名为 `*_workspace_v4.json`；不兼容旧 v3/v2 布局文件，旧文件忽略并回退默认布局）；命名预设与项目级 `layout_v1.json` 各自携带模式，切换预设时一并应用；`Default Layout` = `classic` 默认布局；`Reset Layout` 重置为当前模式的默认几何并保持当前模式；模式切换立即落盘（不等 3 秒防抖）。
- **W20 实现约束（ADS）**：不运行时翻转 ADS 全局静态 flag（`CDockManager::setAutoHideConfigFlag` 需在创建 `CDockManager` 前调用，且 `AutoHideFeatureEnabled=false` 时 `restoreState` 会丢弃 auto-hide 容器，见 `DockContainerWidget.cpp:1131-1136`）。保持 flag 开启，在 `EditorWindow` 层门控：有效折叠能力 = `descriptor.autoHideable/pinnable && mode == collapsible`；进入 `classic` 时对所有 dock 执行 `dock->setAutoHide(false)` + `setFeature(DockWidgetPinnable, false)` + 隐藏各 DockArea 标题栏 `TitleBarButtonAutoHide` 按钮，并在 `restoreState` 后统一 normalize；进入 `collapsible` 时恢复该 feature 与按钮可见性。`EditorLayoutController::encodeEnvelope/decodeEnvelope` 增加 `layoutMode` 字段（信封 v4）。

---

## 5. 架构落地

### 5.1 View 注册表（EditorViewRegistry）

```text
ViewDescriptor
  viewId           稳定字符串，如 "scene" / "hierarchy" / "asset.material"
  title / icon
  kind             Tool | Document | Stage
  instancePolicy   Singleton | PerAsset | PerScene
  home             MainStack | Left | Right | Bottom | Floating（默认区域）
  defaultSize      (可选)
  factory          (args) -> QWidget* / 面板控制器
  closable / floatable / hideable / autoHide / maximizable
  closePolicy      直接关闭 / dirty 确认 / 禁止关闭(如 Scene 不可关闭但可最大化)
  dirtySource      文档状态 / 编辑器状态，用于 Tab 星号与关闭确认
```

- 面板与控制器的创建从 `EditorWindow::createDocks` 硬编码迁出，改为向注册表注册；面板内部逻辑继续走现有 `presentation/` ViewModel 与 Controller，不破坏分层。
- `EditorWindow` 只负责壳层（标题栏、菜单、工具栏、状态栏、DockManager 绑定）和把 View 工厂接入 ADS。

### 5.2 WorkspaceController / WorkspaceState

- `WorkspaceController`（`core/application/`）：持有 `openView / closeView / toggleView / hideView / autoHideView / maximizeView / restoreView / saveLayoutPreset / loadLayoutPreset / resetLayout`；发出状态事件给 ShellViewModel（Window 菜单勾选、Tab 头、布局菜单）。
- `WorkspaceState` 序列化：

```text
{
  version: 1,
  presetName: "Default" | "<user>",
  layoutMode: "classic" | "collapsible",
  layout: <dock tree: areas, groups, tab order, sizes, active tab>,
  hidden: ["hierarchy", ...],
  autoHidden: ["project", ...],
  maximized: "scene" | null,
  mainStackTabs: ["scene", "asset.material:<guid>", ...]
}
```

- 与现有类的关系：
  - `EditorLayoutController`（`ui/shell/EditorLayoutController.cpp`）：现有 `captureDefault / restore / reset` 扩展为多预设 + 版本 + 容错 + 原子写；去掉“仅 closeEvent 保存”。
  - `ads::CDockManager / CDockWidget / CDockAreaWidget`：继续作为停靠实现；通过 ADS 的 auto-hide 配置与自定义 TitleBar/Tab 工厂实现 W6/W7/W10/W13；标题栏按钮、Tab 关闭/右键菜单走自定义样式（现有 QSS 已有 `ads--CAutoHideDockContainer` 规则可复用）。
  - `Engine/res/editor/config/panels.json` / `EditorConfig::panelsJson()`：要么作为注册表的声明来源接入，要么删除；不得再保留“看着支持实际没用”的状态。
  - `EditorWindow.cpp` 当前写死的 13 个 Dock 与 `openEditorWindow`（脚本动态窗口）并入注册表；`ScriptPanel` 已是与 Scene 同区 Tab 的先例（`EditorWindow.cpp:1127-1141`），升级为正式 Document View。
  - Scene：从“中心锁死不可关/不可浮动/不可移动/不可钉住”改为 **Main Stack 的常驻 Document View**（`closable=false`，可最大化、可被其他 Tab 覆盖、可切换），保证 Main Stack 不会空。

### 5.3 内容编辑器接入契约（给材质/动画/粒子/Prefab/UI 用）

- 资产专属编辑器统一走 `registerAssetEditor(assetType, viewDescriptor)`，注册为 `kind=Document`、`instancePolicy=PerAsset`、`home=MainStack`；打开 `.domat` / `.doanim` / `.dopfx` / `.doui` 等 → `openAssetEditor` → Main Stack 新增 Tab。
- Prefab Stage：注册 `kind=Stage` 的 Tab；进入/退出隔离编辑时创建/销毁临时 Stage 文档（见多文档模型），加载/保存/Override 走 Prefab 流程。
- 编辑器与资源预览区作为 Document View 内部的停靠分区（右/底），不走独立弹窗；独立预览窗口只保留“弹出（Pop out）”可选行为。
- Tab dirty 星号与关闭确认由文档状态事件驱动，复用现有 `promptUnsavedChanges` 流程（`EditorWindow.cpp:1377-1425`）。
- 多文档模型（每个文档独立 selection/history）是 Prefab Stage、多资产编辑器同时打开的前提，仍按评估文档 Phase 0 先做。

### 5.4 折叠状态持久化

- Inspector 组件卡片折叠：从当前 `InspectorPanel.h:53-54` 的内存 `m_componentExpanded / m_managedComponentExpanded`（按索引对齐，切对象会串）改为按 `entity uuid + component type` 持久化（L2）。
- Inspector 内类别分组、Project 过滤区、Console 行详情等折叠统一用同一个 `CollapsibleSection` 控件与持久化键策略。
- Hierarchy/Project 树的展开态按场景/项目持久化（L3）。
- 所有持久化均带版本号与容错；重置布局（W11）只重置 L1，不影响 L2/L3；面板内提供“恢复默认展开”动作。

### 5.5 需要新增/改造的 UI 原语

| 原语 | 职责 | 现有基础 |
|---|---|---|
| `WorkspaceTabBar`（自定义 ADS Tab 头） | 图标 + 标题 + dirty 星号 + 关闭按钮 + 右键菜单 + 中键关闭 + 省略/tooltip | 现有 QSS Tab 规则 `cakery-workspace.qss`/`cakery-color.qss`；ADS `ActiveTabHasCloseButton=false` 需改为自定义关闭按钮实现 |
| `WorkspacePanelHeader`（面板头） | 标题/图标 + 右侧动作：自动隐藏、pin、最大化、浮动、关闭、菜单 | `inspectorSectionHeaderRow` 等现有风格；需统一所有面板 |
| `EdgeAutoHideBar` | 左/右/底自动隐藏边缘条与弹出浮层 | ADS `CAutoHideDockContainer` + 现有 QSS 规则 |
| `CollapsibleSection` | 左侧 chevron + 标题 + 计数/徽标 + 折叠记忆 + 搜索时自动展开命中项 + 重置 | `inspectorSection`/`inspectorSectionHeaderRow` 样式 |
| `WorkspaceLayoutMenu` | 布局预设下拉/保存/切换/重置 | 现有 `Window` 菜单与 `Reset Layout` |
| `MaximizeController`（非自绘） | 记录/覆盖/恢复几何与可见性 | ADS Dock 树快照 + 现有 `EditorLayoutController` |
| `IconButton` / `SearchField` / `ThinSplitter` | 面板头按钮、搜索框、1px 分割把手（hover 亮） | 现有 `QToolButton` 样式与 `ads--CTitleBarButton` 覆写 |

所有新原语放入 `ui/common/` 与 `ui/widgets/`，由 `cakery-workspace.qss`（暗色紫）+ `cakery-common.qss`（表单/弹出）统一样式，禁止面板私有样式。

---

## 6. 与现状差距对照

| 现状（源码证据） | 本规格要求 |
|---|---|
| `ads::CDockManager` 已接入、13 个 Dock 在 `EditorWindow::createDocks` 硬编码（`EditorWindow.cpp:986-1230`） | View 注册表 + `openView` 统一入口；面板不再手写 Dock 创建 |
| Scene 锁死中心：不可关/不可浮动/不可移动/不可钉住（`EditorWindow.cpp:986-1090`） | Scene 是 Main Stack 常驻 Document View，可最大化、可被 Tab 覆盖 |
| 仅 `ScriptPanel` 与 Scene 同区标签（`EditorWindow.cpp:1127-1141`） | 所有内容编辑器默认加入 Main Stack |
| Tab 无关闭按钮（`ActiveTabHasCloseButton=false`，`EditorWindow.cpp:151-152`） | 自定义 Tab 头：关闭按钮 + dirty 星号 + 右键菜单 + 中键关闭 |
| 无面板最大化/还原、无边缘隐藏条 | W6/W7/W13：自动隐藏边缘条、pin、最大化/还原 |
| 布局单文件 `_workspace_v2.state`，仅 `closeEvent` 写（`EditorWindow.cpp:183-188,1541-1543`）；`EditorLayoutController` 仅单套 | 多预设、项目级、版本、原子写、变更防抖、未知项容错 |
| `EditorConfig::menusJson/panelsJson/layoutJson/shortcut` 零调用方 | 注册表/布局菜单/Window 菜单/快捷键统一接入或删除死配置 |
| Inspector 组件折叠按索引内存记忆（`InspectorPanel.h:53-54`） | `CollapsibleSection` + 按 uuid/类型持久化（L2） |
| 亮色主题跳过 workspace 样式（`ThemeController.cpp:77-82`） | 主题补全时纳入；暗色紫圆角为基准 |

---

## 7. 验收场景（可测）

1. **打开即入 Main Stack**：双击 `.domat`（材质编辑器就绪后）→ Main Stack 在 Scene 旁出现 Material Tab；再次双击同一资产 → 仅聚焦已有 Tab，不重复开；关闭后重新打开仍回 Main Stack。
2. **隐藏保持停靠**：将 Hierarchy 拖到左侧并收起为边缘条 → 点击边缘条弹出并 pin → 再通过 Window 菜单取消勾选（隐藏）→ 重新勾选后回到左侧、原尺寸、原 Tab 顺序。
3. **最大化正交性**：Scene 最大化（其他面板不绘制）→ 期间 Hierarchy 仍在左侧且为隐藏态 → 还原后 Scene/Inspector/Console 布局与最大化前完全一致，Hierarchy 仍隐藏。
4. **布局预设**：保存布局为 `LayoutA` → 切 `Default` → 切回 `LayoutA` 完全恢复 → 重启编辑器记住上次布局 → 删除/损坏布局文件时回退 Default 且 Console 警告。
5. **拖拽与浮动**：把 Material Tab 拖出为浮动窗 → 拖回 Main Stack 不再新开；关闭浮动窗触发文档关闭策略（dirty 确认）。
6. **dirty 与关闭确认**：内容编辑器打开且修改 → Tab 显示星号 → `Ctrl+W` 弹 Save/Discard/Cancel。
7. **折叠持久化**：Inspector 折叠某组件 → 切换实体再切回 → 折叠状态保持；重启编辑器仍保持；重置布局不影响该状态。
8. **键盘**：`Ctrl+W`、`Ctrl+Tab`、最大化/还原快捷键与 ScriptPanel/Hierarchy 面板内快捷键不冲突（场景获得焦点时的 ShortcutOverride 行为沿用现有测试思路）。
9. **双布局模式**：默认 `classic` 下没有任何 pin/自动隐藏入口与边缘条（Window 菜单、Tab 右键、面板头均无）→ 切到 `collapsible` 把 Hierarchy 收起为边缘条 → 切回 `classic` 后 Hierarchy 自动回左栏常驻且尺寸不变 → 重启编辑器恢复 `classic`；`collapsible` 下保存预设 `UELike` 后切到 `classic` 预设，再切回 `UELike` 时模式与折叠状态一并恢复。

---

## 8. 实施顺序与风险

**实施顺序**

1. `EditorViewRegistry` + `WorkspaceController` + `WorkspaceState` 序列化（多预设/版本/原子写/容错）+ Window/布局菜单。
2. Main Stack 的 Document Tab 机制 + `WorkspaceTabBar`（图标/dirty 星号/关闭/右键菜单/中键关闭）。
3. 隐藏/自动隐藏边缘条 + 最大化/还原 + 快捷键 + 状态持久化（L1）。
4. 把现有 13 个面板迁移到注册表；引入 `CollapsibleSection` 等原语并替换 Inspector 组件/Project 过滤区折叠与持久化（L2/L3）。
5. 内容编辑器（材质 → 动画 → 粒子 → Prefab Stage → UI）按契约接入 Main Stack。

**风险与注意**

- **最大化 × 隐藏 × 拖拽 × 打开新 Tab 的交互矩阵**必须集中实现与测试，避免各处 `if (maximized)` 散落在面板里。
- 布局保存时机：不能只在 `closeEvent`；需要变更防抖 + 原子写 + 异常退出恢复。
- 浮动窗位置恢复要做屏幕存在性校验（多显示器拔掉后回主屏）。
- ADS 自定义标题栏/Tab 头的样式规则较多，需统一放主题文件并给主题 token，避免每个面板私有 `setStyleSheet`。
- 不破坏当前紫色圆角风格：先做样式基线检查（默认暗色主题逐面板截图验收），再迁移面板。
- `Scene` 关闭语义与“Main Stack 不为空”要定死并在测试中覆盖。
- 亮色主题补全与本规格并行，避免 workspace 样式在亮色缺失。

---

## 9. 实现状态（第一版，2026-12-24）

代码位置：`engine/src/editor/ui/shell/EditorViewRegistry.{h,cpp}`、`EditorLayoutController.{h,cpp}`、`EditorWindow.{h,cpp}`、`engine/res/editor/themes/cakery-workspace.qss`、`ui/common/ThemeController.cpp`、`CMakeLists.txt`。视觉保持现有吸血鬼紫 + 圆角面板（仅显示 ADS 标签关闭按钮并按既有 QSS 风格着色）。

**已实现**

- `EditorViewRegistry`：稳定 `viewId` 描述符（kind/单例/可关闭/可移动/可浮动/可停靠/可自动隐藏/可最大化/主栈 home）；Scene、Script 注册为 Document 视图，Hierarchy/Inspector/Project/Console/Terminal/History/Workflow/Tile Palette/Tile Layers/Game Settings/Engine Settings 注册为 Tool 视图。
- `EditorWindow` 工作区 API：`openView / closeView / hideView / toggleAutoHideView / maximizeView / restoreMaximizedView / toggleMaximizeView / maximizedViewId / openDocumentTab / setDocumentDirty`。
- **Main Stack 文档 Tab**：`openDocumentTab` 把新编辑器页面作为 Tab 加入 Scene 所在 Tab 组（重复打开只聚焦）；ADS `AllTabsHaveCloseButton` + `MiddleMouseButtonClosesTab` 打开，关闭按钮使用主题化 `x.svg` 图标（紫色圆角 hover）。
- **Tab 头语义**：Tab 右键菜单（Maximize/Restore View、Auto Hide、Close、Close Others、Close All）；Scene/Script 标题随 dirty 状态显示 ` *`（`ScriptPanel::dirtyChanged` 驱动）。Document 视图使用 `CustomCloseHandling` 拦截关闭，Script 关闭前走未保存确认（`promptUnsavedScripts`）；Scene 不可关闭。
- **隐藏/自动隐藏**：Tool 面板保留 ADS auto-hide 配置（标题栏 pin 按钮 → 边缘竖条收起/弹出）；`Window` 菜单勾选项显示/隐藏并恢复原位。当前 ADS 自动隐藏为全局启用、无模式区分（即 UE 式），§4.1 的 `classic` / `collapsible` 双布局模式已于 2026-12-25 落地（见下）。
- **双布局模式（§4.1，2026-12-25）**：`Window > Layout > Layout Mode` 提供 `Classic (Unity-style)`（默认）与 `Collapsible (UE-style)` 互斥勾选；`EditorWindow::layoutMode()/setLayoutMode()` 切换即时生效、不重启、不销毁面板；`classic` 下 `applyLayoutModeCapabilities()` 会把 auto-hidden 面板 `setAutoHide(false)` 钉回原停靠区、清 `DockWidgetPinnable`、隐藏标题栏 `TitleBarButtonAutoHide` 并关闭我们的 Auto Hide 菜单入口，`collapsible` 下恢复；`EditorLayoutController` 布局信封升 v4（`layoutMode` 字段，`*_workspace_v4.json`，不兼容旧 v3/v2 文件）；预设携带模式，`Default Layout` = `classic` 默认布局，`Reset Layout` 保持当前模式。
- **最大化/还原**：采用“快照 + 隐藏其它视图 + 还原快照”的几何覆盖实现（`Ctrl+Shift+Space`、Tab 右键菜单）；与隐藏状态正交，最大化期间不改写布局快照。
- **布局持久化 v4**：`EditorLayoutController` 使用版本化 JSON 信封（base64 ADS 状态 + `maximizedView` + `layoutMode`），`QSaveFile` 原子写；AppData 下 `*_workspace_v4.json` 为上次会话布局，`*_workspace_presets/*.json` 为命名预设（不兼容旧 v3/v2 文件，旧文件忽略并回退默认布局）。3 秒定时自动保存 + `closeEvent` 落盘，不再只在关闭时写；写失败/损坏回退默认布局。
- **Window > Layout 菜单**：Default Layout、命名预设列表（当前预设勾选）、Save Layout As…（名称校验）、Reset Layout。
- 视图注册表与 ADS `objectName` 解耦：`viewId` 用于 API/元数据，原 Dock `objectName` 保持不变以兼容旧布局。
- **项目级布局与预设（第二轮）**：`<project>/ProjectSettings/Editor/Workspace/layout_v1.json` 与 `presets/<name>.json`；打开项目时 `EditorLayoutController::setProjectRoot` 生效，加载优先级为项目布局 > 用户布局 > 旧 v2 布局；拖拽/预设切换后同时写用户与项目文件；`Window > Layout` 预设列表合并项目与用户预设（同名项目优先）。
- **面板内部状态存储（第二轮）**：新增 `ui/common/PanelStateStore.{h,cpp}`（AppData 下 `<app>_panel_state_v1.json`，版本化、原子写），由 `EditorWorkspaceContext::panelState()` 暴露：
  - Inspector 组件折叠状态按 `entity uuid + native/managed + 组件类型` 持久化（取代原先按索引的内存数组，切换实体/重启后保持，组件换位不串）；
  - Hierarchy 树展开状态按场景文档路径 + 实体 uuid 持久化（重建/重开场景后恢复，搜索自动展开不落盘）。
- **CollapsibleSection 原语（第二轮）**：新增 `ui/widgets/CollapsibleSection.{h,cpp}`（chevron + 标题 + 可选 kebab/右键菜单 + 折叠体），复用现有 `inspectorSection*` 对象名样式钩子，外观保持紫色圆角不变；Inspector 组件分区已迁移使用。
- **Tab 批量关闭策略（第二轮）**：`Close Others` 仅在有其它可关闭 Tab 时出现，`Close All` 仅在有可关闭 Tab 时出现，且都跳过已关闭项。
- **Dock Area 标题栏最大化按钮（第三轮）**：每个 Dock Area 标题栏（关闭按钮左侧）注入主题化最大化/还原按钮（`dockAreaMaximizeButton`，沿用 `ads--CTitleBarButton` 的紫色圆角样式），点击切换当前 Tab 的最大化状态，随 `currentChanged` 与全局状态同步图标/tooltip。
- **场景崩溃恢复草稿（第三轮）**：
  - 新增 `ui/common/DocumentRecovery.{h,cpp}`：`<AppData>/<app>_recovery/<sha1>.json`（版本化信封：原始文档路径、项目根、保存时间、`EditorDocument` JSON），`QSaveFile` 原子写；
  - `EditorWindow` 每 10 秒对**脏场景**（Edit 模式）写一次草稿；正常保存（`dirty == false`）或正常关闭窗口时删除当前文档草稿；只有异常退出才保留草稿；
  - 打开项目后扫描并提示 `Recover / Discard` 未保存草稿；Recover 走 `EditorSession::restoreRecoveredDocument` → `EditorDocumentModel::restoreRecoveredDocument`（写回原路径、保持 dirty、清空选择/历史、同步运行时场景）；
  - 启动/打开项目期间抑制“已保存即清草稿”逻辑（`m_suppressDraftCleanup`），避免打开起始场景时误删待恢复草稿。

**尚未落地（后续迭代）**

- 脚本编辑器草稿恢复（当前恢复范围仅场景文档）。
- 自定义 `WorkspaceTabBar` / `WorkspacePanelHeader` / `EdgeAutoHideBar` 自绘组件（当前使用 ADS 原生标签 + 自动隐藏侧栏 + 标题栏自定义按钮，并套现有 QSS）。
- 内容编辑器视图接入 Main Stack（材质/动画/粒子/Prefab Stage/UI 编辑器本身，属于其他计划）。
- 未编写自动化测试（布局信封编解码、草稿恢复、最大化/隐藏组合不变式、双布局模式切换与迁移）。
