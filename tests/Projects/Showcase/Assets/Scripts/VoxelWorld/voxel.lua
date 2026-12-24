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

return voxel
