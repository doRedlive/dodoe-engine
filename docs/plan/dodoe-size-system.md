# 统一尺寸系统方案

[文档中心](../README.md) · [模块参考](../reference/README.md) · [当前尺寸约定](../reference/rendering/size-and-units.md)

状态：核心项已落地（2026-12-30）。已确认并实现：默认 `ortho_size = 5.4`、PPU 统一默认 100 与项目级 `2D.default_pixels_per_unit`、移除 `CameraComponent.aspect_ratio` 改由视口像素宽高比自动推导、模型导入 `unitScale` 烘焙进网格数据、Emberwild 迁为米制，KawaiiFarm/OnlyOne/Showcase 用显式旧值保留画面。当前行为以 [尺寸与坐标约定](../reference/rendering/size-and-units.md) 为准。

## 一、落地前的现状（记录）

- 3D 模型导入不换算单位、不归一。[`MeshBlob::BuildMeshImport`](../../engine/src/runtime/resource/parser/mesh_blob.cpp) 用 Assimp 读入后直接保留顶点与节点变换；Showcase 的 ModelTest 用 430、1340、103.7、0.16 等手工缩放把不同来源的模型凑到同一展示尺度，源模型从 0.02 单位（BoomBox）到 165 单位（Duck）不等。
- 精灵世界尺寸 = `像素 / PPU`，但 PPU 默认值曾有 10、100、1 三套：运行时兜底 10、导入默认 100、瓦片地图默认 1，且无 meta 时 `TextureAsset` 停在 10。
- 2D 正交相机曾固定 `180 / zoom` 半高（zoom = 1 可见 360 世界单位），与“1 单位 = 1 米、PPU 100”冲突：175×123 的 `grm.jpg` 在 PPU 100 下只有 1.75×1.23 U，在 360 单位高视野里不足屏高 0.4%；KawaiiFarm 则把贴图 meta 手动设 PPU 1、瓦片保持 1 才让像素世界成立。
- 透视相机的 `aspect_ratio` 是固定字段，不随视口像素尺寸更新。
- 复核 `pivot`：世界矩阵为 `W × S(natural) × T(-pivot)`（`glm::translate` 为右乘），偏移量实际是 `-pivot × natural size`，现有实现已经按 natural size 归一，无需修改代码（早期调研中“pivot 未归一”的判断已更正）。

## 二、标准（已确认）

> **1 世界单位（U）= 1 米；PPU = 每世界单位像素数，统一默认 100；2D 相机用世界单位半高 `ortho_size` 定义视野，默认 5.4 U；UI 使用逻辑像素，不参与世界单位。**

### 2.1 世界单位

| 约定 | 值 |
|---|---|
| 1 U | 1 米 |
| 手性 / 上方向 | 右手系，+Y 向上 |
| 相机默认朝向 | 沿 -Z 观察；glTF 正面为 +Z，导入后正对默认相机 |
| 物理单位 | 3D（Jolt）与 2D（Box2D）按 1 U ≈ 1 m，默认重力 -9.8 U/s² |
| 默认 3D 相机 | 垂直 `fov` 60°，near 0.01 U，far 1000 U；宽高比自动取帧缓冲像素宽高比 |
| 默认窗口 | 1920×1080（可配置，逻辑尺寸与帧缓冲像素分开处理） |

常见基准：

| 内容 | 世界尺寸 | 说明 |
|---|---|---|
| 1 米方块 | 1 × 1 × 1 U | 尺寸基准 |
| 成年人 | 1.7–1.8 U 高 | 180 px 贴图在 PPU 100 下正好 1.8 U |
| 门 | 约 2.1 U 高 | |
| 像素画单格 | 1 U（推荐） | 16 px 瓦片配 PPU 16 |

### 2.2 3D 模型导入

- 导入设置 `unitScale`（默认 `1.0`），在 [`ModelImporter::getDefaultSettings`](../../engine/src/runtime/resource/asset/importer/model_importer.cpp) 中声明并在导入时读取。
- `.gltf` / `.glb` 按规范以米为单位，保持原值（`unitScale = 1.0`），不做自动归一化。
- `.obj` / `.fbx` 不猜单位：由项目在导入设置里显式填写 `unitScale`（例如厘米源文件填 0.01），默认 `1.0`。
- 换算在 [`MeshBlob::BuildMeshImport`](../../engine/src/runtime/resource/parser/mesh_blob.cpp) 生成 blob 时一次完成：
  - 顶点位置 × `unitScale`；
  - 节点层级、骨骼绑定姿态、动画位移通道的局部平移 × `unitScale`，旋转与缩放分量不变（顶点与平移同步缩放即整体缩放，且不会沿层级重复累积）；
  - 节点世界矩阵与 `MeshSection::world` 的平移列同步缩放，包围盒来自缩放后的顶点。
