local L = require("Emberwild.Land")
local Camp = require("Emberwild.Camp")
local sizes = require("Emberwild.Frames")
local WorldView = dodoe.ScriptBehaviour:extend()
local X, Y = 0.34, 0.2618
local buildingPrefabs = {[0] = "Prefabs/Campfire.prefab", [1] = "Prefabs/Tower.prefab", [2] = "Prefabs/Lamp.prefab"}
local wolfPrefabs = {[false] = "Prefabs/Wolf.prefab", [true] = "Prefabs/ToughWolf.prefab"}
local structures = {[0] = 1.15, 1.83, 1.55}

local function v3(x, y, z)
    return Vector3.new(x, y, z)
end

local function hide(slot)
    if not slot.hidden then
        if slot.entity.setActive then
            slot.entity:setActive(false)
        else
            slot.tf.position = v3(1000, 1000, 0)
            slot.x = nil
        end
        slot.hidden = true
    end
end

local function parentFor(name)
    return "Effects"
end

local function obscures(treeX, treeY, h, p)
    return treeY >= p.y and (treeY - p.y) * Y < h and math.abs(treeX - p.x) * X < h * .38
end

function WorldView:onStart()
    self.scene = dodoe.getWorld():getActiveScene()
    self.resourceManager = dodoe.getResourceManager()
    self.groups = {}
    for _, name in ipairs({"Actors", "Buildings", "Effects"}) do
        self.groups[name] = self.scene:findEntityByName(name)
    end
    self.pools = {}
    self.sprites = {}
    self.buildingViews = {}
    self.wolfViews = {}
    self.terrain = {ground = {}, water = {}, grove = {}}
    self.lastTerrainLight = nil
    self:collectTerrain()
    dodoe.emberwildWorldView = self
end

-- The map is authored as prefab chunks in the scene. Collect the placed
-- sprites once so the runtime only updates tint/occlusion, never spawns map objects.
function WorldView:collectTerrain()
    for _, entity in ipairs(self.scene:findEntitiesByTag("TerrainGround")) do
        self.terrain.ground[#self.terrain.ground + 1] = {
            sr = entity:getComponent(dodoe.components.SpriteRendererComponent)
        }
    end
    for _, entity in ipairs(self.scene:findEntitiesByTag("TerrainWater")) do
        self.terrain.water[#self.terrain.water + 1] = {
            sr = entity:getComponent(dodoe.components.SpriteRendererComponent)
        }
    end
    for _, entity in ipairs(self.scene:findEntitiesByTag("TerrainGrove")) do
        local name = entity:getName()
        local id, x, y = name:match("^grove_(%d+)_(%-?%d+)_(%-?%d+)$")
        if id then
            local tf = entity:getTransform()
            local sr = entity:getComponent(dodoe.components.SpriteRendererComponent)
            local dims = sizes["grove" .. id]
            local h = 1
            if tf and dims then
                h = tf.scale.y * dims[2]
            end
            self.terrain.grove[#self.terrain.grove + 1] = {
                sr = sr, id = tonumber(id), x = tonumber(x), y = tonumber(y), h = h, alpha = 1, light = -1
            }
        end
    end
end

function WorldView:updateTerrain(s, light)
    local cache = self.terrain
    local rebuild = cache.state ~= s or cache.revision ~= s.terrainRevision
    if not rebuild and not s.wave and not cache.wave and self.lastTerrainLight == light
        and cache.px == s.player.x and cache.py == s.player.y then
        return
    end
    cache.px, cache.py, cache.wave = s.player.x, s.player.y, not not s.wave
    if self.lastTerrainLight ~= light then
        local groundColor = Color.new(.77 * light, .84 * light, .86 * light, 1)
        for _, ground in ipairs(self.terrain.ground) do
            ground.sr.color = groundColor
        end
        local waterColor = Color.new(.21 * light, .35 * light, .4 * light, 1)
        for _, water in ipairs(self.terrain.water) do
            water.sr.color = waterColor
        end
        self.lastTerrainLight = light
    end
    if rebuild then
        cache.state, cache.revision = s, s.terrainRevision
        local built = {}
        for _, b in ipairs(s.buildings) do
            built[L.key(b.x, b.y)] = true
        end
        for _, grove in ipairs(cache.grove) do
            local key = L.key(grove.x, grove.y)
            grove.baseAlpha = 1
            if s.cut[key] or built[key] then
                grove.baseAlpha = 0
            elseif grove.id < 3 then
                for _, b in ipairs(s.buildings) do
                    if obscures(grove.x, grove.y, grove.h, b) then
                        grove.baseAlpha = .3
                        break
                    end
                end
            end
        end
    end
    for _, grove in ipairs(cache.grove) do
        local alpha = grove.baseAlpha
        if alpha == 1 and grove.id < 3 then
            if obscures(grove.x, grove.y, grove.h, s.player) then
                alpha = .3
            elseif s.wave then
                for _, e in ipairs(s.wave.pack) do
                    if obscures(grove.x, grove.y, grove.h, e) then
                        alpha = .3
                        break
                    end
                end
            end
        end
        local l = alpha == 0 and 0 or (light + (1 - light) * math.max(0, 1 - L.dist(s.player, grove) * .32))
        if grove.light ~= l or grove.alpha ~= alpha then
            grove.sr.color = Color.new(l, l, l, alpha)
            grove.light, grove.alpha = l, alpha
        end
    end
