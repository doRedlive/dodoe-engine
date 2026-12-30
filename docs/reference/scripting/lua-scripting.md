# Lua 脚本编写参考

[脚本目录](README.md) · [第一次挂载行为](../../guides/first-scene.md) · [输入、HUD 与存档完整示例](../../guides/counter.md)

## 总览

主脚本与工具由 [LuaScriptExtension](../../../engine/src/runtime/function/script/lua/lua_script_extension.cpp) 运行。实体行为由 [LuaScriptRunSystem](../../../engine/src/runtime/function/world/systems/lua_script_run_sys.cpp) 使用独立的 Lua 状态驱动。不要依赖主脚本与行为脚本共享全局变量。

- **全局主脚本**：项目 `Assets/Scripts/main.lua`，运行时启动时加载。
- **组件脚本**：继承 `dodoe.ScriptBehaviour` 的 Lua 类，由 `LuaScriptComponent` 挂载到实体上。
- **工具脚本**：通过 `LuaScriptExtension::executeFile` 执行的独立脚本。

Lua API 统一挂载在全局 `dodoe` 表下，全局单例/服务通过 `getXxx()` 获取：

| API | 说明 |
|---|---|
| `dodoe.getWorld()` | 全局唯一的 `World` |
| `dodoe.getResourceManager()` | 全局 `ResourceManager` |
| `dodoe.getTimeSystem()` | `TimeSystem` |
| `dodoe.getWindowManager()` / `dodoe.getWindow()` | `WindowManager` / 当前 `Window` |
| `dodoe.getInputManager()` | `InputManager` |

通用模式：服务对象方法使用冒号调用，例如 `world:getActiveScene()`、`input:isActionDown(...)`。

## 生命周期与脚本入口

### main.lua

项目脚本位于 `<Project>/Assets/Scripts/main.lua`。脚本返回一个表，也可以直接在脚本环境中定义全局回调。支持的回调：

```lua
return {
    doStart = function()
    end,

    doUpdate = function(dt)
    end,

    doFixedUpdate = function(fixedDt)
    end,

    doFinalize = function()
    end,
}
```

- `doStart()`：运行时启动时调用一次。
- `doUpdate(dt)`：每帧调用，`dt` 为秒。
- `doFixedUpdate(fixedDt)`：固定步长更新。
- `doFinalize()`：运行时结束或卸载时调用。

回调不需要任何上下文参数，通过 `dodoe.*` 获取全局对象。

### ScriptBehaviour

