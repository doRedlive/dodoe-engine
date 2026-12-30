# 尺寸与坐标约定

[渲染参考](README.md) · [统一尺寸系统方案](../../plan/dodoe-size-system.md)

本文记录当前代码实际执行的尺寸、单位与坐标换算规则。引擎统一约定为 **1 世界单位（U）= 1 米**、**PPU 默认 100 像素/单位**、正交相机使用世界单位半高 `ortho_size`（默认 5.4 U）。历史 2D 项目（KawaiiFarm、OnlyOne、Showcase 的旧 2D 场景）在场景与项目设置中显式保留旧值（`ortho_size = 180`、项目默认 PPU = 1 或保持 100），新项目与迁移后的 Emberwild 使用标准值。方案与迁移记录见 [统一尺寸系统方案](../../plan/dodoe-size-system.md)。

## 一、尺寸分层

| 层 | 单位 | 来源 | 说明 |
|---|---|---|---|
| 窗口逻辑尺寸 | 逻辑像素 | [`Window::getWidth/getHeight`](../../../engine/src/runtime/function/window/window.h) | 宿主模式下由编辑器写入 |
| 帧缓冲像素尺寸 | 物理像素 | [`Window::getPixelSize`](../../../engine/src/runtime/function/window/window.cpp) | 决定交换链与全部渲染目标尺寸 |
| 视口 | 逻辑 + 窗口 + 像素 + 像素矩形 | [`RenderViewport`](../../../engine/src/runtime/function/render/render_view/render_viewport.h) | 见下文“渲染视口” |
| 世界 | 世界单位（1 U = 1 m） | `TransformComponent`、物理 | 3D 与 2D 共用 |
| 2D 相机 | 世界单位，`ortho_size` 定义视野 | [`Camera2D`](../../../engine/src/runtime/service/camera/camera_2d.h) / [`CameraViewport`](../../../engine/src/runtime/service/camera/camera_viewport.h) | 可见高度 = `2 × ortho_size / zoom`，默认 10.8 U |
| 精灵 / 瓦片 | 世界单位 = 像素 ÷ PPU | [`Sprite`](../../../engine/src/runtime/function/render/pixel2d/sprite.h)、[`TilemapComponent`](../../../engine/src/runtime/function/world/components/tilemap/tilemap_component.h) | PPU 统一默认 100，可按项目、贴图覆盖 |
| 2D 物理 | 世界单位 | [`Physics2DBackend`](../../../engine/src/runtime/function/physics/physics2d_backend.cpp) | 不做像素/米换算，按 1 U ≈ 1 m 调参 |
| UI | 逻辑像素 + 画布缩放 | [`UIManager`](../../../engine/src/runtime/function/ui/ui_manager.cpp) | 提交时乘 `像素 / 逻辑` |
| ImGui | 逻辑像素 + 内容缩放 | [`imgui_style.h`](../../../engine/src/runtime/function/ui/imgui/imgui_style.h) | 内容缩放夹取到 1.0–1.35 |

## 二、窗口、帧缓冲与视口

### 2.1 尺寸采集

- [`RenderSystem::submitFrame`](../../../engine/src/runtime/function/render/render_system.cpp) 每帧把 `window->getWidth()/getHeight()` 写入 `window_size`，把 `window->getPixelSize()` 写入 `pixel_size`，并对每个 `RenderViewTarget` 调用 `resize(window_size, pixel_size)`。
- Standalone 模式下窗口逻辑尺寸来自 GLFW 创建参数，像素尺寸来自 `glfwGetFramebufferSize`；宿主模式下两者都由编辑器注入。
- 编辑器里 [`SceneSurface`](../../../engine/src/editor/ui/shell/SceneSurface.cpp) 以控件宽高作为逻辑尺寸，以 `round(宽高 × devicePixelRatio)` 作为像素尺寸并上报 DPR；[`RuntimeBackend::applyPendingMetrics`](../../../engine/src/editor/backend/RuntimeBackend.cpp) 把它们写入窗口、场景视口目标和 `EditorCamera` 视口。

### 2.2 渲染分辨率

- 交换链 extent 跟随 `pixel_size`。`RenderSystem::prepareRenderTargets` 发现交换链尺寸与 `pixel_size` 不一致时，等待 GPU 空闲、回收旧帧槽、重建交换链并通知管线 `onResize`。
- 所有临时渲染目标都以 `swapchain_extent` 创建（如 Sprite、UI、Opaque、GBuffer、Shadow、PostProcess、Present 等 pass）。全仓库没有渲染缩放、动态分辨率或超分开关；[`RenderSettings`](../../../engine/src/runtime/function/render/render_settings.h) 只提供 MSAA/FXAA/TAA 等抗锯齿模式。

