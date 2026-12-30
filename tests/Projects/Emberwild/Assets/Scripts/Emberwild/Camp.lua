-- Simulation only. Same fixed step, resource prices and wave cadence as Emberwild Web.
local L = require("Emberwild.Land")
local C = {}
C.plans = {
    [0] = {name = "营火", wood = 0, stone = 0, range = 6},
    [1] = {name = "弩塔", wood = 8, stone = 2, range = 5},
    [2] = {name = "寒枝灯", wood = 5, stone = 4, range = 3}
}

function C.fresh()
    return {player = {x = 0, y = 0}, clock = 0, cut = {}, seen = {}, wood = 20, stone = 8, fang = 0,
        buildings = {}, strong = false, auto = false, wait = 0, fire = 100, wins = 0, paused = false}
end

function C.check(s, k, p)
    local fire = s.buildings[1]
    if s.wave then
        return "守夜中，结束后再建造"
    end
    if k == 0 and fire then
        return "先收营再搬迁"
    end
    if k ~= 0 and not fire then
        return "先点营火"
    end
    if fire and L.dist(fire, p) > 6.01 then
        return "超出领地"
    end
    local d = L.dist(s.player, p)
    if d > 6.5 or d < .63 then
        return "请选择身旁的空地"
    end
    if L.solid(L.at(s, p.x, p.y)) then
        return "有障碍或水面"
    end
    for _, b in ipairs(s.buildings) do
        if b.x == p.x and b.y == p.y then
            return "已有建筑"
        end
    end
    local plan = C.plans[k]
    if s.wood < plan.wood or s.stone < plan.stone then
        return "材料不足"
    end
end