例如 `Assets/Scripts/PlayerController.lua` 是 `LuaScript` 资产（`AssetType::LuaScript`、`.lua`，带 `.meta` 的稳定 GUID），`LuaScriptComponent.script` 通过 `PPtr<LuaScript>` 序列化引用该资产，并配合 `enabled = true` 启用。下面的移动示例假定已有输入脚本注册、绑定并压入 `Game` 映射，见 [注册动作与绑定](#注册动作与绑定)。

组件脚本返回一个继承自 `dodoe.ScriptBehaviour` 的类：

```lua
local PlayerController = dodoe.ScriptBehaviour:extend()

function PlayerController:onStart()
    self.speed = 5.0
end

function PlayerController:onUpdate(dt)
    local input = dodoe.getInputManager()
    local move = input:getActionVector2("Game/Move")
    local transform = self.gameObject:getTransform()
    if transform then
        local position = transform.position
        transform.position = Vector3(
            position.x + move.x * self.speed * dt,
            position.y + move.y * self.speed * dt,
            position.z)
    end
end

function PlayerController:onFixedUpdate(fixedDt)
end

function PlayerController:onFinalize()
end

return PlayerController
```

- `self` 为脚本实例，可通过 `self.xxx` 保存状态。
- `self.gameObject` 为脚本所在实体的 `GameObject` 门面。
- 支持 `onStart()`、`onUpdate(dt)`、`onFixedUpdate(fixedDt)`、`onFinalize()`。
- 组件脚本文件变化后，或 `Assets/Scripts` 下被 `require` 的工程模块变化后会触发热重载：清空工程模块缓存，旧实例先执行 `onFinalize()`，随后重新加载并创建新实例。

### 调试日志

```lua
dodoe.logInfo("info")
dodoe.logWarn("warn")
dodoe.logError("error")
```

输出会写入引擎日志，前缀为 `Lua:`。

## World 与 Scene

`World` 是全局唯一对象，场景必须通过 `World` 获取：

```lua
local world = dodoe.getWorld()
local scene = world:getActiveScene()
local scene2 = world:getScene("ModelTest")
```

### World API

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否仍有效 |
| `getName()` | `string` | 世界名称 |
| `getActiveScene()` | `Scene\|nil` | 当前激活场景 |
| `getActiveSceneName()` | `string` | 当前激活场景名，无激活场景返回空串 |
| `getScene(name)` | `Scene\|nil` | 按名称查找场景 |
| `createScene(name)` | `Scene\|nil` | 创建或获取已有场景 |
| `deleteScene(name)` | | 删除已加载外的场景 |
| `loadScene(name)` | `Scene\|nil` | 加载场景 |
| `unloadScene(name)` | | 卸载场景 |
| `activateScene(name)` | | 激活场景 |
| `deactivateScene(name)` | | 取消激活场景 |
| `setActiveScene(scene)` | | 设置当前激活场景，传 `nil` 清空 |
| `saveActiveScene()` | `bool` | 刷新命令缓冲并保存当前激活场景 |
| `flushCommandBuffer()` | | 应用延迟命令缓冲 |

### Scene API

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否有效（场景未被删除且属于当前 World） |
| `getName()` | `string` | 场景名 |
| `setName(name)` | | 修改场景名 |
| `createEntity(name)` | `GameObject` | 创建实体并返回门面对象 |
| `instantiatePrefab(path)` | `GameObject\|nil` | 在活动场景根层级实例化 `Assets/<path>` 的 Prefab |
| `findEntityByName(name)` | `GameObject\|nil` | 按 `IDComponent.name` 查找 |
| `findEntityByTag(tag)` | `GameObject\|nil` | 按 `TagComponent.tag` 查找 |
| `findEntitiesByTag(tag)` | `GameObject[]` | 查找所有匹配 tag 的实体 |
| `getMainCamera()` | `CameraComponent\|nil` | 获取当前场景启用的、tag 为 `PrimaryCamera` 的相机组件 |
| `getEntities()` | `GameObject[]` | 获取场景全部实体 |
| `save()` | `bool` | 保存场景 |

> 场景不是全局单例；不要在脚本里缓存跨场景切换后的 `Scene` 句柄，使用前建议调用 `isValid()` 或重新通过 `world:getActiveScene()` 获取。

## GameObject 与组件

`Scene` 返回的实体是 Lua 层的 `GameObject` 门面：

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 实体是否存活 |
| `getName()` | `string` | 实体名称 |
| `getId()` | `string` | 场景实体 UUID 字符串，可用作会话表键 |
| `instantiatePrefab(path)` | `GameObject\|nil` | 加载 `Assets/<path>` 的 Prefab 并作为本实体子节点实例化 |
| `setParent(parent)` | `bool` | 将本实体挂到另一个 `GameObject` 下 |
| `getComponent(componentType)` | 组件实例\|nil | 获取组件读写代理 |
| `getTransform()` | `TransformComponent\|nil` | `getComponent(dodoe.components.TransformComponent)` 的快捷方式 |
| `hasComponent(componentType)` | `bool` | 检查是否拥有该类型 |
| `addComponent(componentType)` | 组件代理\|nil | 已存在时取原有组件，要求类型已绑定 |
| `removeComponent(componentType)` | `bool` | 缺少组件时返回 false。只移除业务持有的可选组件 |
| `destroy()` | `bool` | 销毁实体并从父节点子列表移除；子节点不会递归销毁 |

通过 `dodoe.components.<组件类型>` 传入组件类型，例如：

```lua
local transform = entity:getComponent(dodoe.components.TransformComponent)
if transform then
    transform.position = Vector3(1, 2, 3)
    local p = transform.position
end
```

组件读写代理的属性由反射生成，字段名与 C++ 组件字段一致。实体销毁或组件不存在时 `getComponent` 返回 `nil`；已获取的代理在实体失效后读取返回默认值、写入无效。

内置数学类型可直接构造：

```lua
local v2 = Vector2(1, 2)
local v2i = Vector2i(1, 2)
local v3 = Vector3(1, 2, 3)
local v3i = Vector3i(1, 2, 3)
local v4 = Vector4(1, 2, 3, 4)
local v4i = Vector4i(1, 2, 3, 4)
local color = Color(1, 1, 1, 1)
```

## ResourceManager

通过 `dodoe.getResourceManager()` 获取，路径参数相对于项目资源目录：

```lua
local rm = dodoe.getResourceManager()
local texture = rm:loadTexture2D("Textures/grm.jpg")
if texture and texture:isValid() then
    local w, h = texture.width, texture.height
end
local mesh = rm:loadMesh("Models/Duck/Duck.gltf")
```

资源加载失败时返回 `nil`。

### 资源加载方法

| 方法 | 资源类型 |
|---|---|
| `loadTexture2D(path)` | `Texture2D` |
| `loadTextureCubemap(path)` | `TextureCubemap` |
| `loadSprite(path[, localId])` | `Sprite` |
| `loadMaterial(path)` | `Material` |
| `loadMesh(path)` | `Mesh` |
| `loadAudioClip(path)` | `AudioClip` |
| `loadAnim2DClip(path)` | `Anim2DClip` |
| `loadSkeleton(path)` | `Skeleton` |
| `loadAnimClip(path)` | `AnimClip` |
| `loadAnimatorController(path)` | `AnimatorController` |
| `loadTileset(path)` | `Tileset` |
| `loadPrefab(path)` | `Prefab` |
| `loadUIDocument(path)` | `UIDocument` |

### 资源对象

所有资源引用都支持：

- `isValid()`：资源对象是否有效
- `getName()`：对象名
- `getTypeName()`：对象类型名

额外属性：

| 资源类型 | 属性 |
|---|---|
| `Texture2D` / `TextureCubemap` | `width`、`height` |
| `TextureCubemap` | `faceSize` |
| `Sprite` | `localId`、`pixelsPerUnit`、`atlasIndex`、`uvMinX`、`uvMinY`、`uvMaxX`、`uvMaxY`、`texture` |
| `Material` | `metallic`、`roughness`、`baseColorTexture` |
| `Mesh` | `meshName`、`isSkinned` |
| `AudioClip` | `durationSeconds`、`sampleRate`、`channelCount` |

### 运行时切换精灵

第二个参数对应图片 `.meta` 中的 `sprites[].local_id`。省略或传 0 使用默认切片，指定不存在的 ID 返回 `nil`。可以预先加载各帧，在更新时复用引用。

```lua
local renderer = self.gameObject:getComponent(dodoe.components.SpriteRendererComponent)
local frame = dodoe.getResourceManager():loadSprite("Textures/walker.png", 3)
if renderer and frame and frame:isValid() then
    renderer.sprite = frame
    renderer.flip = true
    renderer.pivot = Vector2.new(0, -0.5)
end
```

`pivot` 以精灵中心为原点，按自身宽高计量，向右和向上为正。上例把锚点放在底边中央。修改 `sprite`、`flip`、`color` 或 `pivot` 都会触发刷新。赋值 `nil` 清除基础精灵，沿用无贴图时的纯色四边形。动画播放期间，动画系统指定的帧优先显示。

### Prefab 实例化与层级

`Prefab` 资源本身只保存模板定义。需要创建实例时，优先在场景的已有分组对象上调用 `instantiatePrefab`，这样新实体自动成为该分组的子节点：

```lua
local scene = dodoe.getWorld():getActiveScene()
local actors = scene:findEntityByName("Actors")
local wolf = actors:instantiatePrefab("Prefabs/Wolf.prefab")
if wolf then
    wolf:getTransform().position = Vector3.new(0, 0, 0)
    local script = wolf:getComponent(dodoe.components.LuaScriptComponent)
    -- Prefab 上的脚本会由引擎按 LuaScriptComponent 自动启动。
end
```

也可以使用 `scene:instantiatePrefab("Prefabs/Wolf.prefab")` 在场景根层级创建，再通过 `setParent(child, parent)` 挂到任意分组或实体下。Prefab 路径相对于工程 `Assets` 目录，例如 `Assets/Prefabs/Wolf.prefab` 写作 `Prefabs/Wolf.prefab`。实例上的 `LuaScriptComponent` 会加入脚本生命周期，通常在下一帧开始回调。销毁实例使用 `GameObject:destroy()`，它会同时从父节点的子列表中移除；需要清理子节点时由脚本维护。Emberwild 的 [WorldView.lua](../../../tests/Projects/Emberwild/Assets/Scripts/Emberwild/WorldView.lua) 演示了把建筑和狼群 Prefab 挂到 `Buildings` / `Actors` 分组，并通过 `GameObject:getId()` 把实体与会话记录关联。

## 游戏存档

C++ 的 `SaveStore::ForActiveProject()` 提供同步 JSON 槽位读写。Lua 通过 `dodoe.getSaveStore()` 获取当前工程的存档对象。工程或用户目录不可用时返回 `nil`，切换工程后需重新获取。游戏自行决定保存哪些字段、存档时机和数据版本。下面的示例在主档损坏时读取上一版。

```lua
local save = dodoe.getSaveStore()
if not save then return end
local data, status = save:readSlot("campaign")
if status == "corrupt" then
    data, status = save:readSlot("campaign", true)
    if status ~= "ok" then return end
elseif status == "not_found" then
    data = { version = 1, wood = 20, seen = {} }
elseif status ~= "ok" then
    dodoe.logWarn(status)
    return
end
data.seen[2048] = true
data.savedAt = dodoe.unixTimeSeconds()
local ok, reason = save:writeSlot("campaign", data)
if not ok then dodoe.logWarn(reason) end
```

| 调用 | 返回值 |
|---|---|
| `save:isValid()` | 是否已取得存档目录 |
| `save:readSlot(name[, backup])` | 数据和状态码，失败时数据为 `nil`。传 `true` 读取备份 |
| `save:writeSlot(name, data)` | 是否成功和状态码 |
| `save:exists(name)` | 主档是否存在和状态码，不检查内容 |
| `save:deleteSlot(name)` | 是否成功和状态码，同时删除主档和备份 |
| `dodoe.unixTimeSeconds()` | 系统时间的 Unix 秒数，可用于跨进程时间戳 |

成功返回 `ok`。失败状态包括 `invalid_slot`、`unavailable`、`not_found`、`corrupt`、`too_large`、`invalid_data` 和 `io_error`。布尔值 `false` 也是有效存档，读取时应检查状态码。

- 槽名为 1 至 64 个 ASCII 字母、数字、下划线或连字符。单档上限 8 MiB，最多嵌套 64 层。
- 可以保存 UTF-8 字符串、有限数值、布尔值和表。表键支持字符串及整数，包括稀疏索引。整数键在 JSON 中编码为 `#整数`，原有的前导 `#` 会转义为 `##`。循环引用、函数和引擎对象会被拒绝。读回的表不保留元表和共享引用关系。
- Windows 保存到 `%LOCALAPPDATA%/Dodoe/Saves/<项目路径哈希>/`，其他平台使用 `$XDG_DATA_HOME` 或 `~/.local/share` 下的同名目录。移动或重命名工程文件会切换存档目录。写入先在同一目录生成临时文件，再替换主档，上一份有效主档保留为 `.bak`。

## UI 控件和中文字体

### 可复用的 UI 窗口

在 Cakery 的 Project 面板中选择 **Create → UI Document**，在 `Assets/UI` 创建 `Menu.doui`。双击资产后选择根节点，选择 Button 并点 **Add child**。可以在画布拖动控件，在右侧设置 ID、位置、尺寸、锚点、文字和字体。根节点尺寸用于预览，运行时跟随窗口逻辑尺寸。图片和字体路径相对于 `Assets`。

用 **Create → UI Controller (Lua)** 创建 `Assets/Scripts/UI/Menu.lua`。在 UI 编辑器的 **Controller** 选择该文件，模块名会显示为 `UI.Menu`。选中按钮，在 **Events → onClick** 选择方法并点击 **+**，最后保存资产。下拉框从脚本的 `function 类名:方法名(...)` 声明中提取方法名，也可以手动输入继承的方法。

下面是一份可直接使用的 `Menu.doui`。同一份文档内的控件 ID 应唯一。

```json
{
  "controller": "UI.Menu",
  "root": {
    "type": "Panel", "id": "Canvas", "size": [1280, 720],
    "children": [{
      "type": "Button", "id": "Close", "size": [160, 44],
      "anchor_min": [0.5, 0.5], "anchor_max": [0.5, 0.5], "pivot": [0.5, 0.5],
      "props": {"label": "关闭", "fontSize": 20, "backgroundColor": [0.15, 0.3, 0.5, 1]},
      "events": {"onClick": [{"method": "closeMenu"}]}
    }]
  }
}
```

在 `Assets/Scripts/UI/Menu.lua` 中返回控制器类。引擎会为每次打开创建独立实例。

```lua
local Menu = dodoe.UIBehaviour:extend()

function Menu:onOpen(context)
    self.closeButton = assert(self.window:findButton("Close"))
end

function Menu:closeMenu(id)
    self.window:close()
end

return Menu
```

在场景实体的 `UIDocumentComponent.document` 引用资产即可随场景加载。也可以在 `ScriptBehaviour:onStart()` 等脚本回调里主动打开。两种方式各自创建窗口，避免同时使用造成重复显示。

```lua
local ui = dodoe.getUIManager()
self.menu = assert(ui:open("UI/Menu.doui", self))
self.menu:hide()
self.menu:show()
```

- `open(path[, context])` 通过资源管理器加载资产，失败返回 `nil`。第二个参数是可选的 Lua 表，控制器可以通过 `self.context` 访问。若文档省略控制器，传入的表可直接接收事件。场景自动加载时没有此参数。
- `window:find(id)`、`findLabel`、`findImage`、`findPanel` 和 `findButton` 只查找本窗口。`window:createElement(type, id[, parentId])` 可用于动态列表和地图格子。`ui:isPointerOverUI()` 可用于屏蔽游戏世界的指针操作。
- `onPointerEnter`、`onPointerExit`、`onPointerDown`、`onPointerUp`、`onClick` 的处理方法收到控件 ID。开启按钮的 `props.toggle` 后，点击会改变 `checked` 并先触发 `onValueChanged(id, checked)`。给 `button.checked` 赋不同的值也会触发。每个事件可配置多个方法，按数组顺序调用。
- 输入路由结束后，脚本在更新阶段分发事件。回调中可以关闭当前窗口，后续事件会跳过已销毁的控件。窗口显示期间会调用可选的 `onUpdate(dt)`。关闭后句柄的 `isValid()` 返回 `false`，控制器在清理时收到一次 `onClose()`。场景或所属脚本结束时自动关闭所属窗口。
- [Emberwild HUD 资产](../../../tests/Projects/Emberwild/Assets/UI/GameHUD.doui) 和 [控制器](../../../tests/Projects/Emberwild/Assets/Scripts/Emberwild/Hud.lua) 演示了动态文字、图标、地图和多个按钮共享处理方法。

### 直接操作控件

旧接口 `dodoe.UI.loadLayout` 会替换整个界面，`clearAll` 会关闭全部窗口。需要独立窗口和控制器时使用 `dodoe.getUIManager():open(...)`。

`dodoe.UI` 和 `dodoe.UIDocument` 指向同一套接口。`find(id)` 和 `createElement(type, id[, parentId])` 返回具体控件，也可用 `findLabel`、`findPanel`、`findButton`、`findImage` 按类型查找。第一次创建顶层控件时如果没有布局，会自动建立根面板。

```lua
local ui = dodoe.UI
local button = assert(ui.createElement("Button", "continue"))
button.position = Vector2.new(20, 20)
button.label = "继续游戏 01"
local label = button:getLabel()
label.font_size = 16
-- 留空时使用项目默认字体或随引擎提供的凤凰点阵体
label.font_path = ""
button:onClick(function()
    button:onClick(nil)
    button.interactable = false
    button.label = "正在读取…"
end)
local image = assert(ui.createElement("Image", "portrait"))
image.position = Vector2.new(20, 60)
image.size = Vector2.new(64, 64)
image.raycast_target = false
image.preserve_aspect = true
local sprite = dodoe.getResourceManager():loadSprite("Textures/walker.png", 1)
if sprite then image:setSprite(sprite) end
```

- `UILabel` 和按钮文字支持 UTF-8 中英文混排。默认先尝试项目的 `Assets/Fonts/Default.ttf`，再用引擎自带的凤凰点阵体 `VonwaonBitmap-16px.ttf`，最后按字符查找系统字体。默认字号 16，支持 1 至 256。凤凰点阵体在 16、32 等整数倍字号下最清晰。
- 自定义字体可设置 `label.font_path = "Fonts/MyFont.ttf"`，路径相对工程资源目录，支持 TTF、OTF 和 TTC 的首个字面。布局文件的 `props` 可写 `"font": {"asset": "Fonts/MyFont.ttf"}`，也兼容 `fontPath` 和 `font_path`。缺字会继续尝试内置和系统字体。
- `UIButton` 支持 `interactable`、`hovered`、`pressed` 和 `pollClicked()`。在脚本生命周期方法中用 `onClick(fn)` 绑定，每个脚本实例对同一个按钮保留一个回调。点击在该实例下一次 `onUpdate` 前分发。传 `nil` 解绑，实例结束时也会释放。控件被移除或布局被替换后，旧引用的 `isValid()` 返回 `false`。
- `UIImage` 可直接赋值 `texture` 为 `Texture2D` 或 `nil`，也可以调用 `setSprite(sprite)` 应用图集裁剪。支持 `color`、`alpha`、`setUVRect(x, y, width, height)`、`setFlipped(x, y)` 和 `setFill(amount[, vertical])`。填充比例按 0 至 1 处理。

## 正交相机坐标

屏幕坐标与 `getMousePosition()` 相同，以游戏窗口或嵌入视口左上角为原点，单位为逻辑像素。世界坐标的 Y 轴向上。转换保留视口外坐标，遇到失效相机、透视相机或无效视口时返回 `nil`。

```lua
local scene = dodoe.getWorld():getActiveScene()
local camera = assert(scene:getMainCamera())
local rect = camera:getViewportRect()  -- x、y、z、w 分别对应左、上、宽、高
local size = camera:getWorldSize()     -- 当前缩放和视口下的可视世界宽高
local aspect = camera:getAspect()      -- 视口像素宽高比
if camera:isPointerInViewport() then
    local world = camera:screenToWorld(dodoe.getInputManager():getMousePosition())
    if world then
        local screen = camera:worldToScreen(world)
        dodoe.logInfo(tostring(screen.x) .. ", " .. tostring(screen.y))
    end
end
```

`getWorldSize()`、`screenToWorld()`、`worldToScreen()` 和 `isPointerInViewport()` 只对正交相机且视口有效时返回值；透视相机或无效句柄下 `getWorldSize()` 返回零向量，坐标转换返回 `nil`，`isPointerInViewport()` 返回 `false`。`getAspect()` 在无效时回退到 16:9。

## 3D 碰撞查询

需要带 3D 物理系统的活动场景。以下坐标为世界坐标，方向会归一化。函数挂在 `dodoe.Physics3D` 上，用点调用。

```lua
local physics = dodoe.Physics3D
local origin = Vector3.new(0, 5, 0)
local hit = physics.raycast(origin, Vector3.new(0, -1, 0), 10)
if hit then
    dodoe.logInfo("ground y = " .. tostring(hit.point.y))
end
local count = physics.overlapSphere(origin, 2)
```

| 调用 | 结果 |
|---|---|
| `raycast(origin, direction, maxDistance[, layer, mask])` | 首个命中的 `point`、`normal`、`fraction`，可能含 `static_collider`。无命中、方向过短、距离非正或系统不可用返回 `nil` |
| `overlapBox(center, halfExtents[, layer, mask])` | 轴对齐盒内的命中数量，传半尺寸 |
| `overlapSphere(center, radius[, layer, mask])` | 球内的命中数量 |

默认 `layer = 1`，`mask = 0xFFFFFFFF`。重叠查询在系统不可用时也返回 0。静态碰撞体的创建和释放查 [物理绑定](../../../engine/src/runtime/function/script/lua/lua_script_bindings_physics.cpp) 与 [VoxelWorld 示例](../../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/WorldGenerator.lua)。

## TimeSystem

```lua
local time = dodoe.getTimeSystem()
local dt = time:getDeltaTime()
time:setTimeScale(0.5)
```

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否有效 |
| `getDeltaTime()` | `number` | 缩放后的帧间隔（秒） |
| `getUnscaledDeltaTime()` | `number` | 未缩放的帧间隔（秒） |
| `getCurrentTime()` | `number` | 当前累计时间 |
| `getTimeScale()` | `number` | 时间缩放 |
| `setTimeScale(scale)` | | 设置时间缩放 |
| `getFps()` | `int` | 当前 FPS |
| `getTargetFps()` | `int` | 目标 FPS，`-1` 表示不限制 |
| `setTargetFps(fps)` | | 设置目标 FPS |
| `getSteadyTimeMs()` | `int` | 单调时钟毫秒 |
| `getSteadyTimeUs()` | `int` | 单调时钟微秒 |

## WindowManager 与 Window

```lua
local window = dodoe.getWindow()
local width, height = window:getWidth(), window:getHeight()
```

| 对象 | 方法 | 说明 |
|---|---|---|
| `WindowManager` | `isValid()` | 句柄是否有效 |
| `WindowManager` | `getWindow()` | 获取当前 `Window` 或 `nil` |
| `Window` | `isValid()` | 句柄是否有效 |
| `Window` | `isHostMode()` | 是否宿主嵌入模式 |
| `Window` | `getWidth()` / `getHeight()` | 逻辑尺寸 |
| `Window` | `getPixelSize()` | 帧缓冲像素尺寸 `Vector2i` |
| `Window` | `isMaximized()` | 是否最大化 |
| `Window` | `maximize()` / `restore()` | 最大化 / 还原 |
| `Window` | `setSize(width, height)` | 设置逻辑尺寸 |
| `Window` | `setPixelSize(width, height)` | 设置宿主模式像素尺寸 |

## InputManager

### 注册动作与绑定

```lua
local input = dodoe.getInputManager()

input:registerActionMap("Game")
input:registerAction("Game", "Move", dodoe.InputActionValueType.Axis2D)
input:registerAction("Game", "Jump", dodoe.InputActionValueType.Button)

input:bindKey2D("Game", "Move", dodoe.KeyCode.W, Vector2(0, 1))
input:bindKey2D("Game", "Move", dodoe.KeyCode.S, Vector2(0, -1))
input:bindKey2D("Game", "Move", dodoe.KeyCode.A, Vector2(-1, 0))
input:bindKey2D("Game", "Move", dodoe.KeyCode.D, Vector2(1, 0))
input:bindKey("Game", "Jump", dodoe.KeyCode.Space)
input:pushInputContext("Game")
```

| 方法 | 说明 |
|---|---|
| `isValid()` | 句柄是否有效 |
| `registerActionMap(map_name, priority = 0)` | 注册动作映射 |
| `unregisterActionMap(map_name)` | 注销动作映射 |
| `setActionMapEnabled(map_name, enabled)` | 启用/禁用映射 |
| `setActionMapConsume(map_name, consume)` | 是否消费输入 |
| `pushInputContext(map_name)` / `popInputContext(map_name)` | 输入上下文栈 |
| `registerAction(map_name, action_name, value_type)` | 注册动作 |
| `bindKey(map_name, action_name, key, scale = 1)` | 绑定按键 |
| `bindKey2D(map_name, action_name, key, scale_vec2)` | 绑定 2D 按键输入 |
| `bindMouseButton(map_name, action_name, button, scale = 1)` | 绑定鼠标键 |
| `bindMouseDelta(map_name, action_name, scale = 1)` | 绑定鼠标位移 |
| `bindMouseWheel(map_name, action_name, scale = 1)` | 绑定滚轮 |
| `bindGamepadButton(map_name, action_name, button, device_id = 0, scale = 1)` | 绑定手柄按键 |
| `bindGamepadAxis(map_name, action_name, axis, device_id = 0, scale = 1)` | 绑定手柄轴 |
| `bindGamepadStick(map_name, action_name, stick_axis, device_id = 0, scale = 1)` | 绑定手柄摇杆 |
| `setBindingInteraction(map_name, action_name, interaction, hold_seconds = 0.5)` | 设置交互类型（Hold 等） |
| `setBindingTapParams(map_name, action_name, binding_index, tap_count, tap_window_seconds)` | 设置 Tap/MultiTap 参数 |
| `setBindingRepeatParams(map_name, action_name, binding_index, repeat_delay, repeat_rate)` | 设置 Repeat 参数 |
| `setBindingProcessor(map_name, action_name, binding_index, processor_type, a = 0, b = 1)` | 设置输入处理器 |
| `loadActionAsset(path)` | 加载输入动作资源 |
| `loadConfigOverrides(project_path, user_path)` | 加载配置覆盖 |
| `saveUserConfigOverrides(user_path)` | 保存用户配置覆盖 |
| `beginRebindSession(map_name, action_name, binding_index)` | 开始重绑定会话 |
| `cancelRebindSession()` / `isRebindSessionActive()` | 取消 / 查询重绑定会话 |

### 查询

动作名称支持完整 `"Map/Action"` 形式，也可使用当前上下文中的动作名。

```lua
if input:wasActionPressed("Game/Jump") then
    local v = input:getActionVector2("Game/Move")
end
local mouse = input:getMousePosition()
if input:isActionDownById(action_id) then ... end
```

- `findActionId(map_name, action_name)` / `findActionIdQualified("Map/Action")`
- `isActionDown(name)`、`wasActionPressed(name)`、`wasActionReleased(name)`
- `getActionAxis(name)`、`getActionVector2(name)`
- 按 ID 查询：`isActionDownById(id)`、`wasActionPressedById(id)`、`wasActionReleasedById(id)`、`getActionAxisById(id)`、`getActionVector2ById(id)`
- `getMousePosition()`、`getMouseDelta()`、`getMouseWheel()`
- `isGamepadConnected(device_id)`
- `isGamepadButtonDown(device_id, button)`、`isGamepadButtonPressed(...)`、`isGamepadButtonReleased(...)`
- `getGamepadAxis(device_id, axis)`

### 动作事件订阅

```lua
local sub = input:subscribe("Game/Jump", dodoe.InputActionPhase.Performed, function(event)
    dodoe.logInfo("jump: " .. event.action_name .. " phase=" .. tostring(event.phase))
end)

input:unsubscribe(sub)
```

- `subscribe(action_name, phase, callback)`：返回订阅 ID，失败返回 `0`
- `subscribeById(action_id, phase, callback)`
- `unsubscribe(subscription_id)`

`event` 为 `InputActionEvent`：

| 字段/方法 | 说明 |
|---|---|
| `action_id` | 动作 ID |
| `map_name` | 映射名 |
| `action_name` | 动作名 |
| `phase` | `InputActionPhase` |
| `readValueAsButton()` | 按按钮读取值 |
| `readValueAsAxis()` | 按 1D 轴读取值 |
| `readValueAsVector2()` | 按 2D 向量读取值 |

### 输入枚举

枚举同时位于全局与 `dodoe` 表下，例如 `dodoe.KeyCode.Space`：

- `KeyCode`：`Space`、`A`–`Z`、`D0`–`D9`、方向键、`F1`–`F25`、小键盘 `KP0`–`KP9`、修饰键等
- `MouseCode`：`None`、`Button0`–`Button7`、`ButtonLeft`、`ButtonMiddle`、`ButtonRight`
- `InputActionValueType`：`Button`、`Axis1D`、`Axis2D`
- `InputActionPhase`：`Waiting`、`Started`、`Performed`、`Canceled`
- `InputInteraction`：`Press`、`Hold`、`Tap`、`MultiTap`、`Chord`、`Toggle`、`Repeat`
- `GamepadButtonCode`：`A`、`B`、`X`、`Y`、`LB`、`RB`、`Back`、`Start`、`Guide`、`LeftStick`、`RightStick`、`DpadUp`、`DpadRight`、`DpadDown`、`DpadLeft`
- `GamepadAxisCode`：`LeftX`、`LeftY`、`RightX`、`RightY`、`LeftTrigger`、`RightTrigger`
- `InputProcessorType`：`DeadZone`、`Normalize`、`Scale`、`Invert`、`Clamp`

## 完整示例

```lua
-- main.lua
local state = { moving = false }

return {
    doStart = function()
        local input = dodoe.getInputManager()
        input:registerActionMap("Main")
        input:registerAction("Main", "Move", dodoe.InputActionValueType.Axis2D)
        input:bindKey2D("Main", "Move", dodoe.KeyCode.A, Vector2(-1, 0))
        input:bindKey2D("Main", "Move", dodoe.KeyCode.D, Vector2(1, 0))
        input:pushInputContext("Main")

        local world = dodoe.getWorld()
        local scene = world:getActiveScene()
        if scene then
            local player = scene:createEntity("Player")
            dodoe.logInfo("created " .. player:getName())
        end
    end,

    doUpdate = function(dt)
        local input = dodoe.getInputManager()
        local world = dodoe.getWorld()
        local scene = world:getActiveScene()
        if not scene then return end

        local player = scene:findEntityByName("Player")
        if not player then return end
        local transform = player:getTransform()
        if not transform then return end

        local move = input:getActionVector2("Main/Move")
        local position = transform.position
        transform.position = Vector3(
            position.x + move.x * 6.0 * dt,
            position.y + move.y * 6.0 * dt,
            position.z)
    end,

    doFinalize = function()
        local input = dodoe.getInputManager()
        if input then
            input:popInputContext("Main")
            input:unregisterActionMap("Main")
        end
    end,
}
```
