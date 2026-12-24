local config = require("VoxelWorld.config")

local InputManager = dodoe.ScriptBehaviour:extend()

local function addButton(manager, map_name, name, key_list, mouse_list)
    local value_type = dodoe.InputActionValueType
    manager:registerAction(map_name, name, value_type.Button)
    for _, key in ipairs(key_list or {}) do
        manager:bindKey(map_name, name, key, 1.0)
    end
    for _, button in ipairs(mouse_list or {}) do
        manager:bindMouseButton(map_name, name, button, 1.0)
    end
end

function InputManager:registerActions()
    local ok, manager = pcall(dodoe.getInputManager)
    if not ok or manager == nil or not manager:isValid() then
        dodoe.logWarn("[VoxelWorld] input manager unavailable")
        return false
    end

    local map_name = config.input_map
    manager:unregisterActionMap(map_name)
    if not manager:registerActionMap(map_name, 100) then
        dodoe.logWarn("[VoxelWorld] failed to register input map '" .. map_name .. "'")
        return false
    end

    local keys = dodoe.KeyCode
    local mouse = dodoe.MouseCode
    local value_type = dodoe.InputActionValueType

    manager:registerAction(map_name, "Move", value_type.Axis2D)
    local move_bindings = {
        { keys.W, 0.0, 1.0 },
        { keys.S, 0.0, -1.0 },
        { keys.A, -1.0, 0.0 },
        { keys.D, 1.0, 0.0 },
        { keys.Up, 0.0, 1.0 },
        { keys.Down, 0.0, -1.0 },
        { keys.Left, -1.0, 0.0 },
        { keys.Right, 1.0, 0.0 },
    }
    for _, binding in ipairs(move_bindings) do
        manager:bindKey2D(map_name, "Move", binding[1], Vector2.new(binding[2], binding[3]))
    end

    addButton(manager, map_name, "Look", nil, { mouse.ButtonRight })
    addButton(manager, map_name, "Break", nil, { mouse.ButtonLeft })
    addButton(manager, map_name, "Jump", { keys.Space })
    addButton(manager, map_name, "Down", { keys.LeftShift, keys.RightShift })
    addButton(manager, map_name, "Place", { keys.F })
    addButton(manager, map_name, "Fly", { keys.G })
    addButton(manager, map_name, "Regenerate", { keys.R })
    addButton(manager, map_name, "CycleTime", { keys.N })
    addButton(manager, map_name, "Help", { keys.H })

    local digit_keys = { keys.D1, keys.D2, keys.D3, keys.D4, keys.D5, keys.D6, keys.D7, keys.D8 }
    for index, key in ipairs(digit_keys) do
        addButton(manager, map_name, "Slot" .. tostring(index), { key })
    end

    manager:pushInputContext(map_name)
    self.manager = manager
    self.active = true
    return true
end

function InputManager:onStart()
    self.manager = nil
    self.active = false
    self:registerActions()
end

function InputManager:onFinalize()
    local manager = self.manager
    self.active = false
    self.manager = nil
    if manager and manager:isValid() then
        pcall(function()
            manager:popInputContext(config.input_map)
            manager:unregisterActionMap(config.input_map)
        end)
    end
end

return InputManager
