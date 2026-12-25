local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")
local state = require("VoxelWorld.state")

local W = config.world_width
local H = config.world_height
local D = config.world_depth

local HALF_WIDTH = config.player_half_width
local PLAYER_HEIGHT = config.player_height
local EPSILON = 1e-4
local MAX_SWEEP_STEP = 0.45

local Player = {}
Player.__index = Player

local function hypot(x, y)
    return math.sqrt(x * x + y * y)
end

function Player.new()
    return setmetatable({
        mode = "walk",
        feet = { 0.0, 20.0, 0.0 },
        velocity = { 0.0, 0.0, 0.0 },
        yaw = 0.0,
        pitch = -8.0,
        on_ground = false,
        in_water = false,
        spawn_feet = { 0.0, 20.0, 0.0 },
        spawn_yaw = 0.0,
        spawn_pitch = -8.0,
    }, Player)
end

function Player:columnTop(blocks, x, z)
    for y = H - 1, 0, -1 do
        if blocks[voxel.key(x, y, z)] ~= nil then
            return y
        end
    end
    return nil
end

function Player:computeSpawn(blocks, house_site)
    local house_x = house_site.x
    local house_z = house_site.z
    local candidates = {}
    for dx = -4, 4 do
        for dz = -10, -5 do
            local x = house_x + dx
            local z = house_z + dz
            if x >= 1 and x < W - 1 and z >= 1 and z < D - 1 then
                local top = self:columnTop(blocks, x, z)
                if top ~= nil then
                    local block = blocks[voxel.key(x, top, z)]
                    if block == "grass" or block == "dirt" or block == "sand"
                        or block == "stone" or block == "plank" then
                        if top + 1 > config.water_level
                            and voxel.getBlock(blocks, x, top + 1, z) == nil
                            and voxel.getBlock(blocks, x, top + 2, z) == nil then
                            local score = math.abs(dx) * 1.5 + math.abs(dz + 7) * 1.0
                            candidates[#candidates + 1] = { score = score, x = x, z = z, top = top }
                        end
                    end
                end
            end
        end
    end
    if #candidates == 0 then
        for radius = 2, 15 do
            for dx = -radius, radius do
                for dz = -radius, radius do
                    if math.abs(dx) == radius or math.abs(dz) == radius then
                        local x = house_x + dx
                        local z = house_z + dz
                        if x >= 1 and x < W - 1 and z >= 1 and z < D - 1 then
                            local top = self:columnTop(blocks, x, z)
                            if top ~= nil and top + 1 > config.water_level then
                                local block = blocks[voxel.key(x, top, z)]
                                if block == "grass" or block == "dirt" or block == "sand"
                                    or block == "stone" or block == "plank" then
                                    if voxel.getBlock(blocks, x, top + 1, z) == nil
                                        and voxel.getBlock(blocks, x, top + 2, z) == nil then
                                        candidates[#candidates + 1] = { score = radius, x = x, z = z, top = top }
                                    end
                                end
                            end
                        end
                    end
                end
            end
            if #candidates > 0 then break end
        end
    end

    local feet_x, feet_y, feet_z
    if #candidates > 0 then
        table.sort(candidates, function(a, b) return a.score < b.score end)
        local best = candidates[1]
        feet_x = best.x - W * 0.5 + 0.5
        feet_y = best.top + 1.0 + EPSILON
        feet_z = best.z - D * 0.5 + 0.5
    else
        feet_x, feet_y, feet_z = 0.5, 20.0, 0.5
    end
    self.spawn_feet = { feet_x, feet_y, feet_z }
    local target_x = house_x - W * 0.5 + 0.5
    local target_z = house_z - D * 0.5 + 0.5
    local dx = target_x - feet_x
    local dz = target_z - feet_z
    self.spawn_yaw = math.deg(math.atan(dx, -dz))
    self.spawn_pitch = -8.0
end

-- Voxel AABB helpers. All collision is resolved directly against the block grid.
function Player:aabbSolid(blocks, feet_x, feet_y, feet_z, half_width, height)
    local min_x = feet_x - half_width
    local max_x = feet_x + half_width
    local min_y = feet_y
    local max_y = feet_y + height
    local min_z = feet_z - half_width
    local max_z = feet_z + half_width
    local x0 = math.floor(min_x + W * 0.5)
    local x1 = math.floor(max_x + W * 0.5 - EPSILON)
    local y0 = math.floor(min_y)
    local y1 = math.floor(max_y - EPSILON)
    local z0 = math.floor(min_z + D * 0.5)
    local z1 = math.floor(max_z + D * 0.5 - EPSILON)
    for y = y0, y1 do
        for x = x0, x1 do
            for z = z0, z1 do
                if voxel.isSolid(blocks, x, y, z) then
                    return true
                end
            end
        end
    end
    return false
end

function Player:resolveAxis(blocks, axis, sign)
    local min_x = self.feet[1] - HALF_WIDTH
    local max_x = self.feet[1] + HALF_WIDTH
    local min_y = self.feet[2]
    local max_y = self.feet[2] + PLAYER_HEIGHT
    local min_z = self.feet[3] - HALF_WIDTH
    local max_z = self.feet[3] + HALF_WIDTH
    local x0 = math.floor(min_x + W * 0.5)
    local x1 = math.floor(max_x + W * 0.5 - EPSILON)
    local y0 = math.floor(min_y)
    local y1 = math.floor(max_y - EPSILON)
    local z0 = math.floor(min_z + D * 0.5)
    local z1 = math.floor(max_z + D * 0.5 - EPSILON)
    local best = nil
    for y = y0, y1 do
        for x = x0, x1 do
            for z = z0, z1 do
                if voxel.isSolid(blocks, x, y, z) then
                    local clamp
                    if axis == 1 then
                        local cell_min = x - W * 0.5
                        if sign > 0 then
                            clamp = cell_min - HALF_WIDTH - EPSILON
                        else
                            clamp = cell_min + 1.0 + HALF_WIDTH + EPSILON
                        end
                    elseif axis == 2 then
                        local cell_min = y
                        if sign > 0 then
                            clamp = cell_min - PLAYER_HEIGHT - EPSILON
                        else
                            clamp = cell_min + 1.0 + EPSILON
                        end
                    else
                        local cell_min = z - D * 0.5
                        if sign > 0 then
                            clamp = cell_min - HALF_WIDTH - EPSILON
                        else
                            clamp = cell_min + 1.0 + HALF_WIDTH + EPSILON
                        end
                    end
                    if best == nil or (sign > 0 and clamp < best) or (sign < 0 and clamp > best) then
                        best = clamp
                    end
                end
            end
        end
    end
    return best
end

-- Moves along one axis in small steps (< block size) so fast movement cannot tunnel.
function Player:moveAxis(blocks, axis, delta)
    if delta == 0.0 then return false end
    local sign = delta > 0.0 and 1 or -1
    local remaining = delta
    while math.abs(remaining) > 1e-9 do
        local step = remaining
        if math.abs(step) > MAX_SWEEP_STEP then
            step = sign * MAX_SWEEP_STEP
        end
        if axis == 1 then
            self.feet[1] = self.feet[1] + step
        elseif axis == 2 then
            self.feet[2] = self.feet[2] + step
        else
            self.feet[3] = self.feet[3] + step
        end
        local clamp = self:resolveAxis(blocks, axis, sign)
        if clamp ~= nil then
            if axis == 1 then
                self.feet[1] = clamp
            elseif axis == 2 then
                self.feet[2] = clamp
            else
                self.feet[3] = clamp
            end
            return true
        end
        remaining = remaining - step
    end
    return false
end

function Player:teleport(x, y, z)
    self.feet[1], self.feet[2], self.feet[3] = x, y, z
    self.velocity[1], self.velocity[2], self.velocity[3] = 0.0, 0.0, 0.0
end

function Player:respawn()
    self.yaw = self.spawn_yaw
    self.pitch = self.spawn_pitch
    self.mode = "walk"
    self.on_ground = false
    self.in_water = false
    self:teleport(self.spawn_feet[1], self.spawn_feet[2], self.spawn_feet[3])
end

function Player:overlapsBlocks(blocks)
    return self:aabbSolid(blocks, self.feet[1], self.feet[2], self.feet[3], HALF_WIDTH, PLAYER_HEIGHT)
end

function Player:toggleFly(blocks)
    if self.mode == "walk" then
        self.mode = "fly"
        self.on_ground = false
        self.in_water = false
        self.velocity[2] = 0.0
    else
        self.mode = "walk"
        self.velocity[1], self.velocity[2], self.velocity[3] = 0.0, 0.0, 0.0
        local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
        for _ = 1, 12 do
            if not self:aabbSolid(blocks, fx, fy, fz, HALF_WIDTH, PLAYER_HEIGHT) then break end
            fy = fy + 0.5
        end
        self:teleport(fx, fy, fz)
    end
    return self.mode
end

function Player:rotateView(dx, dy)
    self.yaw = self.yaw + dx * config.mouse_sensitivity
    self.pitch = voxel.clamp(
        self.pitch - dy * config.mouse_sensitivity,
        -config.pitch_limit,
        config.pitch_limit
    )
    self.yaw = ((self.yaw + 180.0) % 360.0) - 180.0
end

function Player:eyePosition()
    return self.feet[1], self.feet[2] + config.eye_height, self.feet[3]
end

function Player:forwardVector()
    local yaw_rad = math.rad(self.yaw)
    local pitch_rad = math.rad(self.pitch)
    local cos_pitch = math.cos(pitch_rad)
    return math.sin(yaw_rad) * cos_pitch, math.sin(pitch_rad), -math.cos(yaw_rad) * cos_pitch
end

function Player:isOnGround(blocks)
    return self:aabbSolid(blocks, self.feet[1], self.feet[2] - 0.04, self.feet[3], HALF_WIDTH * 0.9, 0.02)
end

function Player:shouldStepUp(blocks, wish_x, wish_z)
    local length = hypot(wish_x, wish_z)
    if length <= 1e-4 then return false end
    local dx = (wish_x / length) * config.step_probe_distance
    local dz = (wish_z / length) * config.step_probe_distance
    if not self:aabbSolid(blocks, self.feet[1] + dx, self.feet[2] + 0.05, self.feet[3] + dz, HALF_WIDTH, PLAYER_HEIGHT) then
        return false
    end
    return not self:aabbSolid(blocks, self.feet[1] + dx, self.feet[2] + 1.0, self.feet[3] + dz, HALF_WIDTH, PLAYER_HEIGHT)
end

function Player:blockIntersects(px, py, pz)
    local cell_min_x = px - W * 0.5
    local cell_min_z = pz - D * 0.5
    local min_x = self.feet[1] - HALF_WIDTH
    local max_x = self.feet[1] + HALF_WIDTH
    local min_y = self.feet[2]
    local max_y = self.feet[2] + PLAYER_HEIGHT
    local min_z = self.feet[3] - HALF_WIDTH
    local max_z = self.feet[3] + HALF_WIDTH
    local margin = 1e-3
    if max_x <= cell_min_x + margin or min_x >= cell_min_x + 1.0 - margin then return false end
    if max_y <= py + margin or min_y >= py + 1.0 - margin then return false end
    if max_z <= cell_min_z + margin or min_z >= cell_min_z + 1.0 - margin then return false end
    return true
end

function Player:blockAtWorld(blocks, wx, wy, wz)
    local bx, by, bz = voxel.worldToCell(wx, wy, wz)
    return voxel.getBlock(blocks, bx, by, bz)
end

function Player:isInWater(blocks)
    local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
    for _, offset in ipairs({ 0.35, 0.9, 1.4 }) do
        if self:blockAtWorld(blocks, fx, fy + offset, fz) == "water" then
            return true
        end
    end
    return false
end

function Player:update(blocks, move_x, move_y, jump_down, down_down, dt)
    local length = hypot(move_x, move_y)
    if length > 1.0 then
        move_x = move_x / length
        move_y = move_y / length
    end

    local yaw_rad = math.rad(self.yaw)
    local forward_x = math.sin(yaw_rad)
    local forward_z = -math.cos(yaw_rad)
    local right_x = math.cos(yaw_rad)
    local right_z = math.sin(yaw_rad)
    local wish_x = forward_x * move_y + right_x * move_x
    local wish_z = forward_z * move_y + right_z * move_x

    local vx, vy, vz = self.velocity[1], self.velocity[2], self.velocity[3]
    local moving = (math.abs(wish_x) + math.abs(wish_z)) > 0.001

    if self.mode == "fly" then
        self.in_water = false
        self.on_ground = false
        local blend = math.min(1.0, 12.0 * dt)
        vx = vx + (wish_x * config.fly_speed - vx) * blend
        vz = vz + (wish_z * config.fly_speed - vz) * blend
        local target_y = 0.0
        if jump_down then target_y = target_y + config.fly_speed end
        if down_down then target_y = target_y - config.fly_speed end
        vy = vy + (target_y - vy) * blend
    else
        self.in_water = self:isInWater(blocks)
        self.on_ground = self:isOnGround(blocks)
        local speed = (down_down and not self.in_water and moving) and config.sprint_speed or config.walk_speed
        if self.in_water then
            speed = speed * 0.65
        end
        local blend = math.min(1.0, (self.on_ground and 14.0 or 10.0) * dt)
        vx = vx + (wish_x * speed - vx) * blend
        vz = vz + (wish_z * speed - vz) * blend

        local gravity = self.in_water and config.water_gravity or config.gravity
        vy = vy - gravity * dt
        if self.in_water then
            if jump_down then
                vy = config.water_swim_speed
            elseif vy < -3.5 then
                vy = -3.5
            end
        else
            if jump_down and self.on_ground then
                vy = config.jump_speed
                self.on_ground = false
            elseif moving and self.on_ground and not jump_down and self:shouldStepUp(blocks, wish_x, wish_z) then
                vy = config.jump_speed
                self.on_ground = false
            end
            if vy < -45.0 then
                vy = -45.0
            end
        end
    end

    if self:moveAxis(blocks, 1, vx * dt) then
        vx = 0.0
    end
    if self:moveAxis(blocks, 3, vz * dt) then
        vz = 0.0
    end
    local collided_y = self:moveAxis(blocks, 2, vy * dt)
    if collided_y then
        if vy < 0.0 then
            self.on_ground = true
        end
        vy = 0.0
    elseif self.mode == "walk" then
        self.on_ground = self:isOnGround(blocks)
    end
    self.velocity[1], self.velocity[2], self.velocity[3] = vx, vy, vz

    if self.feet[2] < -20.0 then
        self:respawn()
    end
end

local PlayerController = dodoe.ScriptBehaviour:extend()

local function getInputManager()
    local ok, manager = pcall(dodoe.getInputManager)
    if not ok or manager == nil or not manager:isValid() then return nil end
    return manager
end

local function actionName(name)
    return config.input_map .. "/" .. name
end

function PlayerController:onStart()
    local game_object = self.gameObject
    if not game_object or not game_object:isValid() then
        error("player entity is invalid")
    end
    local components = dodoe.components
    self.camera_transform = game_object:getComponent(components.TransformComponent)
    self.camera_component = game_object:getComponent(components.CameraComponent)
    if not self.camera_transform or not self.camera_component then
        error("PlayerController needs TransformComponent and CameraComponent on its entity")
    end
    self.camera_component.fov = 70.0
    self.camera_component.near_plane = 0.05
    self.camera_component.far_plane = 300.0

    local window_ok, window = pcall(dodoe.getWindow)
    self.window = (window_ok and window) or nil

    self.player = Player.new()
    self.world_ref = nil
    self.world_version = -1
    self.clock = 0.0
    self.rmb_down = false
    self.rmb_pressed_at = 0.0
    self.rmb_move_accum = 0.0
    self.rmb_dragging = false
    self.place_request = false
    state.player = self
end

function PlayerController:consumePlaceRequest()
    if self.place_request then
        self.place_request = false
        return true
    end
    return false
end

function PlayerController:handleLook(input)
    local pressed = input:wasActionPressed(actionName("Look"))
    local down = input:isActionDown(actionName("Look"))
    local released = input:wasActionReleased(actionName("Look"))
    local delta = input:getMouseDelta()
    local delta_x = delta and delta.x or 0.0
    local delta_y = delta and delta.y or 0.0
    if pressed then
        self.rmb_down = true
        self.rmb_pressed_at = self.clock
        self.rmb_move_accum = 0.0
        self.rmb_dragging = false
    end
    if self.rmb_down and down then
        if not self.rmb_dragging then
            self.rmb_move_accum = self.rmb_move_accum + math.abs(delta_x) + math.abs(delta_y)
            if self.rmb_move_accum >= config.right_drag_threshold then
                self.rmb_dragging = true
            end
        end
        if self.rmb_dragging then
            self.player:rotateView(delta_x, delta_y)
        end
    end
    if self.rmb_down and (released or not down) then
        if not self.rmb_dragging and (self.clock - self.rmb_pressed_at) <= config.right_tap_max_time then
            self.place_request = true
        end
        self.rmb_down = false
        self.rmb_dragging = false
    end
end

function PlayerController:syncCamera()
    if self.window and self.window:isValid() then
        pcall(function()
            local width = self.window:getWidth()
            local height = self.window:getHeight()
            if width > 0 and height > 0 then
                self.camera_component.aspect_ratio = width / height
            end
        end)
    end
    local eye_x, eye_y, eye_z = self.player:eyePosition()
    self.camera_transform.position = Vector3.new(eye_x, eye_y, eye_z)
    self.camera_transform.rotation = Vector3.new(self.player.pitch, self.player.yaw, 0.0)
end

function PlayerController:onUpdate(dt)
    dt = voxel.clamp(dt, 0.0, 0.1)
    if dt <= 0.0 then return end
    self.clock = self.clock + dt

    local world = state.world
    if world and (world ~= self.world_ref or world.version ~= self.world_version) then
        self.world_ref = world
        self.world_version = world.version
        self.player:computeSpawn(world.blocks, world.house_site)
        self.player:respawn()
        self.place_request = false
    end

    local input = getInputManager()
    if input and input:wasActionPressed(actionName("Fly")) and world then
        local mode = self.player:toggleFly(world.blocks)
        dodoe.logInfo("[VoxelWorld] mode=" .. tostring(mode))
    end

    if input then
        self:handleLook(input)
    end

    local move_x, move_y = 0.0, 0.0
    local jump_down, down_down = false, false
    if input then
        local move = input:getActionVector2(actionName("Move"))
        if move then
            move_x, move_y = move.x, move.y
        end
        jump_down = input:isActionDown(actionName("Jump"))
        down_down = input:isActionDown(actionName("Down"))
    end
    if world then
        self.player:update(world.blocks, move_x, move_y, jump_down, down_down, dt)
    end
    self:syncCamera()
end

function PlayerController:onFinalize()
    if state.player == self then
        state.player = nil
    end
    self.place_request = false
end

return PlayerController