### 2.3 RenderViewport

[`RenderViewport`](../../../engine/src/runtime/function/render/render_view/render_viewport.cpp) 保存：

- `m_logical_size`（默认 640×360）
- `m_window_size` / `m_pixel_size`
- `m_viewport`（像素矩形）与 `m_viewport_size`

要点：

- `computeLetterboxMetrics` 计算了 `scale = min(pixel / logical)`，但返回的 `viewport` 仍是整块像素矩形，`scale` 也未被使用，因此 **letterbox/等比裁切当前不生效**；各 pass 的 `BuildViewportState` 取 `RenderViewport` 给出的像素矩形，缺省回落到交换链 extent。
- 默认视图目标由 [`RenderViewManager::createDefaultViewTarget`](../../../engine/src/runtime/function/render/render_view/render_view_manager.cpp) 创建，`logical` 固定为 640×360，`resize` 只更新 window/pixel。只有编辑器的场景目标会显式 `setLogicalSize`。
- TAA 抖动按 `m_viewport_size`（像素）计算 Halton 偏移并叠加到投影矩阵。
- `Window2World` 把窗口逻辑坐标乘以 `pixel / window` 得到像素坐标，再用视口矩形归一化后求逆 VP；其中 logical 归一化在数学上抵消。

### 2.4 视图与渲染管线

- 管线类型见 [`RenderingPipelineType`](../../../engine/src/runtime/function/render/render_settings.h)：`Forward / ForwardPlus / Deferred / DeferredPlus / Only2D / OnlyGUI`。`EngineMode::TwoD` 选 `Only2D`，`EngineMode::GUI` 选 `OnlyGUI`。
- 3D 管线（Forward / Deferred）与 Only2D 都会添加 SpriteFeature；[`RenderViewFamily::buildVisiblePrimitives`](../../../engine/src/runtime/function/render/render_view/render_view_family.cpp) 在每个视图上同时收集可见网格和可见精灵。
- 精灵 pass 在存在场景深度时启用深度测试（`LessOrEqual`、不写深度），否则关闭深度测试。

## 三、3D 尺寸

### 3.1 相机

[`CameraComponent`](../../../engine/src/runtime/function/world/components/camera_component.h) 字段与默认值：

| 字段 | 默认值 | 说明 |
|---|---|---|
| `type` | `Orthographic` | `None / Perspective / Orthographic` |
| `ortho_size` | 5.4 | 正交视野半高，单位世界单位；范围 0.001–100000 |
| `zoom` | 1 | 正交视野倍率，可见半高 = `ortho_size / zoom` |
| `fov` | 60 | 垂直视场角（度），范围 1–179 |
| `near_plane` | 0.01 | 范围 0.001–1000 |
| `far_plane` | 1000 | 范围 1–100000 |
| `background` | 白色 | |

[`CameraRunSystem::update`](../../../engine/src/runtime/function/world/systems/camera_run_sys.cpp) 每帧为每个激活相机选择 `Camera3D`（透视）或 `Camera2D`（其余类型）服务计算视图与投影：

- 透视（[`Camera3D`](../../../engine/src/runtime/service/camera/camera_3d.cpp)）：由 Transform 及其父级累积出世界位置，按 `rotation`（x 为俯仰，y 为偏航）计算朝向并构造 `LookAt`，投影为 `Math::Perspective(radians(fov), aspect, near_plane, far_plane)`，**宽高比 `aspect` 直接取帧缓冲像素宽高比**。其中 [`Math::Perspective`](../../../engine/src/runtime/core/math/math.h) 转发 `glm::perspective`。`Camera3D` 还提供世界坐标与屏幕坐标互转、指针视口判断。
- 正交（[`Camera2D`](../../../engine/src/runtime/service/camera/camera_2d.cpp)）：由 Transform 及父级累积出 XY 中心，眼睛固定在 `(x, y, 10)`、朝 `-Z`，忽略相机自身的 Z 与旋转；投影为 `Math::Ortho(-half.x, half.x, -half.y, half.y, near, far)`，`half` 来自 [`CameraViewport::getOrthoHalfExtent(ortho_size, zoom)`](../../../engine/src/runtime/service/camera/camera_viewport.cpp)，即 `half_height = ortho_size / zoom`、`half_width = half_height × aspect`。
- 带 `PrimaryCamera` 标签的相机排在前面。

