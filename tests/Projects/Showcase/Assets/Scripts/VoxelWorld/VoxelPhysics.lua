local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")

local VoxelPhysics = {}
VoxelPhysics.__index = VoxelPhysics

-- Voxel colliders are merged per chunk with a greedy box merge so the physics
-- world holds a few hundred static boxes instead of one body per voxel.
local CHUNK_SIZE = 16
local CHUNKS_X = math.ceil(config.world_width / CHUNK_SIZE)
local CHUNKS_Y = math.ceil(config.world_height / CHUNK_SIZE)
local CHUNKS_Z = math.ceil(config.world_depth / CHUNK_SIZE)

local function isColliderExposed(blocks, x, y, z)
    for _, neighbor in ipairs(config.neighbors) do
        local nx = x + neighbor[1]
        local ny = y + neighbor[2]
        local nz = z + neighbor[3]
        if voxel.inBounds(nx, ny, nz) then
            local neighbor_block = blocks[voxel.key(nx, ny, nz)]
            if neighbor_block == nil or neighbor_block == "water" then
                return true
            end
        end
    end
    return false
end

local function chunkCoord(value)
    return math.floor(value / CHUNK_SIZE)
end

local function chunkKey(cx, cy, cz)
    return cx + cy * CHUNKS_X + cz * CHUNKS_X * CHUNKS_Y
end

local function mergeChunkCells(cells, x0, y0, z0, nx, ny, nz)
    local used = {}
    local boxes = {}

    local function index(lx, ly, lz)
        return ((lx * ny + ly) * nz + lz) + 1
    end

    local function available(lx, ly, lz)
        local i = index(lx, ly, lz)
        return cells[i] ~= nil and used[i] == nil
    end

    for lx = 0, nx - 1 do
        for ly = 0, ny - 1 do
            for lz = 0, nz - 1 do
                if available(lx, ly, lz) then
                    -- Grow along +x.
                    local sx = 1
                    while lx + sx < nx and available(lx + sx, ly, lz) do
                        sx = sx + 1
                    end
                    -- Grow along +z while the whole x run is free.
                    local sz = 1
                    while lz + sz < nz do
                        local can_grow = true
                        for dx = 0, sx - 1 do
                            if not available(lx + dx, ly, lz + sz) then
                                can_grow = false
                                break
                            end
                        end
                        if not can_grow then break end
                        sz = sz + 1
                    end
                    -- Grow along +y while the whole x/z slab is free.
                    local sy = 1
                    while ly + sy < ny do
                        local can_grow = true
                        for dx = 0, sx - 1 do
                            for dz = 0, sz - 1 do
                                if not available(lx + dx, ly + sy, lz + dz) then
                                    can_grow = false
                                    break
                                end
                            end
                            if not can_grow then break end
                        end
                        if not can_grow then break end
                        sy = sy + 1
                    end

                    for dx = 0, sx - 1 do
                        for dy = 0, sy - 1 do
                            for dz = 0, sz - 1 do
                                used[index(lx + dx, ly + dy, lz + dz)] = true
                            end
                        end
                    end

                    boxes[#boxes + 1] = {
                        x = x0 + lx,
                        y = y0 + ly,
                        z = z0 + lz,
                        sx = sx,
                        sy = sy,
                        sz = sz,
                    }
                end
            end
        end
    end

    return boxes
end

function VoxelPhysics.new()
    return setmetatable({
        scene = nil,
        chunk_entities = {},
        boundary_entities = {},
        collider_count = 0,
    }, VoxelPhysics)
end

function VoxelPhysics:setup(scene)
    self.scene = scene
    self.boundary_entities = {}
    self:destroyAll()
    self:destroyStale()
    self:createBoundaries()
end

function VoxelPhysics:destroyStale()
    if not self.scene or not self.scene:isValid() then return end
    local components = dodoe.components
    local entities = self.scene:getEntities()
    if not entities then return end
    for _, entity in ipairs(entities) do
        if entity:isValid() then
            local tag = entity:getComponent(components.TagComponent)
            if tag and tag.tag == config.block_collider_tag then
                entity:destroy()
            end
        end
    end
end

function VoxelPhysics:destroyChunk(cx, cy, cz)
    local key = chunkKey(cx, cy, cz)
    local entities = self.chunk_entities[key]
    if entities then
        for _, entity in ipairs(entities) do
            if entity and entity:isValid() then
                entity:destroy()
            end
            self.collider_count = math.max(0, self.collider_count - 1)
        end
        self.chunk_entities[key] = nil
    end
end

function VoxelPhysics:destroyAll()
    for key, entities in pairs(self.chunk_entities) do
        for _, entity in ipairs(entities) do
            if entity and entity:isValid() then
                entity:destroy()
            end
        end
        self.chunk_entities[key] = nil
    end
    self.chunk_entities = {}
    self.collider_count = 0
end

function VoxelPhysics:destroyBoundaries()
    for _, entity in ipairs(self.boundary_entities) do
        if entity and entity:isValid() then
            entity:destroy()
        end
    end
    self.boundary_entities = {}
end

function VoxelPhysics:shutdown()
    self:destroyAll()
    self:destroyBoundaries()
end

