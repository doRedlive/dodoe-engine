-- From the project root, run with Lua 5.4. No engine or external modules needed.
package.path = "Assets/Scripts/?.lua;" .. package.path
local C = require("Emberwild.Camp")
local L = require("Emberwild.Land")
local function run(s, seconds)
    for _ = 1, seconds * 60 do C.tick(s, 1 / 60, function() end) end
end
local function trial(strong, layout)
    local s = C.fresh()
    assert(not C.build(s, 0, {x = 1, y = 0}))
    assert(C.check(s, 1, {x = 1, y = 0}))
    assert(C.check(s, 1, {x = 3, y = 1}))
    for _, p in ipairs(layout or {{-1, 0}, {3, 0}}) do
        assert(not C.build(s, 1, {x = p[1], y = p[2]}))
    end
    s.strong = strong
    assert(not C.toggle(s))
    for _, path in ipairs(s.wave.paths) do
        for _, p in ipairs(path) do assert(not L.solid(L.at(s, p.x, p.y))) end
    end
    return s
end
local s = C.fresh()
assert(L.at(s, -3, -2) == 4)
assert(L.minX == -18 and L.maxX == 17 and L.minY == -18 and L.maxY == 17)
assert(L.at(s, -19, 0) == -2 and L.at(s, 18, 0) == -2 and L.at(s, 0, -19) == -2 and L.at(s, 0, 18) == -2)
for x = -1024, 1023, 32 do L.at(s, x, -999) end
assert(L.at(s, -3, -2) == 4)
for i = 1, 100 do L.move(s, .09, 0) end
assert(s.player.x < 7)
s.player = {x = 5, y = 2}
for i = 1, 120 do L.move(s, .08, 0) end
assert(s.player.x > 14)
s.player = {x = -2, y = -2}
C.gather(s, {x = -3, y = -2})
C.gather(s, {x = -3, y = -2})
assert(s.stone == 12)
s.player = {x = -4, y = -2}
C.gather(s, {x = -5, y = -2})
assert(s.wood == 26)
for _, pair in ipairs({{{{-1, 0}, {3, 0}}, 0}, {{{-4, 0}, {-5, 0}}, 20}, {{{2, 3}, {1, 4}}, 0}}) do
    for _, strong in ipairs({false, true}) do
        local a = trial(strong, pair[1])
        a.auto = false
        run(a, 40)
        print("layout", pair[1][1][1], strong, a.fire)
        assert(a.fire == (strong and pair[2] or 100))
    end
