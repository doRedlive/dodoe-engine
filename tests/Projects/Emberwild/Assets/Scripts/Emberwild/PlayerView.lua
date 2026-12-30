local L = require("Emberwild.Land")
local sizes = require("Emberwild.Frames")
local PlayerView = dodoe.ScriptBehaviour:extend()
local X, Y = 0.34, 0.2618
local walkOffsets = {0, 1, 0, 2}

function PlayerView:onStart()
    self.tf = self.gameObject:getTransform()
    self.sr = self.gameObject:getComponent(dodoe.components.SpriteRendererComponent)
    self.animator = self.gameObject:getComponent(dodoe.components.AnimatorComponent)
end

function PlayerView:onUpdate(dt)
    local session = dodoe.emberwildSession
    if not session or not session.state or not self.tf or not self.sr then
        return
    end
    local s, ui = session.state, session.ui

    local dir = ui.dir or 3
    local walking = ui.walk and true or false
    local pace = ui.pace or 1
    if self.animator then
        if self.dir ~= dir then
            self.animator:setInt("Dir", dir)
            self.dir = dir
        end
        if self.walking ~= walking then
            self.animator:setBool("Walking", walking)
            self.walking = walking
        end
        if self.pace ~= pace then
            self.animator:setFloat("Pace", pace)
            self.pace = pace
        end
    end

    local frameId = self.animator and self.animator:getCurrentFrame() or 0
    local offset = walkOffsets[frameId + 1] or 0
    local frame = dir + offset
    local t = s.clock
    local p = s.player
    local bob = ui.walk and math.abs(math.sin(ui.stride * math.pi / 2)) * 0.02 or math.sin(t * 2.6) * 0.0065
    local h = 1.82 * X
    local dims = sizes["walker" .. frame]
    local w = h * dims[1] / dims[2]
    local px, py = p.x * X, -p.y * Y + h / 2 + bob
    local sx, sy = w / dims[1], h / dims[2]
    if self.px ~= px or self.py ~= py then
        self.tf.position = Vector3.new(px, py, 0)
        self.px, self.py = px, py
    end
    if self.sx ~= sx or self.sy ~= sy then
        self.tf.scale = Vector3.new(sx, sy, 1)
        self.sx, self.sy = sx, sy
    end
    local flip = ui.flip or false
    if self.flip ~= flip then
        self.sr.flip = flip
        self.flip = flip
    end
    local order = L.round(p.y * 100) + 6
    if self.order ~= order then
        self.sr.sorting_layer = 0
        self.sr.order_in_layer = order
        self.order = order
    end
end

return PlayerView