- 修改 `unitScale` 会改变导入签名并触发重新导入重写 `.domesh` 缓存；`MeshBlob::load` 在缓存缺失时从 `.meta` 读取 `unitScale` 重建。
- 不做自动归一化；源模型真实尺寸即为导入结果，例如 `Avocado.gltf` 为 0.043 × 0.063 × 0.028 U。Showcase 现有手工 Transform 缩放按原样保留。

### 2.3 精灵、纹理与瓦片（PPU）

- **PPU 唯一定义：每世界单位像素数（px/U）。**
- **统一默认 100**：100×100 px 贴图作精灵 = 1 × 1 U，与 1 米方块同级。
- 世界尺寸公式：`natural_size(U) = 切片像素尺寸 / PPU`，`世界尺寸 = natural_size × Transform.scale`。
- 项目级默认：`ProjectSettings.json` 的 `2D.default_pixels_per_unit`（缺省 100）；单贴图 `.meta` 的 `pixelsPerUnit` 与 `sprites[].ppu` 覆盖项目值。
- 运行时与导入共用同一默认：
  - [`sprite.h`](../../engine/src/runtime/function/render/pixel2d/sprite.h) `kDefaultPixelsPerUnit = 100`；
  - [`import_settings_io.h`](../../engine/src/runtime/resource/asset/importer/import_settings_io.h) `SpriteMeta::ppu = 100`，加载切片条目缺省回落项目默认；
  - [`texture_asset.h`](../../engine/src/runtime/resource/asset/types/texture_asset.h) `m_ppu` 初值 100，无 meta 时与默认一致；
  - [`texture_importer.h`](../../engine/src/runtime/resource/asset/importer/texture_importer.h) / [`sprite_importer.h`](../../engine/src/runtime/resource/asset/importer/sprite_importer.h) 新资产默认设置读取项目值；
  - [`resource_manager.cpp`](../../engine/src/runtime/resource/resource_manager.cpp) `loadSprite` 无 meta 时使用项目默认；
  - [`tilemap_component.h`](../../engine/src/runtime/function/world/components/tilemap/tilemap_component.h) 新组件构造时取项目默认，`getPixelsPerUnit()` 非法值回落项目默认；序列化已有字段优先，旧场景缺字段时沿用项目默认。
- 瓦片地图与精灵同一规则：16 px 格子配 PPU 16 → 1 × 1 U；配 PPU 100 → 0.16 × 0.16 U。图层像素偏移继续除以地图 PPU。
- `pivot` 保持现有归一语义：`(0, 0)` 为中心，`(0, -0.5)` 为底边中点，与精灵尺寸无关。
- 精灵放进 3D 世界：沿用同一世界单位与 XY 平面世界四边形。100×100 px、PPU 100 的精灵为 1×1 U，与 1 米方块同尺寸；放在 3D 场景里会被场景深度遮挡。

### 2.4 2D 正交相机

- `CameraComponent.ortho_size`：正交视野**半高**，单位 U，默认 **5.4**（1080p + PPU 100、zoom 1 时 1 美术像素 = 1 屏幕像素）；`zoom` 保留为倍率。
- 可见高度 = `2 × ortho_size / zoom`，可见宽度 = 可见高度 × 帧缓冲像素宽高比。
- 默认视野：ortho_size 5.4、zoom 1 时可见 10.8 U 高（1080 设计像素 @ PPU 100），16:9 下宽 19.2 U。
- 屏幕坐标换算保持结构（逻辑像素、左上原点、世界 Y 向上），半高由 `180 / zoom` 换成 `ortho_size / zoom`；`getWorldSize()`、`getOrthoHalfExtent` 同步。
- 像素完美换算：希望 1 个美术像素 = N 个屏幕像素时，`zoom = 视口像素高度 / (2 × ortho_size × PPU × N)`。
  - 1920×1080、PPU 100、ortho_size 5.4、zoom 1 → 1:1；
  - 3840×2160、PPU 100、ortho_size 5.4、zoom 2 → 1:2。
- 2D 物理按 1 U ≈ 1 m 调参；像素风项目把 PPU 设为瓦片像素数，使角色约 1–2 U 高。

### 2.5 3D 透视相机

- `CameraComponent.aspect_ratio` 字段已移除；[`Camera3D`](../../engine/src/runtime/service/camera/camera_3d.cpp) 的投影、`getAspect()` 与屏幕坐标换算统一使用 `CameraViewport::getAspect()`（帧缓冲像素宽高比，无有效像素时回落 16:9）。
- `fov` 继续为垂直视场角（度）；`near_plane` / `far_plane` 单位为 U。
- 正交类型（2D 与 3D 正交）统一使用 `ortho_size / zoom`。

### 2.6 UI

