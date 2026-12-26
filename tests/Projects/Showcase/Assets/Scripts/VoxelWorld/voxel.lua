local config = require("VoxelWorld.config")

local W = config.world_width
local H = config.world_height
local D = config.world_depth

local voxel = {}

function voxel.clamp(value, minimum, maximum)
    if value < minimum then return minimum end
    if value > maximum then return maximum end
    return value
end

function voxel.lerp(a, b, amount)
    return a + (b - a) * amount
end

function voxel.key(x, y, z)
    return ((x * D + z) * H + y) + 1
end

function voxel.unkey(key)
    local value = key - 1
    local y = value % H
    local rest = (value - y) / H
    local z = rest % D
    local x = (rest - z) / D
    return math.floor(x), math.floor(y), math.floor(z)
end

function voxel.cellToWorld(x, y, z)
    return x - W * 0.5 + 0.5, y + 0.5, z - D * 0.5 + 0.5
end

function voxel.worldToCell(wx, wy, wz)
    return math.floor(wx + W * 0.5), math.floor(wy), math.floor(wz + D * 0.5)
end

function voxel.inBounds(x, y, z)
    return x >= 0 and x < W and y >= 0 and y < H and z >= 0 and z < D
end

function voxel.getBlock(blocks, x, y, z)
    if not voxel.inBounds(x, y, z) then return nil end
    return blocks[voxel.key(x, y, z)]
end

function voxel.isExposed(blocks, x, y, z)
    for _, neighbor in ipairs(config.neighbors) do
        local block = voxel.getBlock(blocks, x + neighbor[1], y + neighbor[2], z + neighbor[3])
        if block == nil or block == "water" or block == "leaves" then
            return true
        end
    end
    return false
end

-- Solid query used by voxel AABB collision. Out-of-bounds side walls and the
-- world floor are solid so the player cannot leave the voxel volume.
function voxel.isSolid(blocks, x, y, z)
    if y < 0 then return true end
    if x < 0 or x >= W or z < 0 or z >= D then return true end
    if y >= H then return false end
    local block = blocks[voxel.key(x, y, z)]
    return block ~= nil and config.solid_blocks[block] == true
end

-- Amanatides-Woo voxel DDA. Returns the first solid block hit along the ray:
-- { x, y, z, nx, ny, nz, block } or nil.
function voxel.raycast(blocks, ox, oy, oz, dx, dy, dz, max_distance)
    local length = math.sqrt(dx * dx + dy * dy + dz * dz)
    if length <= 1e-8 or max_distance <= 0.0 then return nil end
    dx, dy, dz = dx / length, dy / length, dz / length

    local cx, cy, cz = voxel.worldToCell(ox, oy, oz)
    local step_x = 0
    if dx > 1e-8 then step_x = 1 elseif dx < -1e-8 then step_x = -1 end
    local step_y = 0
    if dy > 1e-8 then step_y = 1 elseif dy < -1e-8 then step_y = -1 end
    local step_z = 0
    if dz > 1e-8 then step_z = 1 elseif dz < -1e-8 then step_z = -1 end

    local t_delta_x, t_max_x = math.huge, math.huge
    if step_x ~= 0 then
        t_delta_x = math.abs(1.0 / dx)
        local boundary_x = (cx + (step_x > 0 and 1 or 0)) - W * 0.5
        t_max_x = (boundary_x - ox) / dx
    end
    local t_delta_y, t_max_y = math.huge, math.huge
    if step_y ~= 0 then
        t_delta_y = math.abs(1.0 / dy)
        local boundary_y = cy + (step_y > 0 and 1 or 0)
        t_max_y = (boundary_y - oy) / dy
    end
    local t_delta_z, t_max_z = math.huge, math.huge
    if step_z ~= 0 then
        t_delta_z = math.abs(1.0 / dz)
        local boundary_z = (cz + (step_z > 0 and 1 or 0)) - D * 0.5
        t_max_z = (boundary_z - oz) / dz
    end

    local nx, ny, nz = 0, 0, 0
    local t = 0.0
    while t <= max_distance do
        if voxel.isSolid(blocks, cx, cy, cz) then
            if not voxel.inBounds(cx, cy, cz) then
                return nil
            end
            local block = blocks[voxel.key(cx, cy, cz)]
            return { x = cx, y = cy, z = cz, nx = nx, ny = ny, nz = nz, block = block }
        end
        if t_max_x <= t_max_y and t_max_x <= t_max_z then
            if t_max_x > max_distance then break end
            t = t_max_x
            t_max_x = t_max_x + t_delta_x
            cx = cx + step_x
            nx, ny, nz = -step_x, 0, 0
        elseif t_max_y <= t_max_z then
            if t_max_y > max_distance then break end
            t = t_max_y
            t_max_y = t_max_y + t_delta_y
            cy = cy + step_y
            nx, ny, nz = 0, -step_y, 0
        else
            if t_max_z > max_distance then break end
            t = t_max_z
            t_max_z = t_max_z + t_delta_z
            cz = cz + step_z
            nx, ny, nz = 0, 0, -step_z
        end
    end
    return nil
end

return voxel
