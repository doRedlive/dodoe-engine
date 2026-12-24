local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")
local state = require("VoxelWorld.state")

local W = config.world_width
local H = config.world_height
local D = config.world_depth

local PLAYER_WALK_GRAVITY_SCALE = config.gravity / config.physics_world_gravity
local PLAYER_WATER_GRAVITY_SCALE = config.water_gravity / config.physics_world_gravity

local Player = {}
Player.__index = Player

local function hypot(x, y)
    return math.sqrt(x * x + y * y)
end

function Player.new()
    return setmetatable({
        mode = "walk",
        feet = { 0.0, 20.0, 0.0 },
        yaw = 0.0,
        pitch = -8.0,
        on_ground = false,
        in_water = false,
        spawn_feet = { 0.0, 20.0, 0.0 },
        spawn_yaw = 0.0,
        spawn_pitch = -8.0,
        body_entity = nil,
        transform = nil,
        rigidbody = nil,
        capsule = nil,
        gravity_scale = nil,
        teleport_pending = false,
        reset_velocity_pending = false,
    }, Player)
end

function Player:bindPhysics(body_entity, transform, rigidbody, capsule)
    self.body_entity = body_entity
    self.transform = transform
    self.rigidbody = rigidbody
    self.capsule = capsule
    self.gravity_scale = rigidbody.gravity_scale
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
        feet_y = best.top + 1.0 + 1e-3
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

function Player:applyGravityScale(scale)
    if self.gravity_scale == scale then return end
    self.gravity_scale = scale
    if self.rigidbody then
        self.rigidbody.gravity_scale = scale
    end
end

function Player:syncFromBody()
    if self.teleport_pending then
        return
    end
    if self.rigidbody then
        local position = self.rigidbody:getPosition()
        self.feet[1] = position.x
        self.feet[2] = position.y
        self.feet[3] = position.z
    end
end

function Player:getVelocity()
    if self.rigidbody then
        local velocity = self.rigidbody:getVelocity()
        return velocity.x, velocity.y, velocity.z
    end
    return 0.0, 0.0, 0.0
end

function Player:setVelocity(x, y, z)
    if self.rigidbody then
        self.rigidbody:setVelocity(Vector3.new(x, y, z))
    end
end

function Player:teleport(x, y, z)
    self.feet[1], self.feet[2], self.feet[3] = x, y, z
    self.teleport_pending = true
    if self.transform then
        self.transform.position = Vector3.new(x, y, z)
    end
    if self.rigidbody then
        self.rigidbody:teleport(Vector3.new(x, y, z))
    end
end

function Player:respawn()
    self.yaw = self.spawn_yaw
    self.pitch = self.spawn_pitch
    self.mode = "walk"
    self.on_ground = false
    self.in_water = false
    self:applyGravityScale(PLAYER_WALK_GRAVITY_SCALE)
    self:teleport(self.spawn_feet[1], self.spawn_feet[2], self.spawn_feet[3])
    self:setVelocity(0.0, 0.0, 0.0)
    self.reset_velocity_pending = true
end

function Player:overlapsSolidBox(center_x, center_y, center_z, half_x, half_y, half_z)
    local count = dodoe.Physics3D.overlapBox(
        Vector3.new(center_x, center_y, center_z),
        Vector3.new(half_x, half_y, half_z),
        config.block_query_layer,
        config.block_query_mask
    )
    return count > 0
end

function Player:overlapsBlocks()
    local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
    return self:overlapsSolidBox(
        fx, fy + config.player_height * 0.5, fz,
        config.player_half_width * 0.95,
        config.player_height * 0.5 - 0.05,
        config.player_half_width * 0.95
    )
end

function Player:toggleFly()
    self:syncFromBody()
    if self.mode == "walk" then
        self.mode = "fly"
        self.on_ground = false
        self.in_water = false
        self:applyGravityScale(0.0)
        local velocity_x, _, velocity_z = self:getVelocity()
        self:setVelocity(velocity_x, 0.0, velocity_z)
    else
        self.mode = "walk"
        self:applyGravityScale(PLAYER_WALK_GRAVITY_SCALE)
        self:setVelocity(0.0, 0.0, 0.0)
        self.reset_velocity_pending = true
        local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
        for _ = 1, 12 do
            if not self:overlapsBlocks() then break end
            fy = fy + 0.5
            self:teleport(fx, fy, fz)
        end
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

function Player:isOnGround()
    local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
    return self:overlapsSolidBox(
        fx, fy - config.ground_probe_offset, fz,
        config.player_half_width * 0.75,
        config.ground_probe_half_height,
        config.player_half_width * 0.75
    )
end

function Player:shouldStepUp(wish_x, wish_z)
    local length = hypot(wish_x, wish_z)
    if length <= 1e-4 then return false end
    local direction = Vector3.new(wish_x / length, 0.0, wish_z / length)
    local fx, fy, fz = self.feet[1], self.feet[2], self.feet[3]
    local low_hit = dodoe.Physics3D.raycast(
        Vector3.new(fx, fy + config.step_probe_low, fz),
        direction,
        config.step_probe_distance,
        config.block_query_layer,
        config.block_query_mask
    )
    if low_hit == nil then return false end
    local high_hit = dodoe.Physics3D.raycast(
        Vector3.new(fx, fy + config.step_probe_high, fz),
        direction,
        config.step_probe_distance,
        config.block_query_layer,
        config.block_query_mask
    )
    return high_hit == nil
