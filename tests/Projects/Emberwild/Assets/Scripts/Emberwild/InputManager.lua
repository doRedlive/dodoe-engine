local InputManager = {}

local MAP = "Emberwild"
local BUTTONS = {"Cancel", "Pause", "Help", "Map", "Fire", "Tower", "Lamp", "Bait",
    "Collect", "Auto", "Strong", "Remove", "Upgrade", "Click"}
local BUTTON_SET = {}
for _, action in ipairs(BUTTONS) do
    BUTTON_SET[action] = true
end

local manager = nil
local handlers = {}
local pending = {}
local subscriptions = {}

local function setup(engine)
    local K, M, T = dodoe.KeyCode, dodoe.MouseCode, dodoe.InputActionValueType
    engine:unregisterActionMap(MAP)
    assert(engine:registerActionMap(MAP, 100), "Cannot create Emberwild input context")
    engine:registerAction(MAP, "Move", T.Axis2D)
    for _, dir in ipairs({{K.W, 0, -1}, {K.S, 0, 1}, {K.A, -1, 0}, {K.D, 1, 0},
        {K.Up, 0, -1}, {K.Down, 0, 1}, {K.Left, -1, 0}, {K.Right, 1, 0}}) do
        engine:bindKey2D(MAP, "Move", dir[1], Vector2.new(dir[2], dir[3]))
    end
    local bindings = {
        Run = {K.LeftShift, K.RightShift}, Fire = {K.D1}, Tower = {K.D2}, Lamp = {K.D3},
        Bait = {K.D4}, Cancel = {K.Escape}, Collect = {K.E}, Pause = {K.P}, Help = {K.H},
        Map = {K.M}, Auto = {K.R}, Strong = {K.B}, Upgrade = {K.U}, Remove = {K.Delete},
    }
    for action, keys in pairs(bindings) do
        engine:registerAction(MAP, action, T.Button)
        for _, key in ipairs(keys) do
            engine:bindKey(MAP, action, key, 1)
        end
    end
    engine:bindMouseButton(MAP, "Cancel", M.ButtonRight, 1)
    engine:registerAction(MAP, "Click", T.Button)
    engine:bindMouseButton(MAP, "Click", M.ButtonLeft, 1)
    engine:pushInputContext(MAP)
end

function InputManager.start()
    if manager and manager:isValid() then
        return true
    end
    manager = nil
    local engine = dodoe.getInputManager()
    if not engine or not engine:isValid() then
        dodoe.logWarn("[Emberwild] input manager unavailable")
        return false
    end
    setup(engine)
    local phase = dodoe.InputActionPhase.Started
    for _, action in ipairs(BUTTONS) do
        local token = engine:subscribe(MAP .. "/" .. action, phase, function(event)
            pending[#pending + 1] = event
        end)
        if token and token ~= 0 then
            subscriptions[#subscriptions + 1] = token
        end
    end
    manager = engine
    return true
end

function InputManager.stop()
    local engine = manager
    local tokens = subscriptions
    manager, subscriptions, handlers, pending = nil, {}, {}, {}
    if engine and engine:isValid() then
        for _, token in ipairs(tokens) do
            engine:unsubscribe(token)
        end
        engine:popInputContext(MAP)
        engine:unregisterActionMap(MAP)
    end
end

function InputManager.on(action, callback)
    if not BUTTON_SET[action] then
        dodoe.logWarn("[Emberwild] unknown input action: " .. tostring(action))
        return nil
    end
    assert(type(callback) == "function", "Input callback must be a function")
    local list = handlers[action]
    if not list then
        list = {}
        handlers[action] = list
    end
    list[#list + 1] = callback
    return callback
end

function InputManager.off(action, callback)
    local list = handlers[action]
    if not list then
        return
    end
    if not callback then
        handlers[action] = nil
        return
    end
    for i = #list, 1, -1 do
        if list[i] == callback then
            table.remove(list, i)
        end
    end
    if #list == 0 then
        handlers[action] = nil
    end
end

-- Deliver this frame's queued action events. Call once per script update so
-- subscribers observe the same cursor and UI state as the rest of the frame.
function InputManager.update()
    if #pending == 0 then
        return
    end
    local batch = pending
    pending = {}
    for _, event in ipairs(batch) do
        local list = handlers[event.action_name]
        if list then
            local callbacks = {}
            for i, callback in ipairs(list) do
                callbacks[i] = callback
            end
            for _, callback in ipairs(callbacks) do
                callback(event)
            end
        end
    end
end

function InputManager.isValid()
    return manager ~= nil and manager:isValid()
end

function InputManager.isDown(action)
    return manager ~= nil and manager:isActionDown(MAP .. "/" .. action)
end

function InputManager.getActionVector2(action)
    return manager and manager:getActionVector2(MAP .. "/" .. action) or Vector2.new(0, 0)
end

function InputManager.getMoveVector()
    return InputManager.getActionVector2("Move")
end

function InputManager.getMousePosition()
    return manager and manager:getMousePosition() or Vector2.new(0, 0)
end

function InputManager.getMouseWheel()
    return manager and manager:getMouseWheel() or Vector2.new(0, 0)
end

return InputManager
