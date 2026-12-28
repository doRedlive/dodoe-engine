# Runtime UI 渲染修复与 TTF 字体方案

本文记录 `runtime/function/ui` 自定义 UI（非 ImGui）像素偏移、错乱问题的定位与已落地修复，以及后续 TTF 字体渲染的完整扩展方案。适用代码位置：`engine/src/runtime/function/ui/`、`engine/res/shaders/ui/`、`engine/src/runtime/function/render/render_pipeline/passes/render_ui_pass.cpp`。

## 一、现象

运行自定义 UI（`.doui` / 脚本创建的 Panel、Image、Label 等）时出现：

- 控件整体相对期望位置向左上偏移，且偏移量和控件自身尺寸相关；
- 文字笔画互相错开、碎裂，多行文字行距/对齐不对；
- 高 DPI 或 Qt 宿主视口下缩放与点击位置不一致；
- 列表/栈/网格容器布局抖动、居中/右对齐失效。

## 二、根因定位

### 2.1 Quad 顶点约定不匹配（半尺寸偏移，主因）

- 共享 quad 网格 `kQuadVertices`（`render_scene/sprite_scene_info.h`）以原点为中心，顶点范围 `[-0.5, 0.5]`；
- `UIPass` 复用该网格绘制 UI 实例，而 `ui_pass.vert` 原先写的是 `a_Position.xy * size + position`，把顶点当成 `[0,1]`；
- UI 侧 `UISceneInfo` 的 `position` 是左上角语义（`UIElement::getScreenRect`、裁剪 UV 计算、命中测试都按左上角）；
- 结果每个 quad 实际绘制在 `[position - size/2, position + size/2]`：Panel/Image 偏移半个自身尺寸；`UILabel` 每个连续像素 run 一个 quad、每 run 宽度不同，各自偏移不同量，文字因此错位碎裂。

### 2.2 投影 Y 轴约定分叉

- `render_ui_pass.cpp` 在 `Math::OrthoRH_ZO(0, w, h, 0, 0, 1)` 之后无条件 `FlipClipSpaceY`；
- 基线渲染 `baseline_ui_pass.cpp` 不翻转；ImGui 渲染按 backend 决定（OpenGL 与其它后端相反）；
- 导致 UI 与 ImGui/基线表现不一致，部分后端下整体纵向镜像。

### 2.3 画布尺寸与 DPI 空间不一致

- `UIElement` 默认 `m_size{100,100}`，root 没有父节点时 anchor `[0,0,1,1]` 仍解析成 `100x100`；
- `UIManager` 持有 `WindowManager` 但从未使用，root 不会随窗口尺寸更新；
- `UIPass` 正交投影使用物理像素空间（`view.getViewportRect()`），而布局与鼠标坐标是逻辑单位，HiDPI / 宿主视口下出现整体缩放和偏移。

### 2.4 布局测量与重入问题

- 默认尺寸 `100x100` 让 `UILabel` 的固有尺寸测量（只在 `size == 0` 时触发）几乎不生效，对齐基于错误的 100×100 框；
- `UIStackLayout::onLayout`、`UIGridLayout::onLayout` 在 `onLayout` 中调用 `setPosition/setSize`，setter 的 `invalidateLayout()` 反向标脏父节点，容器永远 dirty、每帧全树重排；
- `UIStackLayout` 测量子节点后再覆盖位置，且忽略 `child_alignment`、padding；
- `UIImage::onLayout` 通过 `setSize` 迭代宽高比，引发反复标脏，且 anchor 拉伸时基于 `m_size` 而非布局尺寸。

### 2.5 缺少像素对齐

`UILabel` 字号换算为 `font_size/7` 的浮点像素尺寸，字符步进、行高、quad 边界都可能落在半像素上，alpha 混合后发虚/抖动。

## 三、本次已落地修复

