local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")
local state = require("VoxelWorld.state")

local BlockInteraction = dodoe.ScriptBehaviour:extend()

local function getInputManager()
    local ok, manager = pcall(dodoe.getInputManager)
    if not ok or manager == nil or not manager:isValid() then return nil end
    return manager
end

local function actionName(name)
    return config.input_map .. "/" .. name
end

local function raycastBlock(world, eye_x, eye_y, eye_z, dir_x, dir_y, dir_z)
    return voxel.raycast(
        world.blocks,
        eye_x, eye_y, eye_z,
        dir_x, dir_y, dir_z,
        config.reach_distance
    )
end

function BlockInteraction:onStart()
    self.selected_slot = 1
    self.target = nil
    self.target_block = nil
    self.break_timer = 0.0
    state.selected_slot = self.selected_slot
    state.target_block_name = nil
end

function BlockInteraction:handleSelectionInput(input)
    local wheel = input:getMouseWheel()
    local wheel_y = wheel and wheel.y or 0.0
    if math.abs(wheel_y) > 0.0 then
        local steps
        if wheel_y >= 0.0 then
            steps = math.floor(wheel_y + 0.5)
        else
            steps = math.ceil(wheel_y - 0.5)
        end
        if steps ~= 0 then
            local count = #config.hotbar
            self.selected_slot = ((self.selected_slot - 1 - steps) % count) + 1
        end
    end
    for index = 1, #config.hotbar do
        if input:wasActionPressed(actionName("Slot" .. tostring(index))) then
            self.selected_slot = index
        end
    end
    state.selected_slot = self.selected_slot
end

function BlockInteraction:onUpdate(dt)
    dt = voxel.clamp(dt, 0.0, 0.1)
    local world = state.world
    local player_controller = state.player
    if not world or not player_controller or not player_controller.player then
        self.target = nil
        self.target_block = nil
        state.target_block_name = nil
        return
    end

    local input = getInputManager()
    if input then
        self:handleSelectionInput(input)
    end

    local player = player_controller.player
    local eye_x, eye_y, eye_z = player:eyePosition()
    local dir_x, dir_y, dir_z = player:forwardVector()
    local hit = raycastBlock(
        world, eye_x, eye_y, eye_z,
        dir_x, dir_y, dir_z
    )
    if hit ~= nil then
        self.target = hit
        self.target_block = hit.block
    else
        self.target = nil
        self.target_block = nil
    end
    state.target_block_name = self.target_block
    world:updateSelection(self.target)

    local place_requested = player_controller:consumePlaceRequest()
    if input and input:wasActionPressed(actionName("Place")) then
        place_requested = true
    end

    if self.break_timer > 0.0 then
        self.break_timer = self.break_timer - dt
    end
    if input then
        if input:wasActionPressed(actionName("Break")) then
            self:tryBreak(world)
            self.break_timer = config.break_repeat_interval
        elseif input:isActionDown(actionName("Break")) and self.break_timer <= 0.0 then
            self:tryBreak(world)
            self.break_timer = config.break_repeat_interval
        end
    end

    if place_requested then
        self:tryPlace(world, player)
    end
end

function BlockInteraction:tryBreak(world)
    local target = self.target
    if target == nil then return end
    if target.y <= 0 then return end
    world:setBlock(target.x, target.y, target.z, nil)
end

function BlockInteraction:tryPlace(world, player)
    local target = self.target
    if target == nil then return end
    if target.nx == 0 and target.ny == 0 and target.nz == 0 then return end
    local px = target.x + target.nx
    local py = target.y + target.ny
    local pz = target.z + target.nz
    if not voxel.inBounds(px, py, pz) or py <= 0 then return end
    local existing = world.blocks[voxel.key(px, py, pz)]
    if existing ~= nil and not config.non_solid_blocks[existing] then return end
    if player:blockIntersects(px, py, pz) then return end
    world:setBlock(px, py, pz, config.hotbar[self.selected_slot])
end

function BlockInteraction:onFinalize()
    if state.selected_slot == self.selected_slot then
        state.selected_slot = 1
    end
    state.target_block_name = nil
    self.target = nil
    self.target_block = nil
end

return BlockInteraction
