-- Integer tile centres. Keep the web generator's unsigned 32-bit arithmetic and BFS order.
local L = {}
local floor, sin, cos, abs = math.floor, math.sin, math.cos, math.abs

local function round(n)
    return floor(n + .5)
end

L.round = round

function L.key(x, y)
    return (y + 2048) * 4096 + x + 2048
end

function L.dist(a, b)
    local x, y = a.x - b.x, a.y - b.y
    return math.sqrt(x * x + y * y)
end

function L.rand(x, y, seed)
    local n = (x * 1664525 ~ y * 374761393 ~ (seed or 4217) * 1597334677) & 0xffffffff
    n = ((n ~ (n >> 16)) * 0x7feb352d) & 0xffffffff
    n = ((n ~ (n >> 15)) * 0x846ca68b) & 0xffffffff
    return (n ~ (n >> 16)) / 4294967296
end

local start = {}
for _, p in ipairs({
    {-5, -2, 0}, {-6, -3, 0}, {-8, -2, 1}, {-7, 1, 0}, {-3, 3, 5}, {-6, 4, 2},
    {4, -2, 1}, {5, -3, 0}, {2, -4, 2}, {-2, -4, 0}, {-1, -5, 0}, {4, 3, 0},
    {5, 4, 0}, {-8, 5, 0}, {-5, 0, 3}, {-3, -2, 4}, {3, 1, 4}, {-2, 1, 7},
    {-4, 4, 0}, {2, 3, 3}, {3, -2, 8}, {-1, 4, 6}, {1, -2, 6}, {-8, 0, 4},
    {-4, 1, 6}, {-7, 3, 4}, {-9, -4, 0}, {-10, -2, 0}, {-9, 4, 1}
}) do
    start[L.key(p[1], p[2])] = p[3]
end

local function generate(x, y)
    local river = 8 + 3.1 * sin(y * .16) + 1.7 * sin(y * .45 + .6)
    local branch = round((x - river) / 49)
    local mid = river + 49 * branch + sin(branch * 13.2) * cos(y / 8) * 5
    if abs(x - mid) <= 2.45 + .8 * sin(y * .35 + branch) and abs(sin((y - 2 + branch * 9) * math.pi / 21)) > .125 then
        return -2
    end
    if (y - 2 + branch * 9) % 21 == 0 and abs(x - river - 49 * branch) < 6.1 then
        return -1
    end
    local fixed = start[L.key(x, y)]
    if fixed then
        return fixed
    end
    if abs(x) <= 7 and abs(y) <= 4 then
        return -1
    end
    local n = cos(x * .13 + y * .09) + sin(y * .18 - x * .05) + sin(x * .26 + y * .15) * .5
    local r, t = L.rand(x, y), L.rand(x, y, 375)
    if r < (n > 1.1 and .29 or n < -.75 and .055 or .11) then
        return t < .64 and 0 or t < .82 and 1 or 2
    end
    if r > .99 then
        return 8
    end
    if (r > .8 and n < -.75) or r > .95 then
        return 4
    end
    if r > .89 then
        return t > .45 and 3 or 5
    end
    if r > .72 then
        return t > .24 and 6 or 7
    end
    return -1
end

-- Authored map bounds. The editor scene contains prefab chunks covering exactly
-- this region; outside it is treated as impassable water.
L.minX, L.maxX, L.minY, L.maxY = -18, 17, -18, 17

-- Immutable terrain is shared. Save only the cuts and surveyed blocks.
local chunks, fifo = {}, {}

function L.at(s, x, y)
    if x < L.minX or x > L.maxX or y < L.minY or y > L.maxY then
        return -2
    end
    if s.cut[L.key(x, y)] then
        return -1
    end
    local cx, cy = x // 32, y // 32
    local id = L.key(cx, cy)
    local chunk = chunks[id]
    if not chunk then
        if #fifo >= 64 then
            chunks[table.remove(fifo, 1)] = nil
        end
        chunk = {}
        for i = 0, 1023 do
            chunk[i] = generate(cx * 32 + i % 32, cy * 32 + i // 32)
        end
        chunks[id] = chunk
        fifo[#fifo + 1] = id
    end
    return chunk[y % 32 * 32 + x % 32]
end

function L.harvest(id)
    return id >= 0 and id < 3 or id == 4
end

function L.solid(id)
    return id == -2 or id == 8 or L.harvest(id)
end

local function clear(s, x, y)
    for j = round(y) - 1, round(y) + 1 do
        for i = round(x) - 1, round(x) + 1 do
            local id = L.at(s, i, j)
            if id == -2 then
                if abs(x - i) < .62 and abs(y - j) < .62 then
                    return false
                end
            elseif L.solid(id) then
                local r = id == 4 and .62 or .46
                if (x - i) ^ 2 + (y - j) ^ 2 < r * r then
                    return false
                end
            end
        end
    end
    return true
end

function L.move(s, dx, dy)
    local p = s.player
    if clear(s, p.x + dx, p.y) then
        p.x = p.x + dx
    end
    if clear(s, p.x, p.y + dy) then
        p.y = p.y + dy
    end
end

function L.reveal(s)
    local x, y = s.player.x // 4, s.player.y // 4
    if s.region == L.key(x, y) then
        return
    end
    s.region = L.key(x, y)
    for i = -3, 3 do
        for j = -3, 3 do
            if i * i + j * j < 12 then
                s.seen[L.key(x + i, y + j)] = true
            end
        end
    end
end

local directions = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}

function L.routes(s, fire)
    local root = {x = fire.x, y = fire.y}
    local queue, via, paths = {root}, {[L.key(root.x, root.y)] = false}, {}
    local i = 1
    while queue[i] do
        local p = queue[i]
        i = i + 1
        if L.dist(fire, p) >= 10 then
            local path = {}
            while p do
                path[#path + 1] = p
                p = via[L.key(p.x, p.y)]
            end
            paths[#paths + 1] = path
        else
            for _, d in ipairs(directions) do
                local x, y = p.x + d[1], p.y + d[2]
                local id = L.key(x, y)
                if via[id] == nil and not L.solid(L.at(s, x, y)) then
                    via[id] = p
                    queue[#queue + 1] = {x = x, y = y}
                end
            end
        end
    end
    return paths
end

return L