| 项 | 修改 | 说明 |
|---|---|---|
| Quad 顶点 | `engine/res/shaders/ui/ui_pass.vert` | `localPos = (a_Position.xy + 0.5) * size; worldPos = localPos + position;` 恢复左上角 + 尺寸语义 |
| 投影 Y | `render_ui_pass.cpp`、`baseline_ui_pass.cpp` | 仅 OpenGL 后端应用 `FlipClipSpaceY`，与 ImGui 的 `ndc_y_flip` 约定一致；两套 UI pass 同步 |
| 画布同步 | `ui_manager.h/.cpp` | 新增 `UIManager::syncCanvas()`：每帧从窗口读取逻辑/像素尺寸，root 自动铺满逻辑画布，计算 `pixel / logical` 缩放传给渲染批次 |
| DPI 缩放与像素对齐 | `ui_render_batch.h/.cpp` | 新增 `setCanvasScale` / `setPixelSnap`；`addQuad` 将逻辑坐标乘缩放并 round 到物理像素（左/上/右/下四边独立取整避免相邻 quad 缝隙）；`pushClipRect` 同步缩放；`addNineSlice` 仍按逻辑尺寸切分后走同一缩放入口 |
| 测量阶段 | `ui_element.h/.cpp` | 新增 `measureSize(requested, parent_size)` 虚函数，在 `ensureLayout` 里先于位置/锚点计算执行；默认尺寸改为 `{0,0}` |
| 重入保护 | `ui_element.h/.cpp` | `m_layout_in_progress` 期间 `invalidateLayout` 直接返回；新增 `applyLayoutPosition/applyLayoutSize`（只标脏自身子树、不向上传播）供布局容器使用 |
| Label 测量 | `ui_label.h/.cpp` | `onLayout` 改为 `measureSize` 重载（0 边才采用测量值，保留显式尺寸）；`setText/setFontSize/setLineSpacing` 变化时触发重排，anchor/pivot 一次布局即可生效 |
| Image 宽高比 | `ui_image.h/.cpp` | `onLayout` 改为 `measureSize` 重载，按 contain 语义在给定框内保持 UV 宽高比，不再在布局过程中改写自身 size |
| Stack/Grid | `ui_stack_layout.cpp`、`ui_grid_layout.cpp` | 改用 `applyLayout*`，容器不再被自身布局反复标脏；Stack 支持 `Start/Center/End/Stretch` 交叉轴对齐与 padding 计算；Grid 使用 `spacing` 正确排布 |

兼容性说明：

- 布局与脚本 API（`anchor_min/anchor_max/pivot/position/size`）仍为逻辑单位，鼠标输入同为逻辑单位，命中测试与视觉保持一致；
- 脚本手动同步 root 尺寸（如 Showcase 的 `VoxelWorld/Hud.lua`）仍可用，`syncCanvas` 只在尺寸变化时触发重排；
- 脚本里原有“连续两次 `ensureLayout` 让 anchor 生效”的写法无需改动，第二次会自然成为空操作。

## 四、回归与验收

1. D3D12 / Vulkan / OpenGL 三个后端分别启动，确认 UI 方向正确且与 ImGui 调试层方向一致；
2. 100% / 125% / 150% Windows 缩放 + 窗口 resize，确认控件尺寸、位置、鼠标点击命中一致；
3. Panel + Image + 九宫格 + Label（多行、居中/右对齐）+ StackLayout（各对齐）/ GridLayout 组合截图对比，无半尺寸偏移、无相邻 quad 缝隙；
4. 检查每帧 `UIManager::update` 不再重复触发布局容器的 `onLayout`（可在 `onLayout` 打断点/计数）。

## 五、TTF 字体渲染

### 已接入的位图图集

Runtime UI 通过 Git 子模块 `engine/external/freetype` 使用 FreeType 2.15.0，版本固定在 `VER-2-15-0`。已有工作区可以通过 `git submodule update --init engine/external/freetype` 同步依赖。FreeType 采用 [FreeType Project License](../../engine/external/freetype/docs/FTL.TXT)。引擎随附的 [凤凰点阵体](../../engine/res/fonts/VonwaonBitmap-16px.ttf) 来自 KawaiiFarm 项目，作者为 Haoyu Qiu。

