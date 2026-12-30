local L = require("Emberwild.Land")
local Camp = require("Emberwild.Camp")
local Hud = dodoe.UIBehaviour:extend()

function Hud:onOpen(context)
    self.controls = setmetatable({}, {__index = function(cache, id)
        local control = assert(self.window:find(id), "Missing HUD control " .. id)
        cache[id] = control
        return control
    end})
    local resources = dodoe.getResourceManager()
    for id, slice in pairs({FireIcon = 1, TowerIcon = 2, LampIcon = 3, BaitIcon = 6,
        WoodIcon = 7, StoneIcon = 8, FangIcon = 9, CampMarker = 1}) do
        local image = self.controls[id]
        local sprite = resources:loadSprite("Textures/camp.png", slice)
        image.visible = sprite and image:setSprite(sprite) or false
    end
    context.hud = self
end

function Hud:onClose()
    self.context.hud = nil
end

function Hud:onAction(id)
    self.context.action(id)
end

-- Terrain depends on the explored world. Create the grid cells only on first use.
function Hud:showMap(s)
    local c = self.controls
    local x0, y0 = L.round(s.player.x), L.round(s.player.y)
    if self.mapX == x0 and self.mapY == y0 then
        return
    end
    self.mapX, self.mapY = x0, y0
    self.cells = self.cells or {}
    for j = -5, 5 do
        for i = -9, 9 do
            local n = (j + 5) * 19 + i + 10
            local cell = self.cells[n]
            if not cell then
                cell = assert(self.window:createElement("Panel", "Cell" .. n, "MapGrid"))
                self.cells[n] = cell
            end
            local x, y = x0 + i * 2, y0 + j * 2
            local color = Color.new(.055, .065, .075, 1)
            if s.seen[L.key(x // 4, y // 4)] then
                local id = L.at(s, x, y)
                if id == -2 then
                    color = Color.new(.19, .38, .49, 1)
                elseif id == 4 then
                    color = Color.new(.61, .58, .5, 1)
                elseif id >= 0 and id < 3 then
                    color = Color.new(.14, .24, .2, 1)
                else
                    color = Color.new(.43, .46, .31, 1)
                end
            end
            cell.background_color = color
        end
    end
    local fire = s.buildings[1]
    c.CampMarker.visible = fire ~= nil
    if fire then
        c.CampMarker.position = Vector2.new(math.max(-216, math.min(216, (fire.x - x0) * 12)),
            math.max(-120, math.min(120, (fire.y - y0) * 12)) - 24)
    end
    c.Coordinates.text = x0 .. "  /  " .. y0
end

local function notice(s, ui)
    local message = ui.notice
    if s.paused then
        message = "已暂停    按 P 继续"
    elseif not message then
        if ui.tool then
            message = Camp.check(s, ui.tool, ui.cursor) or ({
                [0] = "左键扎营    右键取消", [1] = "弩塔   8 木 2 石    射程 5 格", [2] = "寒枝灯   5 木 4 石    减速 45%"
            })[ui.tool]
        elseif ui.selection then
            local b = ui.selection
            message = b.type == 0 and "营火   每 15 秒产出 1 木" or b.type == 2 and "寒枝灯   减速 45%" or ({"弩塔   一级", "弩塔   二级", "弩塔   三级"})[b.level]
        elseif not s.buildings[1] then
            message = "寻找空地    按 1 扎营"
        elseif #s.buildings == 1 then
            message = "按 2 在营地周围部署弩塔"
        elseif not s.wave and not s.auto then
            message = "按 4 引来狼群    R 自动守夜"
        end
    end
    return message
end

function Hud:refresh(view, s, ui)
    local c = self.controls
    c.Overlay.visible = ui.overlay ~= nil
    c.InGame.visible = not ui.overlay
    if ui.overlay then
        c.Manual.visible = ui.overlay == "Help"
        c.Survey.visible = ui.overlay == "Map"
        if c.Survey.visible then
            self:showMap(s)
        end
        return
    end
    self.mapX = nil
    c.Wood.text = tostring(math.floor(s.wood))
    c.Stone.text = tostring(math.floor(s.stone))
    c.Fang.text = tostring(math.floor(s.fang))
    local t = s.clock + 30
    c.Day.text = (t % 180 < 90 and "白昼  " or "黑夜  ") .. math.floor(t / 180 + 1)
    c.HintPanel.visible = view.width >= 960
    c.Pause.label = s.paused and "继续 P" or "暂停 P"
    c.CampPanel.visible = s.buildings[1] ~= nil
    if s.buildings[1] then
        c.Stats.text = "火力  " .. math.floor(s.fire) .. (s.wave and "    击退  " .. s.wave.kills or "    守住  " .. s.wins)
        c.Strong.label = s.strong and "浓饵 14" or "淡饵 8"
        c.Auto.label = s.auto and "停止自动" or "自动守夜"
        c.Auto.checked = not not s.auto
    end
    c.Fire.checked = ui.tool == 0
    c.Tower.checked = ui.tool == 1
    c.Lamp.checked = ui.tool == 2
    c.Bait.checked = s.wave ~= nil
    local b = ui.selection
    c.Selection.visible = b ~= nil and not s.wave
    if c.Selection.visible then
        c.Upgrade.visible = b.type == 1
        c.Remove.position = Vector2.new(b.type == 1 and 77 or 0, 0)
        c.Remove.label = b.type ~= 0 and "拆除回收" or ui.confirm and "确认回收全部" or "收营搬迁"
    end
    local message = notice(s, ui)
    c.NoticePanel.visible = message ~= nil
    c.Notice.text = message or ""
end

return Hud