end

function Player:blockIntersects(px, py, pz)
    local wx, wy, wz = voxel.cellToWorld(px, py, pz)
    local half = config.placement_probe_half_extent
    local count = dodoe.Physics3D.overlapBox(
        Vector3.new(wx, wy, wz),
        Vector3.new(half, half, half),
        config.player_query_layer,
        config.player_query_mask
    )
    return count > 0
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
    self:syncFromBody()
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
    local reset_velocity = self.reset_velocity_pending
    self.reset_velocity_pending = false
    local velocity_x, velocity_y, velocity_z = 0.0, 0.0, 0.0
    if not reset_velocity then
        velocity_x, velocity_y, velocity_z = self:getVelocity()
    end

    if self.mode == "fly" then
        self.in_water = false
        self.on_ground = false
        self:applyGravityScale(0.0)
        local blend = math.min(1.0, 12.0 * dt)
        velocity_x = velocity_x + (wish_x * config.fly_speed - velocity_x) * blend
        velocity_z = velocity_z + (wish_z * config.fly_speed - velocity_z) * blend
        local target_y = 0.0
        if jump_down then target_y = target_y + config.fly_speed end
        if down_down then target_y = target_y - config.fly_speed end
        velocity_y = velocity_y + (target_y - velocity_y) * blend
        self:setVelocity(velocity_x, velocity_y, velocity_z)
    else
        self.in_water = self:isInWater(blocks)
        self.on_ground = self:isOnGround()
        local moving = (math.abs(wish_x) + math.abs(wish_z)) > 0.001
        local speed = (down_down and not self.in_water and moving) and config.sprint_speed or config.walk_speed
        if self.in_water then
            speed = speed * 0.65
        end
        local blend = math.min(1.0, (self.on_ground and 14.0 or 10.0) * dt)
        velocity_x = velocity_x + (wish_x * speed - velocity_x) * blend
        velocity_z = velocity_z + (wish_z * speed - velocity_z) * blend
        if self.in_water then
            self:applyGravityScale(PLAYER_WATER_GRAVITY_SCALE)
            if jump_down then
                velocity_y = config.water_swim_speed
            elseif velocity_y < -3.5 then
                velocity_y = -3.5
            end
        else
            self:applyGravityScale(PLAYER_WALK_GRAVITY_SCALE)
            if jump_down and self.on_ground then
                velocity_y = config.jump_speed
                self.on_ground = false
            elseif moving and self.on_ground and not jump_down and self:shouldStepUp(wish_x, wish_z) then
                velocity_y = config.jump_speed
                self.on_ground = false
            end
            if velocity_y < -45.0 then
                velocity_y = -45.0
            end
        end
        self:setVelocity(velocity_x, velocity_y, velocity_z)
    end

    if self.feet[2] < -20.0 then
        self:respawn()
    end
    self.teleport_pending = false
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

function PlayerController:createPlayerBody()
    local world = dodoe.getWorld()
    local scene = world and world:isValid() and world:getActiveScene() or nil
    if not scene or not scene:isValid() then
        error("active scene is unavailable for player physics body")
    end

    local existing = scene:findEntitiesByTag(config.player_entity_tag)
    if existing then
        for _, entity in ipairs(existing) do
            if entity:isValid() then
                entity:destroy()
            end
        end
    end

    local components = dodoe.components
    local body_entity = scene:createEntity(config.player_entity_name)
    if not body_entity then
        error("failed to create player physics entity")
    end

    local tag = body_entity:getComponent(components.TagComponent)
    if tag then
        tag.tag = config.player_entity_tag
    end

    local transform = body_entity:getComponent(components.TransformComponent)
    if not transform then
        error("player physics entity needs TransformComponent")
    end
    transform.position = Vector3.new(0.0, 20.0, 0.0)

    local rigidbody = body_entity:addComponent(components.RigidbodyComponent)
    if not rigidbody then
        error("failed to add RigidbodyComponent to player")
    end
    rigidbody.type = dodoe.RigidBodyType.Dynamic
    rigidbody.gravity_scale = config.gravity / config.physics_world_gravity
    rigidbody.linear_damping = 0.0
    rigidbody.angular_damping = 0.0
    rigidbody.lock_rotation = true

    local capsule = body_entity:addComponent(components.CapsuleColliderComponent)
    if not capsule then
        error("failed to add CapsuleColliderComponent to player")
    end
    capsule.radius = config.player_half_width
    capsule.half_height = config.player_height * 0.5 - config.player_half_width
    capsule.offset = Vector3.new(0.0, config.player_height * 0.5, 0.0)
    capsule.friction = 0.0
    capsule.restitution = 0.0
    capsule.layer = config.player_layer

    return body_entity, transform, rigidbody, capsule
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
    local body_entity, transform, rigidbody, capsule = self:createPlayerBody()
    self.body_entity = body_entity
    self.player:bindPhysics(body_entity, transform, rigidbody, capsule)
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
    if input and input:wasActionPressed(actionName("Fly")) then
        local mode = self.player:toggleFly()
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
    if self.body_entity and self.body_entity:isValid() then
        self.body_entity:destroy()
    end
    self.body_entity = nil
    if state.player == self then
        state.player = nil
    end
    self.place_request = false
end

return PlayerController