已知限制：正交类型（包括 3D 正交）共用同一套 `ortho_size` 规则，眼睛位置固定为相机 XY 与 z = 10、朝 `-Z`。

### 3.2 投影约定

- 运行时相机走 `glm::perspective` / `glm::ortho`；仓库构建配置中未定义 `GLM_FORCE_DEPTH_ZERO_TO_ONE`。
- 编辑器相机走 `glm::perspectiveRH_ZO` / `glm::orthoRH_ZO`，UI pass 走 `OrthoRH_ZO`，方向光阴影走 `OrthoRH_ZO`。
- 基线渲染器在开启反向后使用 `MakeReversedZProjection` 改写投影。

### 3.3 编辑器相机与拾取

[`EditorCamera`](../../../engine/src/editor/backend/EditorCamera.cpp)：

- 透视 `fov = 60`，`perspectiveRH_ZO(0.1, 10000)`，宽高比由 `setViewportSize(logicalW, logicalH)` 注入。
- Orbit2D 正交：`orthoZoom` 表示可见世界高度，`orthoRH_ZO(-100, 100)`；平移速度与 `pixelsToWorld` 按逻辑视口高度计算。
- 拾取请求在 [`RuntimeBackend::requestPick`](../../../engine/src/editor/backend/RuntimeBackendPicking.cpp) 中把逻辑屏幕坐标乘以 DPR 转为像素请求。
- Game 视图的宽高比选项（Free/16:9/4:3/1:1）只在 [`EditorWindow::updateViewportHostGeometry`](../../../engine/src/editor/ui/shell/EditorWindow.cpp) 里按比例裁切宿主渲染表面；运行时相机的宽高比始终跟随实际帧缓冲。

### 3.4 3D 模型导入尺寸

[`ModelImporter`](../../../engine/src/runtime/resource/asset/importer/model_importer.cpp) 的导入设置新增 `unitScale`（默认 `1.0`）。[`MeshBlob::BuildMeshImport`](../../../engine/src/runtime/resource/parser/mesh_blob.cpp) 用 Assimp 读取并启用 `aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace | aiProcess_JoinIdenticalVertices`，并按 `unitScale` 一次性烘焙：

- 顶点坐标 × `unitScale`；节点、骨骼绑定姿态、动画位移通道的平移 × `unitScale`；旋转与缩放分量保持不变（几何与平移同时缩放即得到整体缩放）。
- `MeshSection::world` 记录缩放后的节点世界矩阵；[`Mesh::Create`](../../../engine/src/runtime/function/render/mesh_draw/mesh.cpp) 的包围盒来自缩放后的顶点。
- 导入结果尺寸 = 源文件尺寸 × `unitScale`，不做自动归一化。`.gltf/.glb` 按规范以米为单位，使用默认 `1.0`；`.obj/.fbx` 由项目在导入设置里显式填写 `unitScale`。
- 修改 `unitScale` 后导入签名变化会触发重新导入并重写 `.domesh` 缓存；[`MeshBlob::load`](../../../engine/src/runtime/resource/parser/mesh_blob.cpp) 在缓存缺失时会从 `.meta` 读取 `unitScale` 再重建。
- [`SceneImporter::ImportModel`](../../../engine/src/runtime/service/world/scene_importer.cpp) 新建根实体并把各 `MeshNode` 作为子实体应用位置/旋转/缩放（节点平移已按 `unitScale` 烘焙）。

Showcase 项目里源模型实测（取自各 `.gltf` 的 POSITION accessor 范围；多子网格模型取子网格最大值，未乘节点变换；默认 `unitScale = 1.0` 时导入结果即该尺寸）：

| 模型 | 原始网格尺寸（世界单位 / 米） | ModelTest 场景缩放 | 场景内高度约 |
|---|---|---|---|
| Avocado | 0.0426 × 0.0629 × 0.0276 | 430 | 27 |
| BoomBox | 0.0198 × 0.0195 × 0.0202 | 1340 | 27 |
| WaterBottle | 0.1089 × 0.2604 × 0.1089 | 103.7 | 27 |
| Duck | 165.48 × 154.04 × 115.25 | 0.16 | 25 |
| Suzanne | 2.67 × 1.92 × 1.63 | 10 | 19 |
| DamagedHelmet | 1.89 × 2.00 × 1.80 | 13.5 | 27 |
| CesiumMilkTruck | 4.87 × 2.79 × 2.32 | 5.55 | 15.5 |
| AntiqueCamera | 5.96 × 9.51 × 4.56 | 2.13 | 20 |
| Lantern | 15.49 × 25.66 × 4.63 | 1.05 | 27 |