- UI 继续使用逻辑像素，不走 PPU、不参与世界单位换算；DPR 缩放与像素对齐保持现状。参考分辨率缩放属于 [Runtime UI 框架方案](runtime-ui-framework.md) 的 CanvasScaler，不在本次范围内。

## 三、换算速查

| 内容 | 设置 | 世界尺寸 |
|---|---|---|
| 1 米方块 | 米制 glTF，unitScale 1 | 1 × 1 × 1 U |
| Avocado.gltf | 默认导入 | 0.043 × 0.063 × 0.028 U |
| 100×100 px 贴图作精灵 | PPU 100 | 1 × 1 U |
| 175×123 px `grm.jpg` | PPU 100 | 1.75 × 1.23 U |
| 180 px 高角色精灵 | PPU 100 | 1.8 U 高 |
| 24 px 高像素角色 | PPU 16 | 1.5 U 高 |
| 16×16 px 瓦片 | 地图 PPU 16 | 1 × 1 U |
| 16×16 px 瓦片 | 地图 PPU 100 | 0.16 × 0.16 U |
| 2D 相机 16:9，ortho_size 5.4，zoom 1 | PPU 100 | 19.2 × 10.8 U（1080 设计像素高） |
| 2D 相机 1080p 像素完美 | ortho_size 5.4，PPU 100，zoom 1 | 1 美术像素 = 1 屏幕像素 |

挑选 PPU：让 `N` 像素的图在世界里占 `L` 米，取 `PPU = N / L`；把图调到目标尺寸取 `scale = 目标 U × PPU / 像素尺寸`。

## 四、落地改动

| 项 | 位置 | 改动 |
|---|---|---|
| PPU 单一默认 | [`sprite.h`](../../engine/src/runtime/function/render/pixel2d/sprite.h)、[`import_settings_io.h`](../../engine/src/runtime/resource/asset/importer/import_settings_io.h)、[`texture_asset.h`](../../engine/src/runtime/resource/asset/types/texture_asset.h) | 兜底常量与结构默认统一为 100 |
| PPU 项目默认 | [`project_settings.h`](../../engine/src/runtime/core/project/project_settings.h)、[`project_settings.cpp`](../../engine/src/runtime/core/project/project_settings.cpp) | 新增 `Scene2DSettings` 与 `2D.default_pixels_per_unit` 读写、`getDefaultPixelsPerUnit()` |
| 导入/加载回落 | [`texture_importer.h`](../../engine/src/runtime/resource/asset/importer/texture_importer.h)、[`sprite_importer.h`](../../engine/src/runtime/resource/asset/importer/sprite_importer.h)、[`import_settings_io.cpp`](../../engine/src/runtime/resource/asset/importer/import_settings_io.cpp)、[`resource_manager.cpp`](../../engine/src/runtime/resource/resource_manager.cpp) | 新资产默认与无 meta / 无 ppu 切片回落到项目默认 |
| 瓦片 PPU 默认 | [`tilemap_component.h`](../../engine/src/runtime/function/world/components/tilemap/tilemap_component.h) | 新组件取项目默认；非法值回落项目默认；字段加 Range/Tooltip，`schema` 已重新生成 |
| 2D 相机尺寸 | [`camera_component.h`](../../engine/src/runtime/function/world/components/camera_component.h)、[`camera_viewport.h`](../../engine/src/runtime/service/camera/camera_viewport.h)、[`camera_viewport.cpp`](../../engine/src/runtime/service/camera/camera_viewport.cpp)、[`camera_2d.cpp`](../../engine/src/runtime/service/camera/camera_2d.cpp) | 新增 `ortho_size = 5.4`；`getOrthoHalfExtent(ortho_size, zoom)` 与坐标换算、`getWorldSize` 跟随 |
| 3D 相机宽高比 | [`camera_component.h`](../../engine/src/runtime/function/world/components/camera_component.h)、[`camera_3d.cpp`](../../engine/src/runtime/service/camera/camera_3d.cpp) | 移除 `aspect_ratio`；投影、`getAspect`、屏幕换算改用 `CameraViewport::getAspect()` |
| 模型导入换算 | [`model_importer.h`](../../engine/src/runtime/resource/asset/importer/model_importer.h)、[`model_importer.cpp`](../../engine/src/runtime/resource/asset/importer/model_importer.cpp)、[`mesh_blob.h`](../../engine/src/runtime/resource/parser/mesh_blob.h)、[`mesh_blob.cpp`](../../engine/src/runtime/resource/parser/mesh_blob.cpp) | 新增 `unitScale = 1.0` 并烘焙进顶点、节点/骨骼/动画平移与缓存重建路径 |
| 默认场景 | [`DefaultScene.h`](../../engine/src/editor/core/document/DefaultScene.h) | 相机不再写 `aspect_ratio`，写入 `ortho_size = 5.4` |
| 生成产物 | 反射、序列化、Lua/Python/C# 绑定、[`components.md`](../reference/modules/components.md) | 通过 `DodoePreCompile` 重新生成；`components.md` 同步 `ortho_size` 与瓦片提示，移除 `aspect_ratio` |
| 脚本 | [`DesktopPet.lua`](../../tests/Projects/Showcase/Assets/Scripts/DesktopPet.lua)、[`VoxelWorld PlayerController.lua`](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/PlayerController.lua) | DesktopPet 读取 `camera_component.ortho_size`；移除透视相机对 `aspect_ratio` 的写入 |
| 单元测试 | [`test_tile_render_geometry.cpp`](../../tests/unit/render/test_tile_render_geometry.cpp) | 瓦片缺省 PPU 期望值 1 → 100 |

