local L = require("Emberwild.Land")
local sizes = require("Emberwild.Frames")
local WolfView = dodoe.ScriptBehaviour:extend()
local X, Y = 0.34, 0.2618

function WolfView:onStart()
    self.tf = self.gameObject:getTransform()
    self.sr = self.gameObject:getComponent(dodoe.components.SpriteRendererComponent)
    self.key = self.gameObject:getId()
    if self.sr then
        self.sr.color = Color.new(.96, .96, .96, 1)
    end
end

function WolfView:onUpdate(dt)
    local session = dodoe.emberwildSession
    if not session or not session.bindings or not self.tf or not self.sr then
        return
    end
    local e = session.bindings[self.key]
    if not e then
        return
    end
    local s = session.state
    local t = s.clock

    local h = (e.tough and .94 or .7) * X
    local dims = sizes[e.tough and "camp4" or "camp3"]
    local w = h * dims[1] / dims[2]
    local bob = math.abs(math.sin(t * 9 + e.index)) * 0.02
    local px, py = e.x * X, -e.y * Y + h / 2 + bob
    local sx, sy = w / dims[1], h / dims[2]
    if self.px ~= px or self.py ~= py then
        self.tf.position = Vector3.new(px, py, 0)
        self.px, self.py = px, py
    end
    if self.sx ~= sx or self.sy ~= sy then
        self.tf.scale = Vector3.new(sx, sy, 1)
        self.sx, self.sy = sx, sy
    end
    local flip = e.flip or false
    if self.flip ~= flip then
        self.sr.flip = flip
        self.flip = flip
    end
    local order = L.round(e.y * 100) + 4
    if self.order ~= order then
        self.sr.sorting_layer = 0
        self.sr.order_in_layer = order
        self.order = order
    end
end

return WolfView