这些手调缩放说明源文件单位本身并不统一；Showcase 通过场景 Transform 缩放维持原有展示布局，新导入模型则按米制原尺寸落盘，需要其他尺寸时在场景或导入设置中显式调整。

### 3.5 3D 物理

- 3D 使用 Jolt，重力默认 `(0, -9.81, 0)`（可在项目设置 `Physics.gravity` 中覆盖），物理形状与变换直接使用世界单位，没有单位换算或缩放系数。

## 四、2D 尺寸

### 4.1 正交相机

相机尺寸服务位于 `runtime/service/camera`：[`CameraViewport`](../../../engine/src/runtime/service/camera/camera_viewport.cpp) 从当前窗口取 `size`（逻辑尺寸）与 `pixels`（帧缓冲像素尺寸），[`Camera2D`](../../../engine/src/runtime/service/camera/camera_2d.cpp) 负责正交矩阵与坐标换算，[`Camera3D`](../../../engine/src/runtime/service/camera/camera_3d.cpp) 负责透视矩阵与坐标换算。

[`CameraViewport::getOrthoHalfExtent`](../../../engine/src/runtime/service/camera/camera_viewport.cpp)：

- `half_height = ortho_size / zoom`（`ortho_size` 默认 5.4，非法时回落 5.4；`zoom` 非法按 1），`aspect = pixels.x / pixels.y`（无效时 16:9），`half_width = half_height × aspect`。
- 默认 `ortho_size = 5.4`、zoom = 1 时可见 **10.8 世界单位高**，16:9 下为 19.2 × 10.8 世界单位；zoom 翻倍时可见范围减半。世界视野与分辨率无关，只随 `ortho_size`、zoom 与宽高比变化。
- `Camera2D::getWorldSize()` 返回 `2 × halfExtent`，即当前视口下可见的世界宽高。
- `Camera2D::convertScreenToWorld` / `convertWorldToScreen` 使用逻辑尺寸换算；鼠标坐标与屏幕输出均为逻辑像素，屏幕左上为原点，世界 Y 向上。相机中心取实体及其父级 Transform 的累积位置。
- [`Lua Camera 绑定`](../../../engine/src/runtime/function/script/lua/lua_script_bindings_camera.cpp) 只对正交相机提供 `screenToWorld`、`worldToScreen`、`getViewportRect`（返回逻辑尺寸宽高）、`getAspect`、`getWorldSize`、`isPointerInViewport`；透视相机或无效句柄时坐标换算返回 `nil`、`getWorldSize()` 返回零向量。
- 历史 2D 场景（KawaiiFarm、OnlyOne、Showcase 的 `Test2D`/`DesktopPet`/`NewTest`）在场景里显式保存 `ortho_size = 180`，保持原来的 `360 / zoom` 视野；Emberwild 已迁移为米制（`ortho_size = 1.8`、世界坐标 ×0.01、PPU 100）。

### 4.2 精灵尺寸与 PPU

- 运行时精灵不是独立资产：`ResourceManager::loadSprite` 要求资产类型为 `Texture`，从对应 `.meta` 读取 `settings.pixelsPerUnit` 与 `sprites[]` 切片项构造 [`Sprite`](../../../engine/src/runtime/function/render/pixel2d/sprite.h)。
- `Sprite::getNaturalSize()` = `UV 跨度 × 纹理像素尺寸 / PPU`，PPU 非法时回落 `kDefaultPixelsPerUnit`（100）。
- [`SpriteRendererRunSystem::syncSpriteRenderer`](../../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp) 把 `natural size` 乘进实体世界矩阵，因此精灵世界尺寸 = `源像素尺寸 / PPU × Transform.scale`。
- `pivot` 默认 `(0, 0)`。世界矩阵为 `W × S(natural) × T(-pivot)`，实例中心偏移为 `-pivot × natural size`，即 pivot 按 natural size 归一：`(0, -0.5)` 在任意尺寸精灵上都落在底边中点，`(0, 0)` 为中心。

PPU 统一规则：

