local L = require("Emberwild.Land")
local sizes = require("Emberwild.Frames")
local BuildingView = dodoe.ScriptBehaviour:extend()
local X, Y = 0.34, 0.2618
local structures = {[0] = 1.15, 1.83, 1.55}

function BuildingView:onStart()
    self.tf = self.gameObject:getTransform()
    self.sr = self.gameObject:getComponent(dodoe.components.SpriteRendererComponent)
    self.key = self.gameObject:getId()
    self.color = nil
end

function BuildingView:onUpdate(dt)
    local session = dodoe.emberwildSession
    if not session or not session.bindings or not self.tf or not self.sr then
        return
    end
    local b = session.bindings[self.key]
    if not b then
        return
    end
    local s = session.state
    local light = dodoe.emberwildLight or 1

    local h = structures[b.type] * X
    local dims = sizes["camp" .. b.type]
    local w = h * dims[1] / dims[2]
    local px, py = b.x * X, -b.y * Y + h / 2
    local sx, sy = w / dims[1], h / dims[2]
    if self.px ~= px or self.py ~= py then
        self.tf.position = Vector3.new(px, py, 0)
        self.px, self.py = px, py
    end
    if self.sx ~= sx or self.sy ~= sy then
        self.tf.scale = Vector3.new(sx, sy, 1)
        self.sx, self.sy = sx, sy
    end
    local order = L.round(b.y * 100) + 2
    if self.order ~= order then
        self.sr.sorting_layer = 0
        self.sr.order_in_layer = order
        self.order = order
    end
    local l = b.type == 1 and light or 1
    if self.color ~= l then
        self.sr.color = Color.new(l, l, l, 1)
        self.color = l
    end
end

return BuildingView
