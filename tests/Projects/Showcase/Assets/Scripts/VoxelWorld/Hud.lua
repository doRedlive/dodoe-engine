local config = require("VoxelWorld.config")
local state = require("VoxelWorld.state")

local Hud = dodoe.ScriptBehaviour:extend()

local function getInputManager()
    local ok, manager = pcall(dodoe.getInputManager)
    if not ok or manager == nil or not manager:isValid() then return nil end
    return manager
end

function Hud:onStart()
    self.ready = false
    self.root = nil
    self.size_width = 0
    self.size_height = 0
    self.info_label = nil
    self.hotbar_label = nil
    local window_ok, window = pcall(dodoe.getWindow)
    self.window = (window_ok and window) or nil
    self.help_visible = true
    self.refresh_timer = 0.0
    self:setupHud()
end

function Hud:relayoutLabel(label)
    if label == nil then return end
    pcall(function()
        -- UILabel measures itself on the first layout pass; run a second pass
        -- so anchors and pivots resolve against the measured size.
        label:ensureLayout()
        label:ensureLayout()
    end)
end

function Hud:createLabel(element_id, text, font_size, ax, ay, px, py, ox, oy, r, g, b, a, alignment)
    local document = dodoe.UIDocument
    local element = document.createElement("Label", element_id)
    if element == nil then return nil end
    local label = document.findLabel(element_id)
    if label == nil then return nil end
    label.anchor_min = Vector2.new(ax, ay)
    label.anchor_max = Vector2.new(ax, ay)
    label.pivot = Vector2.new(px, py)
    label.position = Vector2.new(ox, oy)
    label.font_size = font_size
    label.color = Color.new(r, g, b, a)
    label:setTextAlignment(alignment)
    label.depth = 10.0
    label.text = text
    label.size = Vector2.new(0.0, 0.0)
    self:relayoutLabel(label)
    return label
end

function Hud:setupHud()
    self.ready = false
    self.root = nil
    self.info_label = nil
    self.hotbar_label = nil
    local document = dodoe.UIDocument
    if document == nil then
        dodoe.logWarn("[VoxelWorld] HUD disabled: UIDocument API unavailable")
        return
    end
    local ok, err = pcall(function()
        local layout_path = config.hud_layout
        if dodoe.resolveAssetPath then
            layout_path = dodoe.resolveAssetPath(layout_path)
        end
        if not document.loadLayout(layout_path) then
            dodoe.logWarn("[VoxelWorld] HUD layout not found: " .. tostring(layout_path))
            return
        end
        local root = document.getRoot()
        if root == nil then return end
        self.root = root
        self.size_width = 0
        self.size_height = 0
        local text_anchor = dodoe.TextAnchor
        self:createLabel(
            "VoxelCrosshair", "+", 24,
            0.5, 0.5, 0.5, 0.5, 0.0, 0.0,
            1.0, 1.0, 1.0, 0.95, text_anchor.MiddleCenter
        )
        self.info_label = self:createLabel(
            "VoxelInfo", "", 13,
            0.0, 0.0, 0.0, 0.0, 12.0, 10.0,
            1.0, 1.0, 1.0, 0.95, text_anchor.UpperLeft
        )
        self.hotbar_label = self:createLabel(
            "VoxelHotbar", "", 14,
            0.5, 1.0, 0.5, 1.0, 0.0, -12.0,
            1.0, 0.94, 0.68, 0.98, text_anchor.MiddleCenter
        )
        if self.info_label == nil and self.hotbar_label == nil then return end
        self.ready = true
    end)
    if not ok then
        self.ready = false
        dodoe.logWarn("[VoxelWorld] HUD disabled: " .. tostring(err))
    end
end

function Hud:setLabelText(label, text)
    if label == nil then return end
    if label.text == text then return end
    label.text = text
    label.size = Vector2.new(0.0, 0.0)
    self:relayoutLabel(label)
end

function Hud:syncSize(width, height)
    if not self.ready or self.root == nil then return end
    if self.size_width == width and self.size_height == height then return end
    self.size_width = width
    self.size_height = height
    self.root.size = Vector2.new(width, height)
end

function Hud:refreshHud(seed, mode, time_name, feet, target_block_name, help_visible, selected_slot)
    if not self.ready then return end
    local mode_name = mode == "fly" and "FLY" or "WALK"
    local target_text = target_block_name and string.upper(target_block_name) or "NONE"
    local held = config.hotbar[selected_slot] or config.hotbar[1]
    local lines = {
        string.format("VOXEL WORLD - SEED %s", tostring(seed)),
        string.format("MODE: %s  TIME: %s", mode_name, tostring(time_name)),
        string.format("XYZ: %.1f %.1f %.1f", feet[1] or 0.0, feet[2] or 0.0, feet[3] or 0.0),
        string.format("TARGET: %s  HELD: %s", target_text, string.upper(held)),
    }
    if help_visible then
        lines[#lines + 1] = "WASD: MOVE  SPACE: JUMP/UP  SHIFT: SPRINT/DOWN"
        lines[#lines + 1] = "HOLD RMB: LOOK  LMB: BREAK  RMB TAP / F: PLACE"
        lines[#lines + 1] = "1-8 / WHEEL: BLOCK  G: FLY  N: TIME  R: NEW WORLD  H: HELP"
    end
    self:setLabelText(self.info_label, table.concat(lines, "\n"))

    local parts = {}
    for index, name in ipairs(config.hotbar) do
        local text = tostring(index) .. " " .. string.upper(name)
        if index == selected_slot then
            text = "+" .. text .. "+"
        end
        parts[#parts + 1] = text
    end
    self:setLabelText(self.hotbar_label, table.concat(parts, " "))
end

function Hud:onUpdate(dt)
    local input = getInputManager()
    if input and input:wasActionPressed(config.input_map .. "/Help") then
        self.help_visible = not self.help_visible
        self.refresh_timer = 0.0
    end
    if not self.ready then return end

    if self.window and self.window:isValid() then
        pcall(function()
            local width = self.window:getWidth()
            local height = self.window:getHeight()
            if width > 0 and height > 0 then
                self:syncSize(width, height)
            end
        end)
    end

    self.refresh_timer = self.refresh_timer - math.max(0.0, dt)
    if self.refresh_timer > 0.0 then return end
    self.refresh_timer = config.hud_refresh_seconds

    local world = state.world
    local player_controller = state.player
    local player = player_controller and player_controller.player or nil
    local mode = player and player.mode or "walk"
    local feet = player and player.feet or { 0.0, 0.0, 0.0 }
    local time_name = state.time_name or "DAY"
    local target_block = state.target_block_name
    local selected_slot = state.selected_slot or 1
    local seed = world and world.seed or 0

    self:refreshHud(seed, mode, time_name, feet, target_block, self.help_visible, selected_slot)
end

function Hud:onFinalize()
    if self.root ~= nil then
        pcall(function()
            if dodoe.UIDocument then dodoe.UIDocument.clearAll() end
        end)
    end
    self.ready = false
    self.root = nil
    self.info_label = nil
    self.hotbar_label = nil
end

return Hud