| 设置 | 默认值 | 说明 |
|---|---|---|
| [`sprite.h`](../../../engine/src/runtime/function/render/pixel2d/sprite.h) `kDefaultPixelsPerUnit` | 100 | 唯一引擎兜底常量 |
| [`import_settings_io.h`](../../../engine/src/runtime/resource/asset/importer/import_settings_io.h) `SpriteMeta::ppu` | 100 | 切片条目缺省值；加载时回落到项目默认 |
| [`texture_asset.h`](../../../engine/src/runtime/resource/asset/types/texture_asset.h) `m_ppu` | 100 | 无 meta 时与默认设置一致 |
| [`texture_importer.h`](../../../engine/src/runtime/resource/asset/importer/texture_importer.h) / [`sprite_importer.h`](../../../engine/src/runtime/resource/asset/importer/sprite_importer.h) 新资产默认设置 | `ProjectSettings` 的 `2D.default_pixels_per_unit`（缺省 100） | 项目级覆盖 |
| [`resource_manager.cpp`](../../../engine/src/runtime/resource/resource_manager.cpp) `loadSprite` 无 meta 回落 | 项目默认 | |
| [`tilemap_component.h`](../../../engine/src/runtime/function/world/components/tilemap/tilemap_component.h) `pixels_per_unit` | 新组件取项目默认（引擎缺省 100） | 场景已有字段优先 |

项目配置位于 `<项目>/ProjectSettings/ProjectSettings.json`：

```json
{
    "2D": {
        "default_pixels_per_unit": 100.0
    }
}
```

当前项目取值：

- **Emberwild**：`default_pixels_per_unit = 100`；5 张贴图 meta 全部为 100；场景相机 `ortho_size = 1.8`；世界坐标、贴图帧尺寸已从像素迁移为米（1 px = 0.01 U）。
- **KawaiiFarm / OnlyOne**：`default_pixels_per_unit = 1`；历史贴图 meta 保持原有 100 或 1；历史场景相机显式 `ortho_size = 180`；瓦片地图组件缺省字段按项目默认得到 PPU 1（16×16 像素格 = 16×16 世界单位）。
- **Showcase**：项目默认 PPU 为引擎缺省 100；`Test2D`、`DesktopPet`、`NewTest` 相机显式 `ortho_size = 180`，`grm.jpg`（175×123 px、PPU 100）自然尺寸 1.75×1.23 世界单位，在 360 单位高的视野里约占屏高 0.34%；3D 相机使用自动视口宽高比。

### 4.3 精灵在 3D 管线中的绘制

- 精灵顶点着色器 [`sprite_pass.vert`](../../../engine/res/shaders/ui/sprite_pass.vert) 把本地 XY 平面四边形变换到世界坐标 `(position.x, position.y, worldZ)`，再乘视图投影矩阵。
- 存在场景深度时，精灵 pass 读取深度并启用 `LessOrEqual` 深度测试、关闭深度写入；无深度时关闭深度测试。光栅状态为不剔除（`setCullNone`）。
- 着色器支持 `kSpriteFlagBillboard`（`1 << 9`）分支，按相机右/上向量构造面向相机的四边形；但 [`SpriteRendererRunSystem`](../../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp) 只设置水平翻转标志，`SpriteRendererComponent` 也没有 billboard 字段，因此当前所有精灵都以世界 XY 平面四边形绘制。
- `depth` 字段叠加到世界 Z 上（`position.z + depth`）。

### 4.4 瓦片地图

- `TilemapComponent::getCellSize()` = `(tile_width, tile_height) / pixels_per_unit`。
- [`tile_render_geometry.h`](../../../engine/src/runtime/function/render/pixel2d/tile_render_geometry.h) 按 `瓦片像素 / 地图 PPU` 计算瓦片世界尺寸；图层 `offset_x/offset_y` 为 Y 向上的像素偏移，渲染时除以地图 PPU；斜切/对角瓦片交换显示宽高。
- 详见 [tilemap.md](tilemap.md)。

### 4.5 2D 物理

- [`PhysicsSystem::initialize`](../../../engine/src/runtime/function/physics/physics_system.cpp) 读取项目物理设置，重力缺省 `-9.8`，2D 世界重力为 `(0, gravity)`。
- [`Physics2DBackend`](../../../engine/src/runtime/function/physics/physics2d_backend.cpp) 直接以世界单位创建 Box2D 形状，碰撞体尺寸与偏移乘以 `transform.scale`；没有 pixels-per-meter 换算。按标准 1 U ≈ 1 m 调参；像素风项目把 PPU 设为瓦片像素数，使角色约 1–2 U 高。

## 五、UI 尺寸