end

function WorldView:acquire(name, layer)
    local pool = self.pools[name]
    if not pool then
        pool = {all = {}, used = 0, last = 0}
        self.pools[name] = pool
    end
    local slot = pool.all[pool.used + 1]
    if slot then
        return pool, slot
    end

    local index = #pool.all + 1
    local entity = self.scene:createEntity("Sprite_" .. name .. "_" .. index)
    local tf = entity:getTransform()
    local sr = entity:addComponent(dodoe.components.SpriteRendererComponent)
    local sheet, atlas = name:match("^(%a+)(%d+)$")
    local sprite = self.sprites[name]
    if sprite == nil then
        sprite = self.resourceManager:loadSprite("Textures/" .. sheet .. ".png", tonumber(atlas) + 1) or false
        self.sprites[name] = sprite
    end
    if sprite then
        sr.sprite = sprite
    end
    sr.flip = false
    sr.pivot = Vector2.new(0, 0)
    sr.depth = 0
    sr.sorting_layer = layer or 0
    sr.order_in_layer = 0
    sr.color = Color.new(1, 1, 1, 1)
    tf.position = v3(1000, 1000, 0)
    local parent = self.groups[parentFor(name)]
    if parent then
        entity:setParent(parent)
    end
    slot = {entity = entity, tf = tf, sr = sr}
    pool.all[index] = slot
    return pool, slot
end

-- Runtime pool for transient effects (marks, arrows, range rings, placement preview).
-- It never creates terrain or map sprites.
function WorldView:draw(name, x, y, w, h, layer, order, r, g, b, a, flip, angle)
    local pool, slot = self:acquire(name, layer)
    pool.used = pool.used + 1
    local dims = sizes[name]
    w = w or h * dims[1] / dims[2]
    local tf, sr = slot.tf, slot.sr
    if slot.x ~= x or slot.y ~= y then
        tf.position = v3(x, y, 0)
        slot.x, slot.y = x, y
    end
    if slot.hidden and slot.entity.setActive then
        slot.entity:setActive(true)
    end
    slot.hidden = false
    if slot.w ~= w or slot.h ~= h then
        tf.scale = v3(w / dims[1], h / dims[2], 1)
        slot.w, slot.h = w, h
    end
    angle = angle or 0
    if slot.angle ~= angle then
        tf.rotation = v3(0, 0, angle)
        slot.angle = angle
    end
    layer = layer or 0
    if slot.layer ~= layer then
        sr.sorting_layer = layer
        slot.layer = layer
    end
    order = order or 0
    if slot.order ~= order then
        sr.order_in_layer = order
        slot.order = order
    end
    flip = flip or false
    r, g, b, a = r or 1, g or 1, b or 1, a or 1
    if slot.r ~= r or slot.g ~= g or slot.b ~= b or slot.a ~= a then
        sr.color = Color.new(r, g, b, a)
        slot.r, slot.g, slot.b, slot.a = r, g, b, a
    end
    if slot.flip ~= flip then
        sr.flip = flip
        slot.flip = flip
    end
end

function WorldView:syncBuildings(s, bindings)
    local views = self.buildingViews
    local active = {}
    for _, b in ipairs(s.buildings) do
        active[b] = true
        if not views[b] then
            local group = self.groups.Buildings
            local go = group and group:instantiatePrefab(buildingPrefabs[b.type])
            if go then
                local id = go:getId()
                local h = structures[b.type] * X
                go:getTransform().position = v3(b.x * X, -b.y * Y + h / 2, 0)
                views[b] = {go = go, id = id}
                bindings[id] = b
            end
        end
    end
    for b, view in pairs(views) do
        if not active[b] then
            bindings[view.id] = nil
            if view.go:isValid() then
                view.go:destroy()
            end
            views[b] = nil
        end
    end
end

function WorldView:syncWolves(s, bindings)
    local views = self.wolfViews
    local active = {}
    local pack = s.wave and s.wave.pack or {}
    for _, e in ipairs(pack) do
        active[e] = true
        if not views[e] then
            local group = self.groups.Actors
            local go = group and group:instantiatePrefab(wolfPrefabs[not not e.tough])
            if go then
                local id = go:getId()
                local h = (e.tough and .94 or .7) * X
                go:getTransform().position = v3(e.x * X, -e.y * Y + h / 2, 0)
                views[e] = {go = go, id = id}
                bindings[id] = e
            end
        end
    end
    for e, view in pairs(views) do
        if not active[e] then
            bindings[view.id] = nil
            if view.go:isValid() then
                view.go:destroy()
            end
            views[e] = nil
        end
    end