相关但独立的后续项（本次不做）：`RenderViewport` 的 letterbox 与默认视图目标 logical 尺寸、UI CanvasScaler、运行时与基线渲染器的 clip-space Z 约定统一、精灵 billboard 开关。

## 五、迁移记录

### 5.1 Emberwild：路径 B 转米制（已完成）

设 `s = 0.01`（1 旧像素 = 0.01 m，统一 PPU 100）：

| 项目 | 改动 |
|---|---|
| 场景 `Wilderness.doscn` 与全部 `.prefab` | TransformComponent / PrefabInstanceComponent 的 `position` × 0.01；旋转与 `scale` 不变（精灵自然尺寸随 PPU 100 同步缩小 100 倍，保持比例即可保持一致画面） |
| 贴图 `.meta` | 5 张贴图的 `pixelsPerUnit` 与切片 `ppu` 由 1 改为 100 |
| 相机 | `ortho_size = 1.8`（原 180 × 0.01），移除 `aspect_ratio`；位置随场景坐标缩放 |
| 项目设置 | `ProjectSettings.json` 增加 `2D.default_pixels_per_unit = 100` |
| 脚本 | `CameraController` / `WorldView` / `PlayerView` / `WolfView` / `BuildingView`：`X, Y = 34, 26.18` → `0.34, 0.2618`；像素偏移与浮动量 × 0.01；`Frames.lua` 将所有帧尺寸 × 0.01；隐藏池位置 100000 → 1000 |
| 测试 | `Tests/check.lua` 模拟相机 `ortho_size = 1.8`、箭头与位置断言改为米制；缩放断言保持相同数值 |

### 5.2 KawaiiFarm / OnlyOne / Showcase：路径 A 显式保留（已完成）

- KawaiiFarm 5 个场景、OnlyOne 2 个场景、Showcase 3 个旧 2D 场景的正交相机写入显式 `ortho_size = 180.0`，保持 `360 / zoom` 视野；其余透视相机移除失效的 `aspect_ratio`。
- KawaiiFarm、OnlyOne 新增 `ProjectSettings/ProjectSettings.json`，`2D.default_pixels_per_unit = 1`；历史瓦片地图缺省字段通过项目默认继续得到 PPU 1（无需改场景数据）；历史贴图 meta 保持原值。
- Showcase 项目默认 PPU 仍为引擎缺省 100；`Test2D` 等旧场景画面不变。

### 5.3 3D 项目

- Showcase `ModelTest` 等现有 3D 场景的手工 Transform 缩放不受影响；新导入模型按 `unitScale = 1` 保留米制原尺寸。
- 透视相机宽高比自动跟随窗口后，此前依赖 `aspect_ratio` 的脚本/场景不再需要（VoxelWorld 脚本已移除对应写入）。

## 六、验收清单

1. **单元/构建**
   - `DodoeRuntime` 在 `sandbox-debug` 配置下编译链接通过。
   - `DodoePreCompile` 重新生成反射、序列化与 Lua/Python/C# 绑定，`components.schema.json` 含 `ortho_size`、无 `aspect_ratio`。
   - `test_tile_render_geometry.cpp` 缺省 PPU 期望已改为 100。
2. **场景**
   - 3D 场景相机在任意窗口宽高比下画面不再拉伸（投影宽高比 = 帧缓冲像素宽高比）。
   - 2D 场景：新相机 `ortho_size = 5.4`、PPU 100、1080p、zoom 1 时 100 px 精灵恰好占 100 屏幕像素。
   - Emberwild 在 1600×900 视口下 `getWorldSize()` 为 6.4 × 3.6 U，画面与迁移前等比例。
   - KawaiiFarm、OnlyOne、Showcase 旧场景按显式 `ortho_size = 180` 保持原视野。
3. **数据校验**
   - Emberwild 场景与 prefab 位置已缩放、缩放值未变；贴图 PPU 均为 100。
