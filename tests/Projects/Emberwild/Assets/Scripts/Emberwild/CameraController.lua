local L = require("Emberwild.Land")
local CameraController = dodoe.ScriptBehaviour:extend()
local X, Y = 0.34, 0.2618
CameraController.tileWidth, CameraController.tileHeight = X, Y

function CameraController:onStart()
    self.camera = self.gameObject:getComponent(dodoe.components.CameraComponent)
    self.tf = self.gameObject:getTransform()
    self.window = dodoe.getWindow()
    self.zoom = 1
    self.cameraZoom, self.cameraX, self.cameraY = nil, nil, nil
    self.width, self.height = 1, 1
    self.halfX, self.halfY = 0, 0
    self.floorY = 0
    dodoe.emberwildCamera = self
end

function CameraController:follow(player, dt, scroll)
    local w = self.window
    self.width, self.height = math.max(1, w:getWidth()), math.max(1, w:getHeight())
    self.zoom = math.max(.72, math.min(1.68, self.zoom * 1.1 ^ scroll))
    local z = self.zoom * math.max(1, self.camera:getAspect() / (16 / 9))
    if self.cameraZoom ~= z then
        self.camera.zoom = z
        self.cameraZoom = z
    end
    local size = self.camera:getWorldSize()
    self.halfX, self.halfY = size.x * .5, size.y * .5
    local k = 1 - math.exp(-12 * dt)
    self.x = self.x and self.x + (player.x - self.x) * k or player.x
    self.y = self.y and self.y + (player.y - self.y) * k or player.y
    local marginX = self.halfX / X + .75
    local marginY = self.halfY / Y + .75
    local minX, maxX = L.minX - .5 + marginX, L.maxX + .5 - marginX
    local minY, maxY = L.minY - .5 + marginY, L.maxY + .5 - marginY
    if minX <= maxX then
        self.x = math.max(minX, math.min(maxX, self.x))
    end
    if minY <= maxY then
        self.y = math.max(minY, math.min(maxY, self.y))
    end
    self.floorY = math.floor(self.y)
    local x, y = self.x * X, -self.y * Y + 2 * self.halfY * .04
    if self.cameraX ~= x or self.cameraY ~= y then
        self.tf.position = Vector3.new(x, y, 0)
        self.cameraX, self.cameraY = x, y
    end
end

function CameraController:tile(mx, my)
    local world = self.camera:screenToWorld(Vector2.new(mx, my))
    return {x = L.round(world.x / X), y = L.round(-world.y / Y)}
end

function CameraController:onFinalize()
    if dodoe.emberwildCamera == self then
        dodoe.emberwildCamera = nil
    end
end

return CameraController