function VoxelPhysics:createStaticBox(name, x, y, z, size_x, size_y, size_z)
    local scene = self.scene
    if not scene or not scene:isValid() then return nil end

    local components = dodoe.components
    local entity = scene:createEntity(name)
    if not entity then return nil end

    local tag = entity:getComponent(components.TagComponent)
    if tag then
        tag.tag = config.block_collider_tag
    end

    local transform = entity:getComponent(components.TransformComponent)
    if not transform then
        entity:destroy()
        return nil
    end
    transform.position = Vector3.new(x, y, z)

    local body = entity:addComponent(components.RigidbodyComponent)
    if not body then
        entity:destroy()
        return nil
    end
    body.type = dodoe.RigidBodyType.Static

    local box = entity:addComponent(components.BoxColliderComponent)
    if not box then
        entity:destroy()
        return nil
    end
    box.size = Vector3.new(size_x, size_y, size_z)
    box.layer = config.block_layer

    return entity
end

function VoxelPhysics:createBoundaries()
    local half_width = config.world_width * 0.5
    local half_depth = config.world_depth * 0.5
    local thickness = 1.0
    local wall_height = 120.0
    local wall_center_y = 40.0
    local span_x = config.world_width + 2.0
    local span_z = config.world_depth + 2.0
    local ceiling_bottom = 80.0 + config.player_height
    local specs = {
        { name = "VoxelBoundary_NegX", x = -(half_width + thickness * 0.5), y = wall_center_y, z = 0.0,
          sx = thickness, sy = wall_height, sz = span_z },
        { name = "VoxelBoundary_PosX", x = half_width + thickness * 0.5, y = wall_center_y, z = 0.0,
          sx = thickness, sy = wall_height, sz = span_z },
        { name = "VoxelBoundary_NegZ", x = 0.0, y = wall_center_y, z = -(half_depth + thickness * 0.5),
          sx = span_x, sy = wall_height, sz = thickness },
        { name = "VoxelBoundary_PosZ", x = 0.0, y = wall_center_y, z = half_depth + thickness * 0.5,
          sx = span_x, sy = wall_height, sz = thickness },
        { name = "VoxelBoundary_Top", x = 0.0, y = ceiling_bottom + thickness * 0.5, z = 0.0,
          sx = span_x, sy = thickness, sz = span_z },
    }
    for _, spec in ipairs(specs) do
        local entity = self:createStaticBox(spec.name, spec.x, spec.y, spec.z, spec.sx, spec.sy, spec.sz)
        if entity then
            self.boundary_entities[#self.boundary_entities + 1] = entity
        end
    end
end

function VoxelPhysics:buildChunk(blocks, cx, cy, cz)
    local x0 = cx * CHUNK_SIZE
    local y0 = cy * CHUNK_SIZE
    local z0 = cz * CHUNK_SIZE
    local nx = math.min(CHUNK_SIZE, config.world_width - x0)
    local ny = math.min(CHUNK_SIZE, config.world_height - y0)
    local nz = math.min(CHUNK_SIZE, config.world_depth - z0)
    if nx <= 0 or ny <= 0 or nz <= 0 then return end

    local cells = {}
    local any = false
    for lx = 0, nx - 1 do
        for ly = 0, ny - 1 do
            for lz = 0, nz - 1 do
                local gx = x0 + lx
                local gy = y0 + ly
                local gz = z0 + lz
                local block = blocks[voxel.key(gx, gy, gz)]
                if block ~= nil and config.solid_blocks[block]
                    and isColliderExposed(blocks, gx, gy, gz) then
                    cells[((lx * ny + ly) * nz + lz) + 1] = true
                    any = true
                end
            end
        end
    end
    if not any then return end

    local boxes = mergeChunkCells(cells, x0, y0, z0, nx, ny, nz)
    local half_width = config.world_width * 0.5
    local half_depth = config.world_depth * 0.5
    local entities = {}
    for index, box in ipairs(boxes) do
        local wx = (box.x + box.sx * 0.5) - half_width
        local wy = box.y + box.sy * 0.5
        local wz = (box.z + box.sz * 0.5) - half_depth
        local entity = self:createStaticBox(
            string.format("VoxelCollider_%d_%d_%d_%d", cx, cy, cz, index),
            wx, wy, wz,
            box.sx, box.sy, box.sz
        )
        if entity then
            entities[#entities + 1] = entity
            self.collider_count = self.collider_count + 1
        end
    end
    if #entities > 0 then
        self.chunk_entities[chunkKey(cx, cy, cz)] = entities
    end
end

function VoxelPhysics:updateAround(blocks, x, y, z)
    if not self.scene or not self.scene:isValid() then return end
    local touched = {}
    local function mark(px, py, pz)
        if not voxel.inBounds(px, py, pz) then return end
        local cx = chunkCoord(px)
        local cy = chunkCoord(py)
        local cz = chunkCoord(pz)
        touched[chunkKey(cx, cy, cz)] = { cx, cy, cz }
    end
    mark(x, y, z)
    for _, neighbor in ipairs(config.neighbors) do
        mark(x + neighbor[1], y + neighbor[2], z + neighbor[3])
    end
    for _, c in pairs(touched) do
        self:destroyChunk(c[1], c[2], c[3])
        self:buildChunk(blocks, c[1], c[2], c[3])
    end
end

function VoxelPhysics:rebuild(blocks)
    self:destroyAll()
    if not self.scene or not self.scene:isValid() then return end
    for cz = 0, CHUNKS_Z - 1 do
        for cy = 0, CHUNKS_Y - 1 do
            for cx = 0, CHUNKS_X - 1 do
                self:buildChunk(blocks, cx, cy, cz)
            end
        end
    end
end

function VoxelPhysics:colliderCount()
    return self.collider_count
end

return VoxelPhysics