- [`UIManager::syncCanvas`](../../../engine/src/runtime/function/ui/ui_manager.cpp) 每帧执行：
  - 把所有 UI 窗口 root 尺寸同步为窗口逻辑尺寸；
  - 计算 `canvasScale = (pixel.x / logical.x, pixel.y / logical.y)` 传给 [`UIRenderBatch`](../../../engine/src/runtime/function/ui/ui_render_batch.cpp)；
  - 应用 `m_pixel_perfect`（默认开启）。
- [`UIElement`](../../../engine/src/runtime/function/ui/ui_element.cpp)：布局、锚点（归一化 0–1）、pivot（归一化 0–1）、`position/size`、padding/margin 全部使用逻辑单位。锚点拉伸时 `layout_size = parent_size × (anchorMax − anchorMin) + size`。
- `UIRenderBatch::addQuad` 把位置和尺寸乘以 `canvasScale`；开启像素对齐时分别对左/上/右/下四边取整。裁剪矩形同步缩放，九宫格 margins 按逻辑尺寸切分后走同一缩放入口。
- 文本字形位图按 `font_size × canvasScale.y` 栅格化（夹取 1–512 像素），但步进和布局保持逻辑单位。
- [`UIPass`](../../../engine/src/runtime/function/render/render_pipeline/passes/render_ui_pass.cpp) 使用视图像素矩形做 `OrthoRH_ZO(0, width, height, 0, 0, 1)` 投影（OpenGL 下翻转 Y）；[`BaselineUIPass`](../../../engine/src/runtime/service/reference/passes/baseline_ui_pass.cpp) 使用整块 extent。
- 当前没有 CanvasScaler、参考分辨率、`matchWidthOrHeight` 或 SafeArea 实现；相关设计仍停留在 [Runtime UI 框架方案](../../plan/runtime-ui-framework.md)。
- ImGui 使用 GLFW 的 `glfwGetWindowContentScale`，夹取到 1.0–1.35 后同时缩放字号与样式尺寸。

## 六、脚本可见的尺寸接口

| 对象 | 接口 | 单位 |
|---|---|---|
| `Window` | `getWidth()/getHeight()` | 逻辑像素 |
| `Window` | `getPixelSize()` | 帧缓冲物理像素 |
| `Window` | `setSize` / `setPixelSize` | 逻辑尺寸 / 宿主模式像素尺寸 |
| 正交 `CameraComponent` | `screenToWorld` / `worldToScreen` / `getViewportRect` / `getAspect` / `getWorldSize` / `isPointerInViewport` | 逻辑像素 ↔ 世界单位（`ortho_size / zoom` 视野）；`getAspect` 为视口像素宽高比 |
| `CameraComponent` | `ortho_size` / `zoom` / `fov` / `near_plane` / `far_plane` | 世界单位 / 倍率 / 度 / 世界单位 / 世界单位 |
| `TilemapComponent` | `pixels_per_unit` | 像素 / 世界单位 |
| `SpriteRendererComponent` | `pivot` / `depth` / `sorting_layer` / `order_in_layer` | 相对 natural size 的比例 / 世界 Z / 排序键 |

其他输入（鼠标位置、UI 命中测试）统一使用窗口逻辑坐标。

## 七、当前限制

| 现象 | 说明 |
|---|---|
| UI 不同分辨率下比例不一致 | 只有逻辑像素与像素对齐，没有参考分辨率缩放（CanvasScaler 未实现） |
| 视口 letterbox 不生效 | `RenderViewport` 未使用等比缩放结果，视口恒为全屏像素；3D 透视由帧缓冲宽高比自动适配，不会拉伸 |
| 深度约定不统一 | 运行时相机走 `glm::perspective/ortho`，编辑器/UI/阴影走 `*_ZO`，基线渲染器再转反向 Z |
| 历史 2D 项目仍是像素世界 | KawaiiFarm、OnlyOne 与 Showcase 旧场景显式保留 `ortho_size = 180` 与旧 PPU；新资产默认按各自项目设置 |
| 3D 正交相机视野固定 Z 朝向 | 正交类型共用 `ortho_size` 且眼睛固定在相机 XY、z = 10、朝 -Z |
| 精灵不自动面向相机 | billboard 分支存在于着色器，但组件未暴露开关，精灵按 XY 世界平面绘制 |
| 像素完美需自行换算 | 取 `zoom = 视口像素高度 / (2 × ortho_size × PPU × N)` 可得到 1 美术像素 = N 屏幕像素 |
