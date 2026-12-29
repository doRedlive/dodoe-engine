local L = require("Emberwild.Land")
local C = require("Emberwild.Camp")
local Game = dodoe.ScriptBehaviour:extend()
local map = "Emberwild"
local step = 1 / 60
local function setup(input)
    local K, M, T = dodoe.KeyCode, dodoe.MouseCode, dodoe.InputActionValueType
    input:unregisterActionMap(map)
    assert(input:registerActionMap(map, 100), "Cannot create Emberwild input context")
    input:registerAction(map, "Move", T.Axis2D)
    for _, dir in ipairs({{K.W, 0, -1}, {K.S, 0, 1}, {K.A, -1, 0}, {K.D, 1, 0},
        {K.Up, 0, -1}, {K.Down, 0, 1}, {K.Left, -1, 0}, {K.Right, 1, 0}}) do
        input:bindKey2D(map, "Move", dir[1], Vector2.new(dir[2], dir[3]))
    end
    for action, k in pairs({Run = K.LeftShift, Fire = K.D1, Tower = K.D2, Lamp = K.D3, Bait = K.D4,
        Cancel = K.Escape, Collect = K.E, Pause = K.P, Help = K.H, Map = K.M, Auto = K.R, Strong = K.B,
        Upgrade = K.U, Remove = K.Delete}) do
        input:registerAction(map, action, T.Button)
        input:bindKey(map, action, k, 1)
    end
    input:bindKey(map, "Run", K.RightShift, 1)
    input:bindMouseButton(map, "Cancel", M.ButtonRight, 1)
    input:registerAction(map, "Click", T.Button)
    input:bindMouseButton(map, "Click", M.ButtonLeft, 1)
    input:pushInputContext(map)
end
local function clear(ui)
    ui.tool, ui.selection, ui.confirm, ui.overlay, ui.notice = nil, nil, false, nil, nil
end
local function message(ui, msg)
    ui.notice = msg
    ui.remaining = 2.1
end
local tools = {Fire = 0, Tower = 1, Lamp = 2}
local function act(s, ui, action)
    if ui.overlay then
        if action == "Cancel" or action == ui.overlay then clear(ui) end
        return
    end
    if action == "Cancel" then clear(ui)
    elseif action == "Help" or action == "Map" then clear(ui) ui.overlay = action
    elseif action == "Pause" then s.paused = not s.paused
    elseif action == "Collect" then message(ui, C.gather(s))
    elseif action == "Strong" then
        if not s.wave then s.strong = not s.strong end
    elseif action == "Bait" or action == "Auto" then
        clear(ui)
        local command = action == "Auto" and C.toggle or C.begin
        message(ui, command(s))
    elseif tools[action] then
        local k = tools[action]
        local old = ui.tool
        clear(ui)
        if s.wave then message(ui, "守夜中，结束后再建造")
        elseif k == 0 and s.buildings[1] then ui.selection = s.buildings[1]
        elseif old ~= k then ui.tool = k end
    elseif action == "Upgrade" then message(ui, C.upgrade(s, ui.selection))
    elseif action == "Remove" and ui.selection and not s.wave then
        if ui.selection.type == 0 and not ui.confirm then ui.confirm = true
        else C.remove(s, ui.selection) clear(ui) end
    elseif action == "Click" then
        local p = ui.cursor
        if ui.tool then
            local err = C.build(s, ui.tool, p)
            if err then message(ui, err) else clear(ui) end
            return
        end
        clear(ui)
        for _, b in ipairs(s.buildings) do
            if b.x == p.x and (b.y == p.y or b.y == p.y + 1) then ui.selection = b return end
        end
        for j = p.y, p.y + 2 do
            if L.harvest(L.at(s, p.x, j)) then message(ui, C.gather(s, {x = p.x, y = j})) return end
        end
    end