end

function WorldView:ring(p, r, ok)
    self:draw("marks2", p.x * X, -p.y * Y, X * r * 2.1, Y * r * 2.1, -1, 0, 1, ok and .88 or .22, .46, .85)
end

function WorldView:arrow(ui, from, to, t)
    local x, y = from.x * X, -from.y * Y + 1.25 * X
    ui.shots[#ui.shots + 1] = {x = x, y = y, dx = to.x * X - x, dy = -to.y * Y + .4 * X - y, time = t}
end

function WorldView:render(s, ui)
    for _, pool in pairs(self.pools) do
        pool.last = pool.used
        pool.used = 0
    end
    local t = s.clock
    local light = math.floor(64 * (.72 + .26 * math.sin((t + 30) * math.pi / 90))) / 64
    dodoe.emberwildLight = light
    local cam = dodoe.emberwildCamera
    if not cam then
        return
    end
    local session = dodoe.emberwildSession
    local bindings = session and session.bindings or {}
    self:syncBuildings(s, bindings)
    self:syncWolves(s, bindings)
    if dodoe.profileScope then
        dodoe.profileScope("Emberwild::background", self.updateTerrain, self, s, light)
    else
        self:updateTerrain(s, light)
    end

    for _, b in ipairs(s.buildings) do
        if b.type == 0 then
            self:draw("marks1", b.x * X, -b.y * Y + 0.14, 1.62, 1.42, 1, 0, 1, .54, .12, .38 + .045 * math.sin(t * 8))
        elseif b.type == 2 then
            self:draw("marks1", b.x * X + 0.04, -b.y * Y + 0.24, 0.72, 0.7, 1, 0, .35, .87, 1, .42)
        end
    end

    local p = s.player
    local bob = ui.walk and math.abs(math.sin(ui.stride * math.pi / 2)) * 0.02 or math.sin(t * 2.6) * 0.0065
    self:draw("marks1", p.x * X, -p.y * Y, 0.54, 0.15, -1, 0, .04, .04, .05, .8)
    self:draw("marks1", p.x * X + (ui.flip and -0.14 or 0.14), -p.y * Y + 0.15 + bob, 1.09, 1.01, 1, 0, 1, .68, .21, .43)

    if s.wave then
        for _, e in ipairs(s.wave.pack) do
            local h = e.tough and .94 or .7
            self:draw("marks0", e.x * X, -e.y * Y + h * X + 0.04, 0.2 * e.hp / e.max, 0.02, 2, 0, e.slow and .34 or .94, e.slow and .9 or .26, .23)
        end
    end
    for i = #ui.shots, 1, -1 do
        local f = ui.shots[i]
        local u = (t - f.time) / .19
        if u >= 1 then
            table.remove(ui.shots, i)
        else
            self:draw("marks0", f.x + f.dx * u, f.y + f.dy * u, 0.13, 0.012, 2, 1, 1, .85, .55, 1, false, math.deg(math.atan(f.dy, f.dx)))
        end
    end
    if ui.tool then
        local q = ui.cursor
        local ok = not Camp.check(s, ui.tool, q)
        if ui.tool ~= 0 and s.buildings[1] then
            self:ring(s.buildings[1], 6, true)
        end
        self:ring(q, Camp.plans[ui.tool].range, ok)
        local h = structures[ui.tool] * X
        self:draw("camp" .. ui.tool, q.x * X, -q.y * Y + h / 2, nil, h, 2, 3, 1, ok and 1 or .25, .68, .66)
    elseif ui.selection then
        self:ring(ui.selection, Camp.plans[ui.selection.type].range, true)
    end
    for _, pool in pairs(self.pools) do
        for i = pool.used + 1, pool.last do
            hide(pool.all[i])
        end
    end
end

function WorldView:onFinalize()
    local session = dodoe.emberwildSession
    local bindings = session and session.bindings
    for _, view in pairs(self.buildingViews) do
        if bindings then
            bindings[view.id] = nil
        end
        if view.go:isValid() then
            view.go:destroy()
        end
    end
    for _, view in pairs(self.wolfViews) do
        if bindings then
            bindings[view.id] = nil
        end
        if view.go:isValid() then
            view.go:destroy()
        end
    end
    self.buildingViews = {}
    self.wolfViews = {}
    for _, pool in pairs(self.pools) do
        for _, slot in ipairs(pool.all) do
            if slot.entity:isValid() then
                slot.entity:destroy()
            end
        end
    end
    self.pools = {}
    if dodoe.emberwildWorldView == self then
        dodoe.emberwildWorldView = nil
    end
end

return WorldView
