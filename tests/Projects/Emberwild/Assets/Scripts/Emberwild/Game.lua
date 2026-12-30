local L = require("Emberwild.Land")
local C = require("Emberwild.Camp")
local InputManager = require("Emberwild.InputManager")
local Game = dodoe.ScriptBehaviour:extend()
local profile = dodoe.profileScope or function(_, fn, ...) return fn(...) end
local step = 1 / 60
local actions = {"Cancel", "Pause", "Help", "Map", "Fire", "Tower", "Lamp", "Bait",
    "Collect", "Auto", "Strong", "Remove", "Upgrade", "Click"}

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
        if action == "Cancel" or action == ui.overlay then
            clear(ui)
        end
        return
    end
    if action == "Cancel" then
        clear(ui)
    elseif action == "Help" or action == "Map" then
        clear(ui)
        ui.overlay = action
    elseif action == "Pause" then
        s.paused = not s.paused
    elseif action == "Collect" then
        message(ui, C.gather(s))
    elseif action == "Strong" then
        if not s.wave then
            s.strong = not s.strong
        end
    elseif action == "Bait" or action == "Auto" then
        clear(ui)
        local command = action == "Auto" and C.toggle or C.begin
        message(ui, command(s))
    elseif tools[action] then
        local k = tools[action]
        local old = ui.tool
        clear(ui)
        if s.wave then
            message(ui, "守夜中，结束后再建造")
        elseif k == 0 and s.buildings[1] then
            ui.selection = s.buildings[1]
        elseif old ~= k then
            ui.tool = k
        end
    elseif action == "Upgrade" then
        message(ui, C.upgrade(s, ui.selection))
    elseif action == "Remove" and ui.selection and not s.wave then
        if ui.selection.type == 0 and not ui.confirm then
            ui.confirm = true
        else
            C.remove(s, ui.selection)
            clear(ui)
        end
    elseif action == "Click" then
        local p = ui.cursor
        if ui.tool then
            local err = C.build(s, ui.tool, p)
            if err then
                message(ui, err)
            else
                clear(ui)
            end
            return
        end
        clear(ui)
        for _, b in ipairs(s.buildings) do
            if b.x == p.x and (b.y == p.y or b.y == p.y + 1) then
                ui.selection = b
                return
            end
        end
        for j = p.y, p.y + 2 do
            if L.harvest(L.at(s, p.x, j)) then
                message(ui, C.gather(s, {x = p.x, y = j}))
                return
            end
        end
    end
end

function Game:onStart()
    assert(dodoe.getWorld():getActiveScene())
    assert(InputManager.start(), "Cannot create Emberwild input context")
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
    if time then
        C.offline(s, time:getSteadyTimeMs() / 1000)
    end
    self.emit = function(kind, a, b)
        if kind == "arrow" then
            local view = dodoe.emberwildWorldView
            if view then
                view:arrow(ui, a, b, s.clock)
            end
        elseif kind == "bite" then
            message(ui, "狼群突破   火力减少 20")
        elseif kind == "won" then
            message(ui, a == 1 and "守住了   木料 +4   石料 +1   兽牙 +2" or "守住了   木料 +12   石料 +3   兽牙 +6")
        elseif kind == "lost" then
            message(ui, "失守   保留营地与物资   重新布防后再试")
        end
    end
    self.uiManager = dodoe.getUIManager()
    self.action = function(id)
        act(s, ui, id)
    end
    local manager = self.uiManager
    for _, name in ipairs(actions) do
        local action = name
        InputManager.on(action, function()
            if action == "Click" and manager:isPointerOverUI() then
                return
            end
            act(s, ui, action)
        end)
    end
    self.hudWindow = assert(self.uiManager:open("UI/GameHUD.doui", self))
    self.ready = true
    dodoe.logInfo("[Emberwild] Wilderness ready. WASD move, H help, 1 camp, 2 tower, 4 bait.")
end

local function updateInput(s, ui, dt)
    if ui.notice then
        ui.remaining = ui.remaining - dt
        if ui.remaining <= 0 then
            ui.notice = nil
        end
    end
    local cam = dodoe.emberwildCamera
    local wheel = InputManager.getMouseWheel()
    if cam then
        cam:follow(s.player, dt, not ui.overlay and wheel and wheel.y or 0)
        local mouse = InputManager.getMousePosition()
        ui.cursor = cam:tile(mouse.x, mouse.y)
    end
    InputManager.update()
end

local function simulate(self, s, ui, dt)
    if not s.paused and not ui.overlay then
        local m = InputManager.getMoveVector()
        local d = math.sqrt(m.x * m.x + m.y * m.y)
        local run = InputManager.isDown("Run")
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
end

function Game:onUpdate(dt)
    if not self.ready then
        return
    end
    local s, ui = self.state, self.ui
    dt = math.min(math.max(0, dt), .25)
    profile("Emberwild::inputAndCamera", updateInput, s, ui, dt)
    profile("Emberwild::simulate", simulate, self, s, ui, dt)
    profile("Emberwild::reveal", L.reveal, s)
    local cam = dodoe.emberwildCamera
    local view = dodoe.emberwildWorldView
    if view then
        profile("Emberwild::view", view.render, view, s, ui)
    end
    if self.hud and cam then
        profile("Emberwild::hud", self.hud.refresh, self.hud, cam, s, ui)
    end
end

function Game:onFinalize()
    self.ready = false
    if self.state then
        local time = dodoe.getTimeSystem()
        if time then
            self.state.saved = time:getSteadyTimeMs() / 1000
        end
    end
    InputManager.stop()
end

return Game