end
local keys = {"Cancel", "Pause", "Help", "Map", "Fire", "Tower", "Lamp", "Bait", "Collect", "Auto", "Strong", "Remove", "Upgrade"}
function Game:onStart()
    assert(dodoe.getWorld():getActiveScene())
    self.input = dodoe.getInputManager()
    setup(self.input)
    self.acc = 0
    local previous = dodoe.emberwildSession
    local state = (previous and (previous.state or previous)) or C.fresh()
    local ui = {dir = 3, stride = 0, pace = 1, shots = {}}
    local session = {state = state, ui = ui, bindings = {}}
    self.state, self.ui, self.session = state, ui, session
    -- Shared session kept on the project Lua VM across behaviour reloads. No engine handles here.
    dodoe.emberwildSession = session
    local s = state
    local time = dodoe.getTimeSystem()
    if time then C.offline(s, time:getSteadyTimeMs() / 1000) end
    self.emit = function(kind, a, b)
        if kind == "arrow" then
            local view = dodoe.emberwildWorldView
            if view then view:arrow(ui, a, b, s.clock) end
        elseif kind == "bite" then message(ui, "狼群突破   火力减少 20")
        elseif kind == "won" then message(ui, a == 1 and "守住了   木料 +4   石料 +1   兽牙 +2" or "守住了   木料 +12   石料 +3   兽牙 +6")
        elseif kind == "lost" then message(ui, "失守   保留营地与物资   重新布防后再试") end
    end
    self.uiManager = dodoe.getUIManager()
    self.action = function(id) act(s, ui, id) end
    self.hudWindow = assert(self.uiManager:open("UI/GameHUD.doui", self))
    self.ready = true
    dodoe.logInfo("[Emberwild] Wilderness ready. WASD move, H help, 1 camp, 2 tower, 4 bait.")
end
function Game:onUpdate(dt)
    if not self.ready then return end
    local input, s, ui = self.input, self.state, self.ui
    dt = math.min(math.max(0, dt), .25)
    if ui.notice then
        ui.remaining = ui.remaining - dt
        if ui.remaining <= 0 then ui.notice = nil end
    end
    local cam = dodoe.emberwildCamera
    local wheel = input:getMouseWheel()
    if cam then
        cam:follow(s.player, dt, not ui.overlay and wheel and wheel.y or 0)
        local mouse = input:getMousePosition()
        ui.cursor = cam:tile(mouse.x, mouse.y)
    end
    for _, key in ipairs(keys) do
        if input:wasActionPressed(map .. "/" .. key) then act(s, ui, key) end
    end
    if input:wasActionPressed(map .. "/Click") and not self.uiManager:isPointerOverUI() then act(s, ui, "Click") end
    if not s.paused and not ui.overlay then
        local m = input:getActionVector2(map .. "/Move")
        local d = math.sqrt(m.x * m.x + m.y * m.y)
        local run = input:isActionDown(map .. "/Run")
        ui.walk = d > .01
        if ui.walk then
            ui.dir = math.abs(m.x) > .01 and 0 or m.y > 0 and 3 or 6
            ui.flip = m.x < 0
            ui.pace = run and 1.5 or 1
            ui.stride = ui.stride + dt * (run and 12 or 8)
        end
        self.acc = self.acc + dt
        while self.acc >= step do
            if ui.walk then
                local v = step * (run and 5.8 or 3.2) / d
                L.move(s, m.x * v, m.y * v)
            end
            C.tick(s, step, self.emit)
            self.acc = self.acc - step
        end
    end
    L.reveal(s)
    local view = dodoe.emberwildWorldView
    if view then view:render(s, ui) end
    if self.hud and cam then self.hud:refresh(cam, s, ui) end
end
function Game:onFinalize()
    self.ready = false
    if self.state then
        local time = dodoe.getTimeSystem()
        if time then self.state.saved = time:getSteadyTimeMs() / 1000 end
    end
    if self.input and self.input:isValid() then
        self.input:popInputContext(map)
        self.input:unregisterActionMap(map)
    end
end
return Game
