local config = require("VoxelWorld.config")
local voxel = require("VoxelWorld.voxel")
local state = require("VoxelWorld.state")
local VoxelPhysics = require("VoxelWorld.VoxelPhysics")

local W = config.world_width
local H = config.world_height
local D = config.world_depth
local WATER_LEVEL = config.water_level

local function key(x, y, z)
    return voxel.key(x, y, z)
end

local function round(value)
    if value >= 0.0 then
        return math.floor(value + 0.5)
    end
    return math.ceil(value - 0.5)
end

-- ---------------------------------------------------------------------------
-- Deterministic PRNG
-- ---------------------------------------------------------------------------
local Rng = {}
Rng.__index = Rng

function Rng.new(seed)
    local state_value = (math.floor(seed) ~ 0x9E3779B9) & 0xFFFFFFFF
    if state_value == 0 then state_value = 0x1234567 end
    return setmetatable({ state = state_value }, Rng)
end

function Rng:next()
    local x = self.state
    x = x ~ ((x << 13) & 0xFFFFFFFF)
    x = x ~ (x >> 17)
    x = x ~ ((x << 5) & 0xFFFFFFFF)
    x = x & 0xFFFFFFFF
    self.state = x
    return x
end

function Rng:random()
    return self:next() / 4294967296.0
end

function Rng:int(minimum, maximum)
    if maximum < minimum then return minimum end
    return minimum + math.floor(self:random() * (maximum - minimum + 1))
end

