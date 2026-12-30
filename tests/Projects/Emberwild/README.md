# Emberwild · 余烬荒野

[游戏策划案](Docs/design.html)　｜　[开发计划与当前进度](Docs/roadmap.md)　｜　[美术设定与原始提示词](Docs/art.md)　｜　[早期方案《守火人》](Docs/history/Emberwatch.md)

探索时找一块适合布防的地形，试守后让营地自己运转，再去找下一处值得驻足的地方。用浏览器打开本地 `Docs/design.html` 可看完整策划案和网页版实景图。

在 Cakery 项目管理器中导入 [Emberwild.doproj](Emberwild.doproj)，打开 [Wilderness](Assets/Scenes/Wilderness.doscn) 后进入 Play。场景只保留 `Main Camera`、`Game`、带 `Actors` / `Buildings` / `Effects` 子节点的 `World`、四个 `TerrainChunk_*` 地形 Prefab 实例和一个 `Player` Prefab 实例。地形、河岸、树木和石块是 [Prefabs/Terrain](Assets/Prefabs/Terrain) 中可编辑的 Prefab 内容，打开场景即可在编辑器里看到完整地图；`WorldView.lua` 不再在运行时生成地图。进入运行状态后，`Game` 实体上的 [Game.lua](Assets/Scripts/Emberwild/Game.lua) 启动玩法；角色、营火、弩塔、寒枝灯和狼由 `Assets/Prefabs` 下的 Prefab 实例化。

项目与 Showcase 平级，沿用其工程描述、场景组件、输入上下文和 Lua 生命周期。渲染设置参考 KawaiiFarm 的 TwoD / Only2D。图集已复制到项目中，不依赖网页目录或网络。建议使用横屏 16∶9 窗口。

## 第一轮守夜

1. 用 WASD 或方向键行走，Shift 跑步，滚轮缩放。初始河道在东边，往南两格是浅滩。靠近树石按 E 或点击采集。
2. 按 1 选营火，左键在身旁空地扎营。按 2 放两座弩塔，按 3 放寒枝灯。右键或 Esc 取消。开局有 20 木、8 石，建两座塔后再砍一棵树就够建灯。
3. 按 4 引来一轮狼群。B 切换浓淡，R 开关自动守夜。自动模式成功后休整 6 秒再开战。失败停止自动守夜，保留建筑和物资。
4. 休整时点击弩塔可花 4 兽牙强化或拆除回收。选择营火后两次确认收营可搬迁。M 查看勘察图，地图边缘的火焰指向营地。H 打开手册，P 暂停。

## 迁移范围

- [Land.lua](Assets/Scripts/Emberwild/Land.lua) 负责当前 36 × 36 格（X/Y = -18..17）可玩地图的采集变化、通行判断和营火反向寻路。边界外按水面处理；地图数据仍与 `Prefabs/Terrain` 中编辑器可见的静态精灵一致。
- [Camp.lua](Assets/Scripts/Emberwild/Camp.lua) 按 1/60 秒步长处理资源、建造、自动守夜和收益。角色离开后仍模拟整座营地。休整、暂停和失守规则与网页版一致。
- [CameraController.lua](Assets/Scripts/Emberwild/CameraController.lua) 挂在 `Main Camera` 上，管理正交相机跟随、缩放、地图边界限制和屏幕到格子的换算。
- [WorldView.lua](Assets/Scripts/Emberwild/WorldView.lua) 挂在 `World` 上，收集编辑器中已有的 `TerrainGrove` / `TerrainGround` / `TerrainWater` 精灵做昼夜明暗、树木遮挡和砍伐隐藏，同时同步建筑、狼群 Prefab 实例及临时效果；它不再生成地形或地图精灵。
- [PlayerView.lua](Assets/Scripts/Emberwild/PlayerView.lua)、[BuildingView.lua](Assets/Scripts/Emberwild/BuildingView.lua)、[WolfView.lua](Assets/Scripts/Emberwild/WolfView.lua) 分别挂在 `Player` / `Campfire` / `Tower` / `Lamp` / `Wolf` / `ToughWolf` Prefab 上，读取共享会话更新自身 Transform、精灵和排序。`Player` 的行走与待机帧由 `AnimatorComponent` 驱动：`Assets/Animations/Walker.doanim` 根据 `Dir`（0 侧身、3 朝前、6 背身）、`Walking` 和 `Pace` 参数在 `Idle` / `Walk` 之间切换，并通过混合树选择 `WalkerIdle*.doaniclip` / `WalkerWalk*.doaniclip` 中 `walker.png` 的图集切片；`PlayerView.lua` 只同步动画参数、Transform 缩放与翻转。
- [GameHUD.doui](Assets/UI/GameHUD.doui) 保存界面布局、按钮事件和手册内容。[Hud.lua](Assets/Scripts/Emberwild/Hud.lua) 通过 UIBehaviour 更新动态文字、图标与地图，将按钮 ID 交给 Game 的动作处理函数。
- **进度目前仅限同一个 Lua 虚拟机。** 在虚拟机仍存活的前提下，脚本重新进入可恢复状态并按每 30 秒 1 木补发，最多 8 小时。暂停不计收益。关闭编辑器、销毁虚拟机或切换工程后，不保证保留进度。未导入浏览器 localStorage。
- [引擎迁移记录](ENGINE_NOTES.md) 记录了存档、精灵、中文、视口和热重载的迁移过程。

## 验证与维护

在本目录用 Lua 5.4 执行 `lua Tests/check.lua`。测试覆盖地形、通行、采集、三种布局、两档诱饵、离家、升级、回收、收益和同虚拟机重入。后半段用模拟接口驱动实际 Game、Camera、HUD 和 Prefab 视图脚本，不覆盖原生渲染、事件转发和编辑器 DPI。

执行 `node Tests/assets.cjs` 检查工程、场景、Prefab（含地形分块和层级引用）、GUID、入口脚本和图集引用。美术 PNG 使用仓库现有的 Git LFS 规则。

场景和 Prefab 直接在 Cakery 中编辑，不再由脚本生成。地图按四个 `TerrainChunk_*` Prefab 分块，选中场景里的分块实例或在 Project 面板双击对应 Prefab 即可在编辑器里查看和调整地面、水面与树木精灵。`WorldView.lua` 只维护临时效果池（箭矢、射程圈、血条等），不创建地图内容。在 Cakery 中双击 `Assets/UI/GameHUD.doui` 编辑界面；中文由运行时字体渲染，修改文字后直接保存即可。运行中修改 `Assets/Scripts` 下任意 Lua 文件（包括被 `require` 的模块）会清空工程模块缓存并重载挂载脚本。

## 编辑器验收

- Play 后控制台应出现 `[Emberwild] Wilderness ready`。角色初始朝下，中文手册、营火和人物不应颠倒，HUD 跟随窗口。
- 在出生点东侧一格扎营，西侧一格和东侧三格各建一塔。用淡饵可守住，浓饵会失守。把两塔搬到出生点西侧第四、第五格再用浓饵，预期剩 20 火力。
- 滚轮缩放、改变窗口比例后，比较准星、射程圈与落点。地图打开时模拟应暂停。停止再运行检查输入是否重复注册。
