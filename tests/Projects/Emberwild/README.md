# Emberwild · 余烬荒野

[游戏策划案](Docs/design.html)　｜　[开发计划与当前进度](Docs/roadmap.md)　｜　[美术设定与原始提示词](Docs/art.md)　｜　[早期方案《守火人》](Docs/history/Emberwatch.md)

探索时找一块适合布防的地形，试守后让营地自己运转，再去找下一处值得驻足的地方。用浏览器打开本地 `Docs/design.html` 可看完整策划案和网页版实景图。

在 Cakery 项目管理器中导入 [Emberwild.doproj](Emberwild.doproj)，打开 [Wilderness](Assets/Scenes/Wilderness.doscn) 后进入 Play。编辑状态只展示一小组定位用的精灵。进入运行状态后，场景中的 Emberwild 实体负责启动 [Game.lua](Assets/Scripts/Emberwild/Game.lua)。

项目与 Showcase 平级，沿用其工程描述、场景组件、输入上下文和 Lua 生命周期。渲染设置参考 KawaiiFarm 的 TwoD / Only2D。四张原始 PNG 已复制到项目中，不依赖网页目录或网络。建议使用横屏 16∶9 窗口。

## 第一轮守夜

1. 用 WASD 或方向键行走，Shift 跑步，滚轮缩放。初始河道在东边，往南两格是浅滩。靠近树石按 E 或点击采集。
2. 按 1 选营火，左键在身旁空地扎营。按 2 放两座弩塔，按 3 放寒枝灯。右键或 Esc 取消。开局有 20 木、8 石，建两座塔后再砍一棵树就够建灯。
3. 按 4 引来一轮狼群。B 切换浓淡，R 开关自动守夜。自动模式成功后休整 6 秒再开战。失败停止自动守夜，保留建筑和物资。
4. 休整时点击弩塔可花 4 兽牙强化或拆除回收。选择营火后两次确认收营可搬迁。M 查看勘察图，地图边缘的火焰指向营地。H 打开手册，P 暂停。

## 迁移范围

- [Land.lua](Assets/Scripts/Emberwild/Land.lua) 负责 2048 × 2048 世界、32 格区块、采集变化、通行判断和营火反向寻路。地图种子及初始地标沿用网页版。
- [Camp.lua](Assets/Scripts/Emberwild/Camp.lua) 按 1/60 秒步长处理资源、建造、自动守夜和收益。角色离开后仍模拟整座营地。休整、暂停和失守规则与网页版一致。
- [View.lua](Assets/Scripts/Emberwild/View.lua) 管理正交相机、图集、昼夜明暗、脚底排序、遮挡、射界和箭矢。河岸、亮光、动画和地图表现做了简化。
- [GameHUD.doui](Assets/UI/GameHUD.doui) 保存界面布局、按钮事件和手册内容。[Hud.lua](Assets/Scripts/Emberwild/Hud.lua) 通过 UIBehaviour 更新动态文字、图标与地图，将按钮 ID 交给 Game 的动作处理函数。
- **进度目前仅限同一个 Lua 虚拟机。** 在虚拟机仍存活的前提下，脚本重新进入可恢复状态并按每 30 秒 1 木补发，最多 8 小时。暂停不计收益。关闭编辑器、销毁虚拟机或切换工程后，不保证保留进度。未导入浏览器 localStorage。
- [引擎迁移记录](ENGINE_NOTES.md) 给出了存档、精灵、中文、视口和热重载的具体建议。

## 验证与维护

在本目录用 Lua 5.4 执行 `lua Tests/check.lua`。测试覆盖地形、通行、采集、三种布局、两档诱饵、离家、升级、回收、收益和同虚拟机重入。后半段用模拟接口驱动实际 Game 行为与场景槽位，不覆盖原生渲染、事件转发和编辑器 DPI。

执行 `node Tests/assets.cjs` 检查工程、场景、GUID、入口脚本和图集引用。美术 PNG 使用仓库现有的 Git LFS 规则。

在 Cakery 中双击 `Assets/UI/GameHUD.doui` 编辑界面。中文由运行时字体渲染，修改文字后直接保存即可。旧文字图集仍随原型场景保留。改图集裁剪或池大小后，用 Node 24 执行 `node Tools/scene.cjs`。该工具会重写 Wilderness.doscn、图集 meta、Frames.lua 和 Phrases.lua。手工编辑的场景请先另存副本。

## 编辑器验收

- Play 后控制台应出现 `[Emberwild] Wilderness ready`。角色初始朝下，中文手册、营火和人物不应颠倒，HUD 跟随窗口。
- 在出生点东侧一格扎营，西侧一格和东侧三格各建一塔。用淡饵可守住，浓饵会失守。把两塔搬到出生点西侧第四、第五格再用浓饵，预期剩 20 火力。
- 滚轮缩放、改变窗口比例后，比较准星、射程圈与落点。地图打开时模拟应暂停。停止再运行检查输入是否重复注册。