function Rng:choice(list)
    return list[self:int(1, #list)]
end

function Rng:shuffle(list)
    for index = #list, 2, -1 do
        local other = self:int(1, index)
        list[index], list[other] = list[other], list[index]
    end
end

-- ---------------------------------------------------------------------------
-- Noise helpers
-- ---------------------------------------------------------------------------
local function hashValue(seed, x, z)
    local value = (math.floor(seed) + math.floor(x) * 374761393 + math.floor(z) * 668265263) & 0xFFFFFFFF
    value = ((value ~ (value >> 13)) * 1274126177) & 0xFFFFFFFF
    value = (value ~ (value >> 16)) & 0xFFFFFFFF
    return (value / 4294967295.0) * 2.0 - 1.0
end

local function smooth(value)
    return value * value * (3.0 - 2.0 * value)
end

local function valueNoise(seed, x, z, scale)
    local grid_x = math.floor(x / scale)
    local grid_z = math.floor(z / scale)
    local blend_x = smooth((x / scale) - grid_x)
    local blend_z = smooth((z / scale) - grid_z)
    local lower = hashValue(seed, grid_x, grid_z) * (1.0 - blend_x)
        + hashValue(seed, grid_x + 1, grid_z) * blend_x
    local upper = hashValue(seed, grid_x, grid_z + 1) * (1.0 - blend_x)
        + hashValue(seed, grid_x + 1, grid_z + 1) * blend_x
    return lower * (1.0 - blend_z) + upper * blend_z
end

local function terrainHeight(seed, x, z)
    local noise = 3.6 * valueNoise(seed, x, z, 22)
        + 2.4 * valueNoise(seed ~ 0x51ED270B, x, z, 11)
        + 1.2 * valueNoise(seed ~ 0x2C1B3C6D, x, z, 5)
    local height = 8.5 + noise
    local peak = valueNoise(seed ~ 0x9E3779B9, x, z, 30)
    if peak > 0.25 then
        height = height + (peak - 0.25) * 9.0
    end
    return math.max(3, math.min(22, round(height)))
end

-- ---------------------------------------------------------------------------
-- Terrain shaping
-- ---------------------------------------------------------------------------
local function shapeHeights(seed, rng)
    local heights = {}
    for x = 0, W - 1 do
        local column = {}
        heights[x] = column
        for z = 0, D - 1 do
            column[z] = terrainHeight(seed, x, z)
        end
    end

    local river_line = {}
    local center_z = rng:int(8, D - 9)
    for x = 0, W - 1 do
        if x > 0 and x % 5 == 0 then
            center_z = math.max(7, math.min(D - 8, center_z + rng:choice({ -1, 0, 0, 1 })))
        end
        river_line[x] = center_z
        for z = center_z - 1, center_z + 1 do
            if z >= 0 and z < D then
                local current = heights[x][z]
                if current > WATER_LEVEL - 1 then
                    heights[x][z] = WATER_LEVEL - 1
                elseif current > 1 then
                    heights[x][z] = current - 1
                end
            end
        end
        for _, z in ipairs({ center_z - 2, center_z + 2 }) do
            if z >= 0 and z < D and heights[x][z] > WATER_LEVEL + 1 then
                heights[x][z] = WATER_LEVEL + 1
            end
        end
        for _, z in ipairs({ center_z - 3, center_z + 3 }) do
            if z >= 0 and z < D and heights[x][z] > WATER_LEVEL + 2 then
                heights[x][z] = WATER_LEVEL + 2
            end
        end
    end
    return heights, river_line
end

local function fillColumns(heights)
    local blocks = {}
    for x = 0, W - 1 do
        local column = heights[x]
        for z = 0, D - 1 do
            local height = column[z]
            local shallow = height <= WATER_LEVEL + 1
            for y = 0, height do
                local block
                if y == 0 then
                    block = "stone"
                elseif y == height then
                    if shallow then
                        block = "sand"
                    elseif height >= 19 then
                        block = "stone"
                    else
                        block = "grass"
                    end
                elseif y >= height - 3 then
                    block = shallow and "sand" or "dirt"
                else
                    block = "stone"
                end
                blocks[key(x, y, z)] = block
            end
            if height < WATER_LEVEL then
                for y = height + 1, WATER_LEVEL do
                    blocks[key(x, y, z)] = "water"
                end
            end
        end
    end
    return blocks
end

local function carveCaves(seed, blocks, heights)
    local rng = Rng.new((seed ~ 0xBB67AE85) & 0xFFFFFFFF)
    local candidates = {}
    for x = 5, W - 6 do
        for z = 5, D - 6 do
            if heights[x][z] >= WATER_LEVEL + 6 then
                candidates[#candidates + 1] = { x = x, z = z }
            end
        end
    end
    rng:shuffle(candidates)

    for index = 1, math.min(6, #candidates) do
        local chamber_x = candidates[index].x
        local chamber_z = candidates[index].z
        local center_y = rng:int(3, 7)
        local radius_x = rng:int(2, 4)
        local radius_z = rng:int(2, 4)
        local radius_y = rng:int(2, 3)
        for x = chamber_x - radius_x, chamber_x + radius_x do
            if x >= 1 and x < W - 1 then
                for z = chamber_z - radius_z, chamber_z + radius_z do
                    if z >= 1 and z < D - 1 then
                        local limit = heights[x][z] - 3
                        local y_start = math.max(2, center_y - radius_y)
                        local y_end = math.min(H - 1, center_y + radius_y)
                        for y = y_start, y_end do
                            if y <= limit and y < H then
                                local dx = (x - chamber_x) / radius_x
                                local dz = (z - chamber_z) / radius_z
                                local dy = (y - center_y) / radius_y
                                if dx * dx + dz * dz + dy * dy < 1.0 then
                                    blocks[key(x, y, z)] = nil
                                end
                            end
                        end
                    end
                end
            end
        end
        if chamber_x > 10 then
            local length = rng:int(8, 16)
            for step = 1, length - 1 do
                local x = chamber_x - step
                if x < 2 then break end
                local z = round(chamber_z + math.sin(step * 0.35 + chamber_x) * 2.0)
                if z >= 2 and z < D - 2 then
                    local y = center_y + round(math.sin(step * 0.5) * 1.0)
                    local limit = heights[x][z] - 3
                    for _, dy in ipairs({ -1, 0, 1 }) do
                        local yy = y + dy
                        if yy >= 2 and yy <= limit and yy < H then
                            blocks[key(x, yy, z)] = nil
                        end
                    end
                end
            end
        end
    end
end

-- ---------------------------------------------------------------------------
-- Structures
-- ---------------------------------------------------------------------------
local function chooseHouseSite(heights, river_line)
    local preferred_x = math.floor(W / 2) - 6
    local preferred_z = 12
    local best = nil
    for x = 9, W - 10 do
        for z = 9, D - 10 do
            if math.abs(z - river_line[x]) >= 12 then
                local height = heights[x][z]
                if height >= WATER_LEVEL + 3 and height <= 16 then
                    local dry = true
                    for dx = -4, 4 do
                        for dz = -4, 4 do
                            local nearby = heights[x + dx][z + dz]
                            if nearby <= WATER_LEVEL or math.abs(nearby - height) > 5 then
                                dry = false
                                break
                            end
                        end
                        if not dry then break end
                    end
                    if dry then
                        local roughness = 0
                        for _, neighbor in ipairs(config.neighbors_8) do
                            roughness = roughness + math.abs(height - heights[x + neighbor[1]][z + neighbor[2]])
                        end
                        local score = roughness * 2.0
                            + math.abs(x - preferred_x) * 0.8
                            + math.abs(z - preferred_z) * 1.2
                            + math.abs(height - 10) * 0.5
                        if best == nil or score < best.score then
                            best = { score = score, x = x, z = z }
                        end
                    end
                end
            end
        end
    end
    if best ~= nil then
        return { x = best.x, z = best.z }
    end
    return { x = math.floor(W / 2), z = math.floor(D / 2) }
end

local function levelArea(blocks, heights, center_x, center_z, ground_y, radius)
    radius = radius or 4
    for x = center_x - radius, center_x + radius do
        for z = center_z - radius, center_z + radius do
            local old_height = heights[x][z]
            local clear_end = math.max(old_height, ground_y) + 1
            for y = ground_y + 1, clear_end do
                blocks[key(x, y, z)] = nil
            end
            for y = 0, ground_y - 1 do
                local block_key = key(x, y, z)
                local current = blocks[block_key]
                if current == nil or current == "water" then
                    blocks[block_key] = y < ground_y - 2 and "stone" or "dirt"
                end
            end
            blocks[key(x, ground_y, z)] = "grass"
            heights[x][z] = ground_y
        end
    end
end

local function buildHouse(blocks, heights, house_site)
    local center_x = house_site.x
    local center_z = house_site.z
    local ground_y = 0
    for x = center_x - 4, center_x + 4 do
        for z = center_z - 4, center_z + 4 do
            if heights[x][z] > ground_y then
                ground_y = heights[x][z]
            end
        end
    end
    levelArea(blocks, heights, center_x, center_z, ground_y)
    local floor_y = ground_y + 1

    for y = floor_y, floor_y + 4 do
        for x = center_x - 3, center_x + 3 do
            for z = center_z - 3, center_z + 3 do
                blocks[key(x, y, z)] = nil
            end
        end
    end

    for x = center_x - 3, center_x + 3 do
        for z = center_z - 3, center_z + 3 do
            blocks[key(x, floor_y, z)] = "plank"
        end
    end

    for y = floor_y + 1, floor_y + 4 do
        for x = center_x - 3, center_x + 3 do
            for z = center_z - 3, center_z + 3 do
                local on_x_wall = x == center_x - 3 or x == center_x + 3
                local on_z_wall = z == center_z - 3 or z == center_z + 3
                if on_x_wall or on_z_wall then
                    local skip = false
                    if on_x_wall and on_z_wall then
                        blocks[key(x, y, z)] = "wood"
                        skip = true
                    end
                    if not skip and x == center_x and z == center_z - 3 and y <= floor_y + 2 then
                        skip = true
                    end
                    if not skip and y == floor_y + 3 then
                        if z == center_z - 3 and (x == center_x - 1 or x == center_x + 1) then
                            skip = true
                        elseif z == center_z + 3 and x == center_x then
                            skip = true
                        elseif x == center_x - 3 and z == center_z then
                            skip = true
                        elseif x == center_x + 3 and z == center_z then
                            skip = true
                        end
                    end
                    if not skip then
                        blocks[key(x, y, z)] = "plank"
                    end
                end
            end
        end
    end

    local roof_base = floor_y + 5
    for x = center_x - 4, center_x + 4 do
        for z = center_z - 4, center_z + 4 do
            blocks[key(x, roof_base, z)] = "wood"
        end
    end
    for layer = 1, 3 do
        local reach = 4 - layer
        for x = center_x - reach, center_x + reach do
            for z = center_z - reach, center_z + reach do
                blocks[key(x, roof_base + layer, z)] = "wood"
            end
        end
    end
    blocks[key(center_x, roof_base + 4, center_z)] = "wood"

    blocks[key(center_x, floor_y, center_z - 4)] = "plank"
    for z = center_z - 9, center_z - 5 do
        if z >= 1 and z < D - 1 then
            local top = heights[center_x][z]
            local block_key = key(center_x, top, z)
            local block = blocks[block_key]
            if block == "grass" or block == "dirt" or block == "sand" then
                blocks[block_key] = "stone"
            end
        end
    end
    return ground_y, floor_y
end

local function buildBridge(blocks, heights, river_line, bridge_x)
    if bridge_x < 2 or bridge_x > W - 3 then return nil end
    local river_z = river_line[bridge_x]
    local start_z = river_z - 4
    local end_z = river_z + 4
    if start_z - 2 < 1 or end_z + 2 > D - 2 then return nil end
    local approach_z_a = math.max(0, river_z - 3)
    local approach_z_b = math.min(D - 1, river_z + 3)
    local bank_a = heights[bridge_x][approach_z_a]
    local bank_b = heights[bridge_x][approach_z_b]
    local deck_y = math.max(WATER_LEVEL + 1, math.min(bank_a, bank_b))
    if deck_y > WATER_LEVEL + 7 then return nil end

    for z = start_z, end_z do
        for x = bridge_x - 1, bridge_x + 1 do
            blocks[key(x, deck_y, z)] = "plank"
        end
    end

    for _, z in ipairs({ start_z - 2, start_z - 1, end_z + 1, end_z + 2 }) do
        blocks[key(bridge_x, deck_y, z)] = "plank"
        blocks[key(bridge_x, deck_y + 1, z)] = nil
        blocks[key(bridge_x, deck_y + 2, z)] = nil
    end

    for z = start_z, end_z do
        blocks[key(bridge_x, deck_y + 1, z)] = nil
        blocks[key(bridge_x, deck_y + 2, z)] = nil
    end

    for _, z in ipairs({ river_z - 2, river_z + 2 }) do
        for y = 1, deck_y - 1 do
            local block_key = key(bridge_x, y, z)
            local current = blocks[block_key]
            if current == nil or current == "water" then
                blocks[block_key] = "wood"
            end
        end
    end

    for z = start_z, end_z do
        for _, x in ipairs({ bridge_x - 1, bridge_x + 1 }) do
            local block_key = key(x, deck_y + 1, z)
            local current = blocks[block_key]
            if current == nil or current == "water" or current == "leaves" then
                blocks[block_key] = "wood"
            end
        end
    end
    return { x = bridge_x, z = river_z, y = deck_y }
end

local function buildTrees(seed, blocks, heights, river_line, house_site, bridge)
    local rng = Rng.new((seed ~ 0x3C6EF372) & 0xFFFFFFFF)
    local house_x = house_site.x
    local house_z = house_site.z
    local trees = {}
    for _ = 1, 500 do
        if #trees >= 38 then break end
        local x = rng:int(3, W - 4)
        local z = rng:int(3, D - 4)
        local skip = false
        if math.abs(z - river_line[x]) < 5 then skip = true end
        if not skip and bridge ~= nil
            and math.abs(x - bridge.x) <= 2 and math.abs(z - bridge.z) <= 8 then
            skip = true
        end
        if not skip and math.abs(x - house_x) <= 6 and math.abs(z - house_z) <= 6 then
            skip = true
        end
        if not skip and math.abs(x - house_x) <= 2
            and z >= house_z - 11 and z <= house_z + 6 then
            skip = true
        end
        if not skip then
            for _, tree in ipairs(trees) do
                local dx = x - tree.x
                local dz = z - tree.z
                if dx * dx + dz * dz < 16 then
                    skip = true
                    break
                end
            end
        end
        if not skip then
            local ground_y = heights[x][z]
            if ground_y <= WATER_LEVEL + 1 or ground_y >= 18 then
                skip = true
            elseif blocks[key(x, ground_y, z)] ~= "grass" then
                skip = true
            end
        end
        if not skip then
            for _, offset in ipairs({ { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) do
                if math.abs(heights[x + offset[1]][z + offset[2]] - heights[x][z]) > 2 then
                    skip = true
                    break
                end
            end
        end
        if not skip then
            local ground_y = heights[x][z]
            for dy = 0, 7 do
                if blocks[key(x, ground_y + 1 + dy, z)] ~= nil then
                    skip = true
                    break
                end
            end
        end
        if not skip and rng:random() > 0.65 then
            skip = true
        end
        if not skip then
            trees[#trees + 1] = { x = x, z = z }
            local ground_y = heights[x][z]
            local trunk_height = rng:int(4, 6)
            for y = 1, trunk_height do
                blocks[key(x, ground_y + y, z)] = "wood"
            end
            local crown_y = ground_y + trunk_height
            local radius = rng:choice({ 2, 2, 3 })
            for dx = -radius, radius do
                for dz = -radius, radius do
                    for dy = -1, 1 do
                        if math.abs(dx) + math.abs(dz) + math.abs(dy) <= radius + 1 then
                            local px = x + dx
                            local py = crown_y + dy
                            local pz = z + dz
                            if voxel.inBounds(px, py, pz) then
                                local block_key = key(px, py, pz)
                                if blocks[block_key] == nil then
                                    blocks[block_key] = "leaves"
                                end
                            end
                        end
                    end
                end
            end
            local top_x, top_y, top_z = x, crown_y + 2, z
            if voxel.inBounds(top_x, top_y, top_z) then
                blocks[key(top_x, top_y, top_z)] = "leaves"
            end
        end
    end
end

local function buildWorldBlocks(seed)
    seed = math.floor(seed)
    local rng = Rng.new(seed)
    local heights, river_line = shapeHeights(seed, rng)
    local blocks = fillColumns(heights)
    carveCaves(seed, blocks, heights)
    local house_site = chooseHouseSite(heights, river_line)
    buildHouse(blocks, heights, house_site)
    local bridge_x = voxel.clamp(house_site.x, 3, W - 4)
    local bridge = buildBridge(blocks, heights, river_line, bridge_x)
    buildTrees(seed, blocks, heights, river_line, house_site, bridge)
    return blocks, heights, river_line, house_site, bridge
end

-- ---------------------------------------------------------------------------
-- Voxel renderer
-- ---------------------------------------------------------------------------
local VoxelRenderer = {}
VoxelRenderer.__index = VoxelRenderer

local function tagGenerated(entity)
    local tag = entity:getComponent(dodoe.components.TagComponent)
    if tag then
        tag.tag = config.generated_tag
    end
end

local function makeBlockInstance(x, y, z)
    local wx, wy, wz = voxel.cellToWorld(x, y, z)
    return {
        position = Vector3.new(wx, wy, wz),
        rotation = Vector3.new(0.0, 0.0, 0.0),
        scale = Vector3.new(1.0, 1.0, 1.0),
    }
end

function VoxelRenderer.new()
    return setmetatable({
        scene = nil,
        mesh = nil,
        renderers = {},
        selection_renderer = nil,
        selection_key = nil,
        exposed = {},
        instances_by_pos = {},
        rendered = {},
    }, VoxelRenderer)
end

function VoxelRenderer:setup(scene, mesh)
    self.scene = scene
    self.mesh = mesh
    self:destroyExisting()

    self.renderers = {}
    for _, name in ipairs(config.blocks) do
        local entity = scene:createEntity("Voxel_" .. name)
        if not entity then
            error("failed to create entity for block '" .. name .. "'")
        end
        local renderer = entity:addComponent(dodoe.components.InstancedMeshRendererComponent)
        if not renderer then
            error("failed to add InstancedMeshRendererComponent for '" .. name .. "'")
        end
        renderer.mesh = mesh
        renderer.section_index = config.block_index[name]
        renderer.visible = true
        renderer.cast_shadow = name ~= "water"
        renderer.instances = {}
        tagGenerated(entity)
        self.renderers[name] = renderer
    end

    local selection_entity = scene:createEntity("Voxel_Selection")
    if not selection_entity then
        error("failed to create selection entity")
    end
    local selection = selection_entity:addComponent(dodoe.components.InstancedMeshRendererComponent)
    if not selection then
        error("failed to add selection renderer")
    end
    selection.mesh = mesh
    selection.section_index = config.block_index["sand"]
    selection.visible = false
    selection.cast_shadow = false
    selection.instances = {}
    tagGenerated(selection_entity)
    self.selection_renderer = selection
    self.selection_key = nil
end

function VoxelRenderer:destroyExisting()
    if self.scene == nil then return end
    local entities = self.scene:getEntities()
    if not entities then return end
    local components = dodoe.components
    for _, entity in ipairs(entities) do
        if entity:isValid() then
            local tag = entity:getComponent(components.TagComponent)
            if tag and tag.tag == config.generated_tag then
                entity:destroy()
            end
        end
    end
end

function VoxelRenderer:rebuild(blocks)
    self.exposed = {}
    for _, name in ipairs(config.blocks) do
        self.exposed[name] = {}
    end
    self.instances_by_pos = {}
    self.rendered = {}

    for block_key, block in pairs(blocks) do
        local x, y, z = voxel.unkey(block_key)
        if voxel.isExposed(blocks, x, y, z) then
            self.rendered[block_key] = block
            if self.exposed[block] then
                self.exposed[block][block_key] = true
            end
            self.instances_by_pos[block_key] = makeBlockInstance(x, y, z)
        end
    end

    for _, name in ipairs(config.blocks) do
        local renderer = self.renderers[name]
        if renderer then
            local instances = {}
            local exposed = self.exposed[name] or {}
            for block_key in pairs(exposed) do
                local instance = self.instances_by_pos[block_key]
                if instance then
                    instances[#instances + 1] = instance
                end
            end
            renderer.instances = instances
        end
    end
    self:clearSelection()
end

function VoxelRenderer:setBlock(blocks, x, y, z, block)
    if not voxel.inBounds(x, y, z) then return false end
    local position_key = voxel.key(x, y, z)
    local old = blocks[position_key]
    if old == block then return false end
    if block == nil then
        blocks[position_key] = nil
    else
        blocks[position_key] = block
    end
    if self.instances_by_pos[position_key] == nil then
        self.instances_by_pos[position_key] = makeBlockInstance(x, y, z)
    end

    local dirty_types = {}
    local affected = {
        { x = x, y = y, z = z },
    }
    for _, neighbor in ipairs(config.neighbors) do
        local nx = x + neighbor[1]
        local ny = y + neighbor[2]
        local nz = z + neighbor[3]
        if voxel.inBounds(nx, ny, nz) then
            affected[#affected + 1] = { x = nx, y = ny, z = nz }
        end
    end
    self:refreshExposure(blocks, affected, dirty_types)

    for name in pairs(dirty_types) do
        local renderer = self.renderers[name]
        if renderer then
            local instances = {}
            local exposed = self.exposed[name] or {}
            for block_key in pairs(exposed) do
                local instance = self.instances_by_pos[block_key]
                if instance then
                    instances[#instances + 1] = instance
                end
            end
            renderer.instances = instances
        end
    end
    return true
end

function VoxelRenderer:refreshExposure(blocks, positions, dirty_types)
    for _, position in ipairs(positions) do
        local x, y, z = position.x, position.y, position.z
        local position_key = voxel.key(x, y, z)
        local block = blocks[position_key]
        local old_type = self.rendered[position_key]
        if block ~= nil and voxel.isExposed(blocks, x, y, z) then
            if old_type ~= block then
                if old_type ~= nil then
                    if self.exposed[old_type] then
                        self.exposed[old_type][position_key] = nil
                    end
                    dirty_types[old_type] = true
                end
                if self.instances_by_pos[position_key] == nil then
                    self.instances_by_pos[position_key] = makeBlockInstance(x, y, z)
                end
                if self.exposed[block] then
                    self.exposed[block][position_key] = true
                end
                self.rendered[position_key] = block
                dirty_types[block] = true
            end
        elseif old_type ~= nil then
            if self.exposed[old_type] then
                self.exposed[old_type][position_key] = nil
            end
            self.rendered[position_key] = nil
            dirty_types[old_type] = true
        end
    end
end

function VoxelRenderer:clearSelection()
    self.selection_key = nil
    local renderer = self.selection_renderer
    if renderer == nil then return end
    renderer.visible = false
    renderer.instances = {}
end

function VoxelRenderer:updateSelection(target)
    local position_key = nil
    if target ~= nil then
        position_key = voxel.key(target.x, target.y, target.z)
    end
    if position_key == self.selection_key then return end
    self.selection_key = position_key
    local renderer = self.selection_renderer
    if renderer == nil then return end
    if target == nil then
        renderer.visible = false
        renderer.instances = {}
        return
    end

    local center_x, center_y, center_z = voxel.cellToWorld(target.x, target.y, target.z)
    local edges = {}
    for _, sy in ipairs({ -0.5, 0.5 }) do
        for _, sz in ipairs({ -0.5, 0.5 }) do
            edges[#edges + 1] = { 0.0, sy, sz, 1.04, 0.06, 0.06 }
        end
    end
    for _, sx in ipairs({ -0.5, 0.5 }) do
        for _, sz in ipairs({ -0.5, 0.5 }) do
            edges[#edges + 1] = { sx, 0.0, sz, 0.06, 1.04, 0.06 }
        end
    end
    for _, sx in ipairs({ -0.5, 0.5 }) do
        for _, sy in ipairs({ -0.5, 0.5 }) do
            edges[#edges + 1] = { sx, sy, 0.0, 0.06, 0.06, 1.04 }
        end
    end

    local color = Color.new(1.7, 1.5, 0.8, 1.0)
    local instances = {}
    for _, edge in ipairs(edges) do
        instances[#instances + 1] = {
            position = Vector3.new(center_x + edge[1], center_y + edge[2], center_z + edge[3]),
            rotation = Vector3.new(0.0, 0.0, 0.0),
            scale = Vector3.new(edge[4], edge[5], edge[6]),
            color_tint = color,
        }
    end
    renderer.instances = instances
    renderer.visible = true
end

function VoxelRenderer:renderedCount()
    local count = 0
    for _ in pairs(self.rendered) do
        count = count + 1
    end
    return count
end

-- ---------------------------------------------------------------------------
-- World generator behaviour
-- ---------------------------------------------------------------------------
local WorldGenerator = dodoe.ScriptBehaviour:extend()

function WorldGenerator:onStart()
    local world = dodoe.getWorld()
    if not world or not world:isValid() then
        error("world is unavailable")
    end
    local scene = world:getActiveScene()
    if not scene or not scene:isValid() then
        error("active scene is unavailable")
    end
    self.scene = scene

    local resources = dodoe.getResourceManager()
    if not resources or not resources:isValid() then
        error("resource manager is unavailable")
    end
    local mesh = resources:loadMesh(config.block_mesh_path)
    if not mesh or not mesh:isValid() then
        error("failed to load voxel mesh '" .. config.block_mesh_path .. "'")
    end
    self.mesh = mesh

    self.renderer = VoxelRenderer.new()
    self.renderer:setup(scene, mesh)

    self.physics = VoxelPhysics.new()
    self.physics:setup(scene)

    self.blocks = {}
    self.heights = {}
    self.river_line = {}
    self.house_site = { x = math.floor(config.world_width / 2), z = math.floor(config.world_depth / 2) }
    self.bridge = nil
    self.seed = config.world_seed
    self.version = 0

    self:generateWorld(self.seed)
    state.world = self
end

function WorldGenerator:generateWorld(seed)
    self.seed = math.floor(seed)
    local blocks, heights, river_line, house_site, bridge = buildWorldBlocks(self.seed)
    self.blocks = blocks
    self.heights = heights
    self.river_line = river_line
    self.house_site = house_site
    self.bridge = bridge
    self.renderer:rebuild(self.blocks)
    self.physics:rebuild(self.blocks)
    self.version = self.version + 1
    local bridge_text = "nil"
    if bridge ~= nil then
        bridge_text = string.format("{%d,%d,%d}", bridge.x, bridge.z, bridge.y)
    end
    dodoe.logInfo(string.format(
        "[VoxelWorld] seed=%d blocks=%d rendered=%d colliders=%d house={%d,%d} bridge=%s",
        self.seed, self:blockCount(), self.renderer:renderedCount(), self.physics:colliderCount(),
        house_site.x, house_site.z, bridge_text
    ))
end

function WorldGenerator:blockCount()
    local count = 0
    for _ in pairs(self.blocks) do
        count = count + 1
    end
    return count
end

function WorldGenerator:regenerateWorld()
    local next_seed = (self.seed * 1664525 + 1013904223 + 971) & 0x7FFFFFFF
    if next_seed <= 0 then
        next_seed = config.world_seed + 1
    end
    self:generateWorld(next_seed)
end

function WorldGenerator:setBlock(x, y, z, block)
    local changed = self.renderer:setBlock(self.blocks, x, y, z, block)
    if changed and self.physics then
        self.physics:updateAround(self.blocks, x, y, z)
    end
    return changed
end

function WorldGenerator:updateSelection(target)
    if self.renderer then
        self.renderer:updateSelection(target)
    end
end

function WorldGenerator:onUpdate(dt)
    local ok, manager = pcall(dodoe.getInputManager)
    if ok and manager and manager:isValid()
        and manager:wasActionPressed(config.input_map .. "/Regenerate") then
        self:regenerateWorld()
    end
end

function WorldGenerator:onFinalize()
    if self.physics then
        self.physics:shutdown()
        self.physics = nil
    end
    if state.world == self then
        state.world = nil
    end
end

return WorldGenerator
