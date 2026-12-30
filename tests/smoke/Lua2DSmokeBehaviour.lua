-- Use on an empty entity in a scene with PrimaryCamera and Emberwild's walker.png atlas.
local Smoke = dodoe.ScriptBehaviour:extend()

local function checkSave()
    local save = dodoe.getSaveStore()
    assert(save and save:isValid())
    local slot = "smoke_" .. dodoe.unixTimeSeconds()
    assert(not save:exists(slot))
    local ok, reason = save:writeSlot("../bad", {})
    assert(not ok and reason == "invalid_slot")
    local original = { title = "营地 A1", items = { 5, false }, [0] = 42,
                       [9007199254740993] = "large", ["#0"] = "text", seen = { [2048] = true } }
    assert(save:writeSlot(slot, original))
    local cycle = {}
    cycle.self = cycle
    for _, bad in ipairs({ cycle, math.huge, { f = function() end }, { [true] = 1 } }) do
        ok, reason = save:writeSlot(slot, bad)
        assert(not ok and reason == "invalid_data")
    end
    assert(save:writeSlot(slot, false))
    local current, status = save:readSlot(slot)
    assert(current == false and status == "ok")
    local previous = assert(save:readSlot(slot, true))
    assert(previous.title == original.title and previous.items[2] == false and previous.items[1] == 5)
    assert(previous[0] == 42 and previous["#0"] == "text" and previous.seen[2048])
    assert(previous[9007199254740993] == "large")
    assert(save:deleteSlot(slot))
    local missing, err = save:readSlot(slot)
    assert(missing == nil and err == "not_found")
end

function Smoke:onStart()
    checkSave()
    local scene = dodoe.getWorld():getActiveScene()
    local camera = assert(scene:getMainCamera())
    local viewport = camera:getViewportRect()
    local point = Vector2.new(viewport.z * 0.23, viewport.w * 0.67)
    local back = camera:worldToScreen(assert(camera:screenToWorld(point)))
    assert(math.abs(point.x - back.x) < 0.01 and math.abs(point.y - back.y) < 0.01)
    local size = camera:getWorldSize()
    assert(size.x > 0 and size.y > 0 and math.abs(size.x / size.y - camera:getAspect()) < 0.001)

    local resources = dodoe.getResourceManager()
    local atlas = "Textures/walker.png"
    self.frames = {}
    for id = 1, 9 do
        local sprite = assert(resources:loadSprite(atlas, id))
        assert(sprite.localId == id and sprite.uvMaxX > sprite.uvMinX)
        self.frames[id] = sprite
    end
    assert(resources:loadSprite(atlas, 99999) == nil)
    local kind = dodoe.components.SpriteRendererComponent
    assert(not self.gameObject:hasComponent(kind))
    self.renderer = assert(self.gameObject:addComponent(kind))
    self.renderer.sprite = self.frames[1]
    assert(self.renderer.sprite.localId == 1)
    self.renderer.sprite = nil
    assert(self.renderer.sprite == nil)
    self.elapsed = 0

    local ui = dodoe.UI
    local image = assert(ui.createElement("Image", "smoke_image"))
    image.position = Vector2.new(15, 60)
    image.size = Vector2.new(65, 80)
    image.texture = self.frames[1].texture
    assert(ui.findImage("smoke_image").texture:isValid())
    assert(image:setSprite(self.frames[1]))
    local button = assert(ui.createElement("Button", "smoke_button"))
    button.position = Vector2.new(15, 15)
    button.label = "存"
    local width = button:getLayoutSize().x
    assert(width > 0 and width < button:getLabel().font_size * 2)
    button.label = "存\r\n档"
    assert(button:getLayoutSize().y == button:getLabel().font_size * 2)
    button.label = "存档 A1"
    assert(ui.findButton("smoke_button"):getLayoutSize().x > width)
    button:onClick(function() error("handler not removed") end)
    button:onClick(nil)
    button:onClick(function()
        button:onClick(nil)
        assert(ui.removeElement("smoke_button"))
        assert(not button:isValid())
        dodoe.logInfo("2D smoke click passed")
    end)
    self.button, self.image = button, image
    dodoe.logInfo("2D smoke checks passed. Click the label to test removal.")
end

function Smoke:onUpdate(dt)
    if not self.renderer then return end
    self.elapsed = self.elapsed + dt
    local frame = math.floor(self.elapsed * 6) % 9 + 1
    if frame == self.frame then return end
    self.frame = frame
    self.renderer.sprite = self.frames[frame]
    self.renderer.flip = frame % 2 == 0
    assert(self.renderer.sprite.localId == frame)
end

function Smoke:onFinalize()
    if self.button and self.button:isValid() then dodoe.UI.removeElement("smoke_button") end
    if self.image and self.image:isValid() then dodoe.UI.removeElement("smoke_image") end
    if self.renderer and self.gameObject:isValid() then
        self.gameObject:removeComponent(dodoe.components.SpriteRendererComponent)
    end
end

return Smoke
