local L = require("Emberwild.Land")
local Camera = dodoe.ScriptBehaviour:extend()
local X, Y = 34, 26.18
Camera.tileWidth, Camera.tileHeight = X, Y

function Camera:onStart()
    self.camera = self.gameObject:getComponent(dodoe.components.CameraComponent)
    self.tf = self.gameObject:getTransform()
    self.window = dodoe.getWindow()
    self.zoom = 1
    self.width, self.height = 1, 1
    self.halfX, self.halfY = 0, 0
    self.floorY = 0
    dodoe.emberwildCamera = self
end

function Camera:follow(player, dt, scroll)
    local w = self.window
    self.width, self.height = math.max(1, w:getWidth()), math.max(1, w:getHeight())
    local pixels = w:getPixelSize()
    local aspect = pixels.y > 0 and pixels.x / pixels.y or self.width / self.height
    self.zoom = math.max(.72, math.min(1.68, self.zoom * 1.1 ^ scroll))
    local z = self.zoom * math.max(1, aspect / (16 / 9))
    self.halfY, self.halfX = 180 / z, 180 * aspect / z
    local k = 1 - math.exp(-12 * dt)
    self.x = self.x and self.x + (player.x - self.x) * k or player.x
    self.y = self.y and self.y + (player.y - self.y) * k or player.y
    local marginX = self.halfX / X + .75
    local marginY = self.halfY / Y + .75
    local minX, maxX = L.minX - .5 + marginX, L.maxX + .5 - marginX
    local minY, maxY = L.minY - .5 + marginY, L.maxY + .5 - marginY
    if minX <= maxX then self.x = math.max(minX, math.min(maxX, self.x)) end
    if minY <= maxY then self.y = math.max(minY, math.min(maxY, self.y)) end
    self.floorY = math.floor(self.y)
    self.camera.zoom = z
    self.tf.position = Vector3.new(self.x * X, -self.y * Y + 2 * self.halfY * .04, 0)
end

function Camera:tile(mx, my)
    return {x = L.round(self.x + (mx / self.width - .5) * 2 * self.halfX / X),
            y = L.round(self.y + (my / self.height - .54) * 2 * self.halfY / Y)}
end

function Camera:onFinalize()
    if dodoe.emberwildCamera == self then dodoe.emberwildCamera = nil end
end

return Camera
