# Lua 实战：按一次键，保存一次计数

[文档中心](../README.md) / 游戏逻辑　·　[Lua API](../reference/scripting/lua-scripting.md) · [输入原理](../reference/modules/ui-input-window.md)

先完成 [Probe 练习](first-scene.md)。在自己的 Main 场景中，单独创建一个 `Counter` 实体，挂上 `LuaScriptComponent`，在 `script` 字段选择 `Assets/Scripts/Counter.lua`。本例只挂一次，独占 `CounterDemo` 动作映射、`counter_demo_label` 控件和 `counter_demo_v1` 演示槽。已有同名数据时换一个槽名。

## 完整的 Assets/Scripts/Counter.lua

```lua
local Counter = dodoe.ScriptBehaviour:extend()
local map, id, slot = "CounterDemo", "counter_demo_label", "counter_demo_v1"

function Counter:refresh()
    if self.label and self.label:isValid() then
        self.label.text = "按 K 计数  " .. tostring(self.count)
    end
    dodoe.logInfo("[Counter] " .. tostring(self.count))
end

function Counter:onStart()
    self.count = 0
    self.store = dodoe.getSaveStore()
    if self.store then
        local data, status = self.store:readSlot(slot)
        if status == "ok" and type(data) == "table"
            and data.version == 1 and type(data.count) == "number" then
            self.count = data.count
        elseif status ~= "not_found" then
            dodoe.logWarn("[Counter] 保留原档，本次只计数 " .. tostring(status))
            self.store = nil
        end
    else
        dodoe.logWarn("[Counter] 存档不可用")
    end

    local input = dodoe.getInputManager()
    if not input or not input:isValid() or not input:registerActionMap(map, 10) then
        dodoe.logWarn("[Counter] 检查输入服务及重名映射")
        return
    end
    self.input = input
    self.ready = input:registerAction(map, "Add", dodoe.InputActionValueType.Button)
        and input:bindKey(map, "Add", dodoe.KeyCode.K, 1.0)
        and input:pushInputContext(map)
    if not self.ready then
        dodoe.logWarn("[Counter] 绑定失败")
        return
    end

    if not dodoe.UI.find(id) then
        self.label = dodoe.UI.createElement("Label", id)
        if self.label then
            self.label.position = Vector2.new(24, 24)
            self.label.size = Vector2.new(240, 36)
            self.label.font_size = 16
        end
    end
    self:refresh()
end

function Counter:onUpdate(dt)
    if not self.ready or not self.input:wasActionPressed(map .. "/Add") then return end
    self.count = self.count + 1
    self:refresh()
    if self.store then
        local ok, reason = self.store:writeSlot(slot, {version = 1, count = self.count})
        if not ok then dodoe.logWarn("[Counter] " .. tostring(reason)) end
    end
end

function Counter:onFinalize()
    if self.input and self.input:isValid() then
        self.input:popInputContext(map)
        self.input:unregisterActionMap(map)
    end
    if self.label and self.label:isValid() then dodoe.UI.removeElement(id) end
end

return Counter
```

## 分四次验证

1. **首次进入**。新槽显示 0。若日志有数字但没有文字，检查同名控件、布局是否被其他脚本替换，以及字体。先保留日志做对照。
2. **按下与按住**。点游戏视口，按住 K 再松开，只加 1。再按两次应累计为 3。连续移动应查询 `isActionDown` 或轴值。
3. **停止与恢复**。停止再进入同一工程，数值应接续。新按一次只增加 1。若进度丢失，先核对写入状态与工程路径。存档写入是同步操作，大型存档应选择关卡结束等低频时机。
4. **不兼容数据**。在专用测试槽用旧版数据验证。脚本应提示保留原档，允许本次游戏继续计数，避免写回覆盖。主档损坏时如何读取备份见 [Lua 存档接口](../reference/scripting/lua-scripting.md#游戏存档)。

这个示例假定运行环境提供 `dodoe.getSaveStore` 和 `dodoe.UI`，布局由本场景控制。若需接入现有 HUD，由持有布局的脚本负责控件创建、重建和清理，计分逻辑只传递数值。可参考 [Showcase 的 Hud.lua](../../tests/Projects/Showcase/Assets/Scripts/VoxelWorld/Hud.lua)。
