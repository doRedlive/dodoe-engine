# Emberwild · 美术设定与原始插画

[策划案](design.html#style) · [开发计划](roadmap.md) · [项目说明](../README.md)

## 画面的主次

先看清旅人的帽尖、提灯和脚下的路，再看清狼从哪边来。用歪斜的木梁、参差的树梢、粗细不匀的墨线和交叉排线画出阴暗的荒野童话。背景以枯苔绿、烟青和冷灰紫为主，帽子用旧砖红。暖琥珀光留给火种、提灯与交互焦点，寒枝灯用冰蓝区分减速区域。

场景里的树、石、灯和塔都要能单独挪动。脚底贴地，树冠挡住旅人时变淡，树干位置仍能辨认。夜里压低地面的亮度，保留浅滩和狼的轮廓。界面用现代无衬线中文配手绘小图标，避开书法字、宫廷纹样和科幻面板。

## 现有图集

以下编号对应 [Frames.lua](../Assets/Scripts/Emberwild/Frames.lua) 和 [View.lua](../Assets/Scripts/Emberwild/View.lua)。网页原型的[探索画面](explore.png)与[守夜画面](defence.png)可用于对照色彩和层次。

| 图集 | 从左到右、从上到下 | 用途 |
| --- | --- | --- |
| walker | 0–2 侧身，3–5 朝前，6–8 背身 | 每组三帧，向左时镜像侧身。保持帽子高度、脚底和提灯位置连贯。 |
| grove | 0–2 三种树，3–5 灌木、岩石、树桩，6–8 草、蘑菇、墓碑 | 地形碰撞与图像分开处理。新树冠可以越格，根部要能指示占地。 |
| ground | 0 地表 | 只铺底色和细碎纹理，避免玩家误认成可以采的物件。 |
| camp | 0–2 营火、弩塔、寒枝灯，3–5 狼、巨狼、诱饵，6–8 木、石、牙 | 建筑、敌人、物品分别成行，缩小后仍能区分普通狼与巨狼。 |

项目另有 [marks.png](../Assets/Textures/marks.png) 和 [text.png](../Assets/Textures/text.png) 用于标记与中文短语。裁切和短语的维护步骤见[项目说明](../README.md)。调整图集时核对旧编号和落脚点，保留已手动编辑的场景。

## 后续素材预算

原计划先比较 3 款主角剪影，再为选定角色制作待机、行走、奔跑和交互四组动作。环境扩充目标为 12 种树、6 种枯树、8 种岩石、8 种草丛、6 种灌木、6 种蘑菇、5 套地表和 20 种小装饰。建筑与怪物的第一批目标分别为 8 种和 5 种。以上为规划数量，实际资源以项目图集为准。

下一张图先围绕一次具体决策制作。例如试做木墙时，同一格要能分清完好、受损和破口。试做蜘蛛林时，玩家要能从远处辨认普通树丛与结网巢穴。

## 原始提示词

四张原画由内置 ImageGen 生成。地面为不透明底图，其余图集保留透明通道。以下保留英文原文。

### [walker.png](../Assets/Textures/walker.png)

Original production-quality 2D game art, macabre whimsical western gothic fairy tale survival adventure, jagged bold scratchy black crowquill ink outlines, expressive crooked exaggerated silhouettes, dry crosshatching, muted dusty moss green, smoky teal, soot, faded burgundy, bone white watercolor fills. Strong readability at small scale. Flat storybook art, no words no borders, no background or shadows. Square transparent sprite atlas for a game. 3 evenly spaced columns and 3 evenly spaced rows of exactly NINE isolated assets. All fully visible, NO overlap, separated by generous transparent gaps, one centered in each square of the invisible 3 by 3 grid. No visible grid. A matching full body turnaround and walk cycle sheet of the SAME singular original and memorable little wandering lantern keeper in EVERY cell. Thin tiny limbs, spindly legs with black pointed boots, oversized round porcelain bone-white face with two big dark oval eyes with black rings, expression concerned, wild crooked black hair, oversized floppy patched deep brick red pointed wizard hat with a dangling moth, tattered red scarf blowing behind, dark charcoal short coat, tiny backpack, a glowing golden oil lantern held by hand. Stylised proportions, big head. Top row 3 frames FACING RIGHT in profile: neutral standing, walking with left foot forward, running wide stride. Middle row 3 frames FACING CAMERA: standing, stepping left foot forward, right foot forward. Bottom row three frames showing back of head and backpack walking AWAY from viewer: still, stepping with left foot, stepping with right foot. Same design same proportions same scale in every frame.

### [grove.png](../Assets/Textures/grove.png)

Original production-quality 2D game art, macabre whimsical western gothic fairy tale survival adventure, jagged bold scratchy black crowquill ink outlines, expressive crooked exaggerated silhouettes, dry crosshatching, muted dusty moss green, smoky teal, soot, faded burgundy, bone white watercolor fills. Strong readability at small scale. Flat storybook art, no words no borders, no background or shadows. Square transparent sprite atlas for a game. 3 evenly spaced columns and 3 evenly spaced rows of exactly NINE isolated assets. All fully visible, NO overlap, separated by generous transparent gaps, one centered in each square of the invisible 3 by 3 grid. No visible grid. Nine unique wilderness environment object sprites standing upright seen from slightly above, no ground, no shadows. Top row: 1. tall ragged dark teal-green conifer tree with many sagging spiky boughs and bent tip, 2. haunting gnarly leafless crooked tree with angular curling bare twigs and a hollow in the trunk, 3. a dense lopsided reddish russet autumn deciduous tree with gnarled roots. Middle row: 4. a wide clump of thorny forest bushes with dark green leaves and red berries, 5. group of jagged large angular slate gray boulders, 6. small dead stump with two orange mushrooms. Bottom row: 7. a clump of tall dry spiky straw grass, 8. cluster of little pale-spotted red and cream toadstools, 9. lonely eerie leaning weathered western gravestone with a skull, grass and tiny briars. Transparent negative space. Each object separated.

### [ground.png](../Assets/Textures/ground.png)

Square seamless TILEABLE repeating top down flat terrain texture for original dark gothic fairy tale wilderness survival 2D game. A quiet empty uneven ground of muted midtone desaturated grey sage and khaki moss green grass, worn bald gray taupe dirt areas blending in organically. Subtle and restrained old storybook ink drawing, watercolor washes, dark fine angled scratchy pen hatch strokes scattered, tiny scratched grass line tufts and minute pebbles here and there. Uniform overhead flat view. Fine rough grain, matte aged paper texture, relatively low contrast. No shadows, no vignette, no lighting gradient. Strictly ONLY the continuous flat ground texture all the way to the edges. NO big objects, no plants except tiny pen lines, no bushes, trees, paths, water, structures, text or borders.

### [camp.png](../Assets/Textures/camp.png)

Original production-quality 2D game art, macabre whimsical western gothic fairy tale survival adventure, jagged bold scratchy black crowquill ink outlines, expressive crooked exaggerated silhouettes, dry crosshatching, muted dusty moss green, smoky teal, soot, faded burgundy, bone white watercolor fills. Strong readability at small scale. Flat storybook art, no words no borders, no background or shadows. Square transparent sprite atlas for a game. 3 evenly spaced columns and 3 evenly spaced rows of exactly NINE isolated assets. All fully visible, NO overlap, separated by generous transparent gaps, one centered in each square of the invisible 3 by 3 grid. No visible grid. Top row: (1) bright glowing orange yellow small campfire on a pile of logs surrounded by a ring of gray stones (2) tall rickety crossbow tower of crooked black wooden planks, giant medieval crossbow mounted on top, blood-red torn pennant (3) lamp made of deer antlers crooked pole with glowing ice blue glass jar and small bone charms. Middle row: (4) lean furry monstrous coal-black hungry wolf with glowing eyes and fangs in profile running LEFT (5) snarling huge gray spiky bristled werewolf beast with red eyes and huge open jaws running LEFT (6) full spooky white animal skull with two long teeth on red raw meat, bait. Bottom row: (7) 3 chopped wood logs with tan ends tied in twine (8) small pile of angular light gray stone ore chunks (9) two large ivory pointed canine fangs on a leather thread. No shadow. 