function C.build(s, k, p)
    local reason = C.check(s, k, p)
    if reason then
        return reason
    end
    if k == 0 and #L.routes(s, p) == 0 then
        return "与荒野不连通"
    end
    local plan = C.plans[k]
    s.wood, s.stone = s.wood - plan.wood, s.stone - plan.stone
    s.buildings[#s.buildings + 1] = {type = k, x = p.x, y = p.y, level = 1, cd = 0}
    s.terrainRevision = (s.terrainRevision or 0) + 1
    if k == 0 then
        s.fire = 100
    end
end

function C.gather(s, p)
    if not p then
        local x, y = L.round(s.player.x), L.round(s.player.y)
        for j = y - 2, y + 2 do
            for i = x - 2, x + 2 do
                local q = {x = i, y = j}
                if L.harvest(L.at(s, i, j)) and (not p or L.dist(q, s.player) < L.dist(p, s.player)) then
                    p = q
                end
            end
        end
    end
    if not p or L.dist(p, s.player) > 2.05 then
        return "靠近树木或岩石再采集"
    end
    if s.wave and L.dist(s.buildings[1], p) < 11 then
        return "守夜时不能改变进攻路线"
    end
    local id = L.at(s, p.x, p.y)
    if not L.harvest(id) then
        return "这里没有木石"
    end
    s.cut[L.key(p.x, p.y)] = true
    s.terrainRevision = (s.terrainRevision or 0) + 1
    if id == 4 then
        s.stone = s.stone + 4
        return "石料 +4"
    end
    s.wood = s.wood + 6
    return "木料 +6"
end

function C.remove(s, b)
    if s.wave or not b then
        return
    end
    for i = #s.buildings, 1, -1 do
        local item = s.buildings[i]
        if b == s.buildings[1] or b == item then
            local plan = C.plans[item.type]
            s.wood, s.stone = s.wood + plan.wood, s.stone + plan.stone
            s.fang = s.fang + 4 * (item.level - 1)
            table.remove(s.buildings, i)
            s.terrainRevision = (s.terrainRevision or 0) + 1
        end
    end
    s.auto, s.wait = false, 0
end

function C.upgrade(s, b)
    if s.wave or not b or b.type ~= 1 or b.level >= 3 or s.fang < 4 then
        return "休整时可用 4 兽牙强化弩塔，最高三级"
    end
    for _, item in ipairs(s.buildings) do
        if item == b then
            b.level = b.level + 1
            s.fang = s.fang - 4
            return "弩塔已强化"
        end
    end
end

function C.begin(s)
    if s.wave then
        return "正在守夜"
    end
    local hasTower = false
    for _, b in ipairs(s.buildings) do
        if b.type == 1 then
            hasTower = true
        end
    end
    if not hasTower then
        return "先建一座弩塔"
    end
    local paths = L.routes(s, s.buildings[1])
    if #paths == 0 then
        return "没有可通行的路线"
    end
    local count = s.strong and 14 or 8
    local entries = {}
    for i = 0, count - 1 do
        entries[i + 1] = paths[1 + math.floor(#paths * ((i * .618034 + .12) % 1))]
    end
    s.fire, s.wait = 100, 0
    for _, b in ipairs(s.buildings) do
        b.cd = 0
    end
    s.wave = {strong = s.strong, count = count, paths = entries, pack = {}, fired = 0, timer = 0, kills = 0}
end

function C.toggle(s)
    if s.auto then
        s.auto = false
        s.wait = 0
        return
    end
    if not s.wave then
        local err = C.begin(s)
        if err then
            return err
        end
    end
    s.auto = true
end

local function advance(s, w, e, dt, emit)
    local target = w.paths[e.index][e.node]
    e.slow = false
    for _, b in ipairs(s.buildings) do
        if b.type == 2 and L.dist(b, e) <= 3 then
            e.slow = true
            break
        end
    end
    local d, step = L.dist(e, target), dt * 1.25 * (e.slow and .55 or 1)
    if e.x ~= target.x then
        e.flip = e.x < target.x
    end
    local ratio = math.min(1, step / d)
    e.x = e.x + (target.x - e.x) * ratio
    e.y = e.y + (target.y - e.y) * ratio
    if d <= step then
        e.node = e.node + 1
    end
    if L.dist(e, s.buildings[1]) < .42 then
        s.fire = math.max(0, s.fire - 20)
        e.hp = 0
        emit("bite")
    end
end

local function shoot(b, w, dt, emit)
    b.cd = b.cd - dt
    if b.cd > 0 then
        return
    end
    local target, priority = nil, math.huge
    for _, e in ipairs(w.pack) do
        local left = #w.paths[e.index] - e.node
        if e.hp > 0 and L.dist(e, b) <= 5 and left < priority then
            target, priority = e, left
        end
    end
    if target then
        b.cd = .8
        target.hp = target.hp - 14 - 7 * (b.level - 1)
        if target.hp <= 0 then
            w.kills = w.kills + 1
        end
        emit("arrow", b, target)
    end
end

function C.tick(s, dt, emit)
    s.clock = s.clock + dt
    if not s.buildings[1] then
        return
    end
    s.wood = s.wood + dt / 15
    if not s.wave and s.auto then
        s.wait = s.wait - dt
        if s.wait <= 0 and C.begin(s) then
            s.auto = false
        end
    end
    local w = s.wave
    if not w then
        return
    end
    w.timer = w.timer - dt
    if w.fired < w.count and w.timer <= 0 then
        local i = w.fired + 1
        local origin = w.paths[i][1]
        local tough = w.strong and i % 2 == 1
        local hp = tough and 68 or 36
        w.pack[#w.pack + 1] = {x = origin.x, y = origin.y, index = i, node = 2, tough = tough, hp = hp, max = hp}
        w.fired, w.timer = i, w.strong and .83 or 1.65
    end
    for _, e in ipairs(w.pack) do
        advance(s, w, e, dt, emit)
    end
    for _, b in ipairs(s.buildings) do
        if b.type == 1 then
            shoot(b, w, dt, emit)
        end
    end
    for i = #w.pack, 1, -1 do
        if w.pack[i].hp <= 0 then
            table.remove(w.pack, i)
        end
    end
    if s.fire <= 0 then
        s.wave, s.auto = nil, false
        emit("lost")
    elseif w.fired == w.count and #w.pack == 0 then
        local n = w.strong and 3 or 1
        s.fang, s.wood, s.stone = s.fang + 2 * n, s.wood + 4 * n, s.stone + n
        s.wins, s.wave, s.wait = s.wins + 1, nil, s.auto and 6 or 0
        emit("won", n)
    end
end

function C.offline(s, now)
    local elapsed = math.max(0, math.min(now - (s.saved or now), 28800))
    s.saved = now
    if not s.buildings[1] or s.paused then
        return 0
    end
    s.wood = s.wood + elapsed / 30
    return math.floor(elapsed / 30)
end

return C
