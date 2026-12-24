local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")
local state = require("VoxelWorld.state")

local TimeOfDay = dodoe.ScriptBehaviour:extend()

local PRESETS = config.day_presets

local function copyArray(source)
    local result = {}
    for index = 1, #source do
        result[index] = source[index]
    end
    return result
end

local function stateFromPreset(preset)
    return {
        sun_rotation = copyArray(preset.sun_rotation),
        sun_color = copyArray(preset.sun_color),
        sun_intensity = preset.sun_intensity,
        background = copyArray(preset.background),
    }
end

local function getInputManager()
    local ok, manager = pcall(dodoe.getInputManager)
    if not ok or manager == nil or not manager:isValid() then return nil end
    return manager
end

function TimeOfDay:findCameraComponent()
    local world = dodoe.getWorld()
    if not world or not world:isValid() then return nil end
    local scene = world:getActiveScene()
    if not scene or not scene:isValid() then return nil end

    local camera_entity = scene:findEntityByTag("PrimaryCamera")
    if not camera_entity or not camera_entity:isValid() then
        camera_entity = scene:findEntityByName("Primary Camera")
    end
    if not camera_entity or not camera_entity:isValid() then
        local entities = scene:getEntities()
        if entities then
            for _, candidate in ipairs(entities) do
                if candidate:getComponent(dodoe.components.CameraComponent) then
                    camera_entity = candidate
                    break
                end
            end
        end
    end
    if not camera_entity or not camera_entity:isValid() then return nil end
    return camera_entity:getComponent(dodoe.components.CameraComponent)
end

function TimeOfDay:onStart()
    local game_object = self.gameObject
    if not game_object or not game_object:isValid() then
        error("TimeOfDay entity is invalid")
    end
    local components = dodoe.components
    self.sun_transform = game_object:getComponent(components.TransformComponent)
    self.sun_light = game_object:getComponent(components.DirectionalLightComponent)
    if not self.sun_transform or not self.sun_light then
        error("TimeOfDay needs TransformComponent and DirectionalLightComponent on its entity")
    end
    self.camera_component = self:findCameraComponent()
    self.time_index = 1
    self.current_state = nil
    self.from_state = nil
    self.to_preset = nil
    self.blend = 1.0
    self:applyPreset(1, true)
    state.time_name = self:currentName()
end

function TimeOfDay:currentName()
    local index = ((self.time_index - 1) % #PRESETS) + 1
    return PRESETS[index].name
end

function TimeOfDay:snapshot()
    return {
        sun_rotation = copyArray(self.current_state.sun_rotation),
        sun_color = copyArray(self.current_state.sun_color),
        sun_intensity = self.current_state.sun_intensity,
        background = copyArray(self.current_state.background),
    }
end

function TimeOfDay:applyState(preset_state)
    local rotation = preset_state.sun_rotation
    local color = preset_state.sun_color
    local background = preset_state.background
    if self.sun_transform then
        self.sun_transform.rotation = Vector3.new(rotation[1], rotation[2], rotation[3])
    end
    if self.sun_light then
        self.sun_light.color = Color.new(color[1], color[2], color[3], color[4])
        self.sun_light.intensity = preset_state.sun_intensity
    end
    if self.camera_component then
        self.camera_component.background = Color.new(background[1], background[2], background[3], background[4])
    end
end

function TimeOfDay:applyPreset(index, instant)
    local normalized = ((index - 1) % #PRESETS) + 1
    local preset = PRESETS[normalized]
    local preset_state = stateFromPreset(preset)
    self.time_index = normalized
    if instant or self.current_state == nil then
        self.current_state = preset_state
        self.from_state = nil
        self.to_preset = nil
        self.blend = 1.0
        self:applyState(preset_state)
    else
        self.from_state = self:snapshot()
        self.to_preset = preset_state
        self.blend = 0.0
    end
end

function TimeOfDay:cycle()
    local next_index = (self.time_index % #PRESETS) + 1
    self:applyPreset(next_index, false)
    local name = PRESETS[next_index].name
    state.time_name = name
    return name
end

function TimeOfDay:update(dt)
    if self.to_preset == nil then return end
    self.blend = math.min(1.0, self.blend + dt / config.time_transition_seconds)
    local start_state = self.from_state
    local finish_state = self.to_preset
    local t = self.blend
    local mixed_state = {
        sun_rotation = {
            voxel.lerp(start_state.sun_rotation[1], finish_state.sun_rotation[1], t),
            voxel.lerp(start_state.sun_rotation[2], finish_state.sun_rotation[2], t),
            voxel.lerp(start_state.sun_rotation[3], finish_state.sun_rotation[3], t),
        },
        sun_color = {
            voxel.lerp(start_state.sun_color[1], finish_state.sun_color[1], t),
            voxel.lerp(start_state.sun_color[2], finish_state.sun_color[2], t),
            voxel.lerp(start_state.sun_color[3], finish_state.sun_color[3], t),
            voxel.lerp(start_state.sun_color[4], finish_state.sun_color[4], t),
        },
        sun_intensity = voxel.lerp(start_state.sun_intensity, finish_state.sun_intensity, t),
        background = {
            voxel.lerp(start_state.background[1], finish_state.background[1], t),
            voxel.lerp(start_state.background[2], finish_state.background[2], t),
            voxel.lerp(start_state.background[3], finish_state.background[3], t),
            voxel.lerp(start_state.background[4], finish_state.background[4], t),
        },
    }
    self.current_state = mixed_state
    self:applyState(mixed_state)
    if self.blend >= 1.0 then
        self.to_preset = nil
        self.from_state = nil
    end
end

function TimeOfDay:onUpdate(dt)
    dt = voxel.clamp(dt, 0.0, 0.1)
    local input = getInputManager()
    if input and input:wasActionPressed(config.input_map .. "/CycleTime") then
        local name = self:cycle()
        dodoe.logInfo("[VoxelWorld] time=" .. tostring(name))
    end
    self:update(dt)
end

function TimeOfDay:onFinalize()
    if state.time_name == self:currentName() then
        state.time_name = "DAY"
    end
end

return TimeOfDay