1. `text/font_asset.cpp` 读取项目指定字体或 `Fonts/Default.ttf`，缺字时依次查找内置凤凰点阵体和系统字体。FreeType 从内存加载 Unicode 字面。
2. `text/text_layout.cpp` 解码 UTF-8，以逻辑字号计算字形前进量、行宽和高度。标签与按钮使用同一套测量结果。空格和制表符仅推进位置。
3. `text/font_atlas.cpp` 使用字体 ID、物理字号和字形索引缓存灰度字形。每页 1024 × 1024，字形四周留 2 像素，最多 8 页。空间耗尽时按最近使用时间回收本帧未引用的页。
4. `UIRenderBatch` 为每个可见字形提交一个四边形，裁剪后再绑定图集。每个变更页每帧最多上传一次，`RenderResourceQueue::UploadMask` 将像素复制进帧命令，后续更新复用同一纹理和描述符。
5. `kUIFlagBitmapText` 标记 R8 覆盖率纹理，两条 UI 片元着色路径都从红色通道读取文字透明度。普通图片和面板保留原采样方式。

下面保留分阶段设计。当前范围为阶段 1，尚未接入 MSDF、复杂文字整形和富文本。

`UILabel` 已将原先的 5×7 ASCII 位图替换为动态字形图集，支持中英文混排。后续可扩展到 MSDF。

### 5.1 模块拆分

```text
engine/src/runtime/function/ui/text/
  font_asset.h/.cpp     字体资产：TTF/OTF 路径、像素字号范围、fallback 链
  font_atlas.h/.cpp     字形图集：页纹理、Glyph 缓存、packer、页槽位分配
  text_shaper.h/.cpp    整形：FreeType/HarfBuzz 封装，产出 glyph 序列与 metrics
  text_layout.h/.cpp    排版：换行、对齐、省略、行高/字距、固有尺寸测量
```

`UILabel` 改造后持有 `FontHandle`、`fontSize`、颜色、对齐、换行等字段；`measureSize()` 调用 `text_layout::measure()`，`onCollectRenderData()` 逐 glyph 生成 quad。

### 5.2 依赖选择

| 阶段 | 依赖 | 说明 |
|---|---|---|
| 已接入 | `FreeType` | 读取字体、计算字形度量并生成灰度位图 |
| 复杂文字整形 | `HarfBuzz` | 处理字距调整、连字、组合字符和从右向左的文字整形 |
| 清晰缩放 | `msdfgen`（离线或工具期生成） | 生成 MSDF 多通道字形图集，任意缩放不模糊 |

FreeType 由 `engine/external/freetype.cmake` 接入，HarfBuzz 和 msdfgen 留待后续阶段。

### 5.3 字体图集（FontAtlas）

- 每页使用普通 `Texture2D` 分配：bitmap 字形用 `R8_UNORM`（存 alpha），MSDF 用 `RGBA8_UNORM`；
- 通过现有 `TextureManager` / `GfxTextureManager` 的 slot 机制注册，`UIInstance.atlas_index` 存页纹理的 slot（现有 `UISceneInfo::toInstance()` 已支持；bindless 下 engine 强制 descriptor index == slot）；
- 页大小建议 2048² / 4096²，shelf 或 skyline 打包，字形之间保留 1~2px padding 防止双线性采样溢色；
- 图集页采样使用 `Bilinear + Clamp`；纯像素风字体可切换 `Point`；
- 缓存 key：`(font_id, font_size_px, glyph_index)`；`GlyphInfo` 至少包含：

```cpp
struct GlyphInfo {
    Rect uv_rect;        // 图集内归一化 UV
    UInt32 atlas_slot;   // 页纹理 slot
    Vector2f size;       // 像素尺寸
    Vector2f bearing;    // 相对基线的偏移
    Float advance;       // 水平前进
    UInt32 flags;        // bitmap / SDF / MSDF / 颜色字形等
};
```