end
local near, far = trial(false), trial(false)
far.player = {x = 528, y = 232}
run(near, 24) run(far, 24)
assert(far.fang == 2 and far.wins == 1 and near.wood == far.wood and near.fire == far.fire)
run(near, 24)
assert(near.wins == 2)
C.upgrade(near, near.buildings[2])
assert(near.buildings[2].level == 2)
C.remove(near, near.buildings[1])
assert(#near.buildings == 0 and near.fang == 4 and near.stone == 10)
local tough = trial(true)
run(tough, 40)
assert(not tough.auto and tough.wins == 0 and #tough.buildings == 3)
far.saved = 1
assert(C.offline(far, 3601) == 120 and C.offline(far, 3601) == 0)
assert(C.offline(far, 33 * 3600) == 960)
far.paused = true
assert(C.offline(far, 43 * 3600) == 0)
print("OK: Lua simulation and web baselines")

-- Exercise the actual behaviours and UI against a minimal engine-host replacement.
-- This does not check GPU output or native binding ABI.
local function vec(x, y, z, a) return {x = x, y = y, z = z, a = a} end
Vector2, Vector3, Color = {new = vec}, {new = vec}, {new = vec}
local inputSubscriptions, nextSubscription = {}, 0
local input = {isValid = function() return true end,
    unregisterActionMap = function() end, registerActionMap = function() return true end,
    registerAction = function() end, bindKey2D = function() end, bindKey = function() end,
    bindMouseButton = function() end, pushInputContext = function() end, popInputContext = function() end,
    isActionDown = function() return false end}
function input:subscribe(name, phase, callback)
    nextSubscription = nextSubscription + 1
    inputSubscriptions[nextSubscription] = {name = name, phase = phase, callback = callback}
    return nextSubscription
end
function input:unsubscribe(id) inputSubscriptions[id] = nil end
local function emitAction(name)
    for _, subscription in pairs(inputSubscriptions) do
        if subscription.name == "Emberwild/" .. name then
            subscription.callback({action_name = name, map_name = "Emberwild",
                phase = subscription.phase, readValueAsButton = function() return true end})
        end
    end
end
local mx, my, scroll = 800, 486, 0
function input:getMousePosition() return vec(mx, my) end
function input:getMouseWheel() return vec(0, scroll) end
function input:getActionVector2() return vec(0, 0) end
local window = {getWidth = function() return 1600 end, getHeight = function() return 900 end,
    getPixelSize = function() return vec(1600, 900) end}
local enum = setmetatable({}, {__index = function(_, k) return k end})
local ScriptBehaviour = {}
ScriptBehaviour.__index = ScriptBehaviour
function ScriptBehaviour:extend()
    local class = {}
    class.__index = class
    setmetatable(class, {__index = self})
    return class
end
function ScriptBehaviour:onStart() end
function ScriptBehaviour:onUpdate() end
function ScriptBehaviour:onFixedUpdate() end
function ScriptBehaviour:onFinalize() end
local seconds = 1500
dodoe = {components = enum, KeyCode = enum, MouseCode = enum, InputActionValueType = enum,
    InputActionPhase = enum,
    getWorld = function() return {getActiveScene = function() return {} end} end,
    getInputManager = function() return input end, getWindow = function() return window end,
    getTimeSystem = function() return {getSteadyTimeMs = function() return seconds * 1000 end} end,
    logInfo = print, logWarn = error, ScriptBehaviour = ScriptBehaviour}
dodoe.UIBehaviour = ScriptBehaviour
dodoe.getResourceManager = function()
    return {loadSprite = function(_, path, slice)
        local valid = (path == "Textures/camp.png" or path == "Textures/walker.png") and slice >= 1 and slice <= 9
        assert(valid, "unexpected atlas slice " .. tostring(path) .. ":" .. tostring(slice))
        return {path = path, slice = slice}
    end}
end
local manager = {over = false}
local function yes() return true end
function manager:isPointerOverUI() return self.over end
function manager:open(path, context)
    local asset = assert(io.open("Assets/" .. path))
    local source = asset:read("a")
    asset:close()
    local controls = {}
    for id in source:gmatch('"id"%s*:%s*"([^"]+)"') do
        assert(not controls[id])
        controls[id] = {setSprite = yes}
    end
    local w = {}
    function w:find(id) return controls[id] end
    function w:createElement(kind, id, parent)
        assert(kind == "Panel" and controls[parent] and not controls[id])
        controls[id] = {}
        return controls[id]
    end
    local controller = require(assert(source:match('"controller"%s*:%s*"([^"]+)"'), "Missing controller"))
    self.hud = setmetatable({window = w, context = context}, {__index = controller})
    self.hud:onOpen(context)
    return w
end
dodoe.getUIManager = function() return manager end

local cam = {zoom = 1, ortho_size = 1.8}
local camTf = {position = vec(0, 0, 0)}
local function camExtents()
    local aspect, z = 1600 / 900, cam.zoom
    return cam.ortho_size * aspect / z, cam.ortho_size / z
end
function cam:getAspect() return 1600 / 900 end
function cam:getWorldSize()
    local hx, hy = camExtents()
    return vec(hx * 2, hy * 2)
end
function cam:screenToWorld(point)
    local hx, hy = camExtents()
    local center = camTf.position
    return vec(center.x + (2 * point.x / 1600 - 1) * hx, center.y + (1 - 2 * point.y / 900) * hy)
end
local CameraController = require("Emberwild.CameraController")
CameraController.gameObject = {
    getComponent = function() return cam end,
    getTransform = function() return camTf end
}
CameraController:onStart()
local arrows = 0
dodoe.emberwildWorldView = {
    render = function() end,
    arrow = function(_, ui, from, to, t)
        arrows = arrows + 1
        ui.shots[#ui.shots + 1] = {x = from.x * 0.34, y = -from.y * 0.2618 + 1.25 * 0.34,
            dx = to.x * 0.34 - from.x * 0.34, dy = -to.y * 0.2618 + .4 * 0.34 - (-from.y * 0.2618 + 1.25 * 0.34), time = t}
    end
}
local game = require("Emberwild.Game")
game:onStart()
local function frame(key, x, y)
    mx, my = x or 800, y or 486
    if key then emitAction(key) end
    game:onUpdate(1 / 60)
end
frame()
manager.over = true
manager.hud:onAction("Fire")
frame("Click", 885, 486)
assert(game.ui.tool == 0 and #game.state.buildings == 0)
manager.over = false
frame("Click", 885, 486)
frame("Tower")
frame("Click", 715, 486)
frame("Tower")
frame("Click", 1055, 486)
assert(#game.state.buildings == 3)
frame("Auto")
assert(game.state.wave)
for i = 1, 25 do frame() end
manager.hud:onAction("Help") frame()
assert(manager.hud.controls.Manual.visible)
frame("Cancel") frame("Map")
assert(manager.hud.controls.Survey.visible and #manager.hud.cells == 209)
frame("Cancel")
frame("Pause") assert(game.state.paused) frame("Pause")
scroll = -8
frame()
scroll = 0
for i = 1, 100 do
    game.state.player = {x = i * 17 - 850, y = i * 9 - 450}
    CameraController.x, CameraController.y = game.state.player.x, game.state.player.y
    frame()
end
manager.hud:onClose()
assert(not game.hud)
game:onFinalize()
local old = game.state.wood
seconds = seconds + 3600
game:onStart()
frame()
assert(math.floor(game.state.wood - old) == 120 and #game.state.buildings == 3)
manager.hud:onClose()
game:onFinalize()
print("OK: behaviour, camera, input, HUD")

-- Prefab view scripts read the shared session and update their own entity.
local function entityStub(id)
    local tf, sr = {}, {}
    local animator = {params = {}, frame = 0}
    function animator:setInt(name, value) self.params[name] = value end
    function animator:setBool(name, value) self.params[name] = value end
    function animator:setFloat(name, value) self.params[name] = value end
    function animator:getCurrentFrame() return self.frame end
    local go = {
        animator = animator,
        getTransform = function() return tf end,
        getComponent = function(_, component)
            if component == dodoe.components.AnimatorComponent then return animator end
            return sr
        end,
        getId = function() return id end
    }
    return go, tf, sr
end
local state = {clock = 0, player = {x = 1, y = 2}, buildings = {}}
local ui = {dir = 3, stride = 0, pace = 1, shots = {}}
dodoe.emberwildSession = {state = state, ui = ui, bindings = {}}
dodoe.emberwildCamera = {floorY = 0}
dodoe.emberwildLight = 1
local PlayerView = require("Emberwild.PlayerView")
local playerGo, ptf, psr = entityStub("player")
PlayerView.gameObject = playerGo
PlayerView:onStart()
PlayerView:onUpdate(1 / 60)
assert(math.abs(ptf.position.x - 0.34) < .001 and psr.sprite == nil and psr.order_in_layer == 206)
assert(playerGo.animator.params.Dir == 3 and playerGo.animator.params.Walking == false
    and playerGo.animator.params.Pace == 1)
ui.walk, ui.dir, ui.pace, ui.stride = true, 0, 1.5, 1
playerGo.animator.frame = 1
PlayerView:onUpdate(1 / 60)
assert(playerGo.animator.params.Dir == 0 and playerGo.animator.params.Walking == true
    and playerGo.animator.params.Pace == 1.5)
local scale = 1.82 * 34 / 384
assert(math.abs(ptf.scale.x - scale) < .001 and math.abs(ptf.scale.y - scale) < .001)
ui.walk = false
local BuildingView = require("Emberwild.BuildingView")
local buildingGo, btf, bsr = entityStub("building")
BuildingView.gameObject = buildingGo
BuildingView:onStart()
state.buildings = {{type = 1, x = 1, y = 0}}
dodoe.emberwildSession.bindings.building = state.buildings[1]
BuildingView:onUpdate(1 / 60)
assert(math.abs(btf.position.x - 0.34) < .001 and bsr.order_in_layer == 2)
local WolfView = require("Emberwild.WolfView")
local wolfGo, wtf, wsr = entityStub("wolf")
WolfView.gameObject = wolfGo
WolfView:onStart()
local wolf = {x = 0, y = 0, tough = false, index = 1, flip = true}
dodoe.emberwildSession.bindings.wolf = wolf
WolfView:onUpdate(1 / 60)
assert(wsr.flip == true and wsr.order_in_layer == 4)
print("OK: prefab view behaviours")

-- Exercise terrain invalidation and effect reuse with the prefab view.
local WorldView = require("Emberwild.WorldView")
local grove = {x = -1, y = 4, id = 5, sr = {}}
local harvest = {x = 3, y = 1, id = 4, sr = {}}
local view = setmetatable({
    terrain = {ground = {}, water = {}, grove = {grove, harvest}},
    pools = {}, sprites = {}, groups = {}, buildingViews = {}, wolfViews = {},
    scene = {}, resourceManager = {loadSprite = function() return {} end}
}, {__index = WorldView})
function view.scene:createEntity(name)
    local go, tf, sr = entityStub(name)
    go.active = true
    function go:addComponent() return sr end
    function go:setActive(active) self.active = active end
    return go
end
local terrainState = C.fresh()
view:updateTerrain(terrainState, 1)
assert(grove.alpha == 1 and harvest.alpha == 1)
assert(not C.build(terrainState, 0, {x = -1, y = 4}))
view:updateTerrain(terrainState, 1)
assert(grove.alpha == 0)
C.remove(terrainState, terrainState.buildings[1])
view:updateTerrain(terrainState, 1)
assert(grove.alpha == 1)
terrainState.player.x = 1.5
C.gather(terrainState, {x = 3, y = 1})
terrainState.player.x = 0
view:updateTerrain(terrainState, 1)
assert(harvest.alpha == 0)
local function checkPools(selection)
    view:render(terrainState, {shots = {}, selection = selection})
    for _, pool in pairs(view.pools) do
        for i, slot in ipairs(pool.all) do
            assert(slot.entity.active == (i <= pool.used))
        end
    end
end
local selected = {x = 1, y = 0, type = 1}
checkPools(selected)
local ring = view.pools.marks2.all[1]
checkPools(nil)
assert(not ring.entity.active)
checkPools(selected)
assert(view.pools.marks2.all[1] == ring and ring.entity.active)
print("OK: terrain cache and effect pools")