- 缺字按 fallback 链回退（Latin -> CJK -> 图标字体 -> 缺字占位）；CJK 字量大，按需生成并做 LRU 淘汰；
- 字形 miss 发生在 `UIManager::update()`（主线程）：光栅化到 CPU 缓冲、标记图集页脏，再通过 `RenderResourceQueue` 在帧初批量上传/创建纹理，避免渲染线程读取图集时被写入或阻塞。

### 5.4 实例扩展与 Shader

复用现有 `UIInstance.flags`，无需修改 64 字节布局与输入布局：

- `flags & kUIFlagSDF`：单通道 SDF，`alpha = smoothstep(0.5 - w, 0.5 + w, tex.r)`，`w` 可用 `fwidth` 或打包参数；
- `flags & kUIFlagMSDF`：`alpha = median(tex.rgb)` 后同上；
- 默认（普通图片 / 纯色）逻辑不变；纯色继续采样 slot 0 的 1×1 白纹理；
- `ui_pass.frag` 与 `ui_pass_array.frag` 两份保持同一分支逻辑；非 bindless 路径已按连续 `atlas_index` 分批绘制，多图集页天然支持，需控制页数（每页一次 draw call）；
- 预留 `kUIFlagClipRect`：启用实例中的 `clip_rect`（目前传了但 shader 未使用），便于后续圆角/ScrollView 裁剪。

### 5.5 `UILabel` 与文本排版

- 删除 5×7 `getGlyphPattern()`；`measureSize()` 返回排版后的固有尺寸；
- `onCollectRenderData()`：按行遍历 glyph，使用 `GlyphInfo` 生成 quad（`position = 行起点 + bearing`，`size = glyph 像素尺寸`，`uv = 图集矩形`，`texture = 图集页`，`flags = 字体模式`），与现有 `UIRenderBatch` 合批；
- 像素对齐：字号取整（或 2x 光栅化后下采样），quad 走 `UIRenderBatch` 的像素对齐；
- 支持项：多行、`alignment`、`lineSpacing`、字距、自动换行、省略号、富文本（颜色/图标/粗体）；文本尺寸参与布局 Measure；
- quad 数量从“每字符最多 7×runs”（当前位图实现）降到“每字符 1 个”，显著改善批量效率。

### 5.6 分阶段实施

| 阶段 | 内容 | 验收 |
|---|---|---|
| 0（已完成） | 半尺寸偏移、投影、画布/DPI、布局测量、像素对齐修复 | 现有控件位置、文字、点击命中正确 |
| 1（已接入） | FreeType 动态 bitmap 图集，ASCII + CJK，`UILabel` 逐 glyph 输出 | 中英文任意字号正常显示，无乱码 |
| 2 | MSDF 图集 + SDF shader 分支 | 任意缩放清晰，字号变化不重建图集 |
| 3 | HarfBuzz 整形、fallback 链、换行/省略、富文本、本地化重建 | 复杂混排、多语言排版正确 |

### 5.7 风险与注意事项

- 图集纹理上传必须走渲染资源命令队列，不能在渲染提交阶段创建资源；
- 图集重排/淘汰要避免覆盖当前帧仍在引用的 UV，建议按帧延迟回收；
- 中文字库内存占用与 UV 精度：优先按需子集缓存，页数受 atlas slot 上限约束；
- SDF 需要正确的外扩 padding 与 px range，否则小字号发虚、大字号有棱角。

## 六、后续待补（本次未覆盖）

- `UILayoutLoader` 仍只解析顶层 `anchor_min/anchor_max/position/size/pivot` 与 `props`，文档样例中的 `layout` 块、`left/right/bottom`、flex 属性尚未映射；
- `UIButton` 会自动创建文字标签，默认图标仍待补充；
- 渲染深度仍依赖元素显式 `depth` + 稳定排序，容器自动 depth/zIndex 传递待做；
- 完整 Flexbox / CSS 布局（Yoga）、样式表 `.uis`、主题、九宫格/裁剪 shader 化按 `runtime-ui-framework.md` 路线推进。
