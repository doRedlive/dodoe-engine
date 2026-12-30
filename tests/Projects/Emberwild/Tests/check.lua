-- From the project root, run with Lua 5.4. No engine or external modules needed.
package.path="Assets/Scripts/?.lua;"..package.path
local C=require("Emberwild.Camp")
local L=require("Emberwild.Land")
local function run(s,seconds)
    for _=1,seconds*60 do C.tick(s,1/60,function() end) end
end
local function trial(strong,layout)
    local s=C.fresh()
    assert(not C.build(s,0,{x=1,y=0}))
    assert(C.check(s,1,{x=1,y=0}))
    assert(C.check(s,1,{x=3,y=1}))
    for _,p in ipairs(layout or {{-1,0},{3,0}}) do
        assert(not C.build(s,1,{x=p[1],y=p[2]}))
    end
    s.strong=strong
    assert(not C.toggle(s))
    for _,path in ipairs(s.wave.paths) do
        for _,p in ipairs(path) do assert(not L.solid(L.at(s,p.x,p.y))) end
    end
    return s
end
local s=C.fresh()
assert(L.at(s,-3,-2)==4)
for x=-1024,1023,32 do L.at(s,x,-999) end
assert(L.at(s,-3,-2)==4)
for i=1,100 do L.move(s,.09,0) end
assert(s.player.x<7)
s.player={x=5,y=2}
for i=1,120 do L.move(s,.08,0) end
assert(s.player.x>14)
s.player={x=-2,y=-2}
C.gather(s,{x=-3,y=-2})
C.gather(s,{x=-3,y=-2})
assert(s.stone==12)
s.player={x=-4,y=-2}
C.gather(s,{x=-5,y=-2})
assert(s.wood==26)
for _,pair in ipairs({{{{-1,0},{3,0}},0},{{{-4,0},{-5,0}},20},{{{2,3},{1,4}},0}}) do
    for _,strong in ipairs({false,true}) do
        local a=trial(strong,pair[1])
        a.auto=false
        run(a,40)
        print("layout",pair[1][1][1],strong,a.fire)
        assert(a.fire==(strong and pair[2] or 100))
    end
end
local near,far=trial(false),trial(false)
far.player={x=528,y=232}
run(near,24) run(far,24)
assert(far.fang==2 and far.wins==1 and near.wood==far.wood and near.fire==far.fire)
run(near,24)
assert(near.wins==2)
C.upgrade(near,near.buildings[2])
assert(near.buildings[2].level==2)
C.remove(near,near.buildings[1])
assert(#near.buildings==0 and near.fang==4 and near.stone==10)
local tough=trial(true)
run(tough,40)
assert(not tough.auto and tough.wins==0 and #tough.buildings==3)
far.saved=1
assert(C.offline(far,3601)==120 and C.offline(far,3601)==0)
assert(C.offline(far,33*3600)==960)
far.paused=true
assert(C.offline(far,43*3600)==0)
print("OK: Lua simulation and web baselines")

-- Exercise the actual behaviour and UI on the actual scene slot list, using a minimal
-- replacement for the engine host. This does not check GPU output or native binding ABI.
local file=assert(io.open("Assets/Scenes/Wilderness.doscn","r"))
local data=file:read("a")
file:close()
local objects,cam={},{}
for name in data:gmatch('"m_name"%s*:%s*"(EW_[%w_]+)"') do
    local tf,sr={},{}
    objects[#objects+1]={
        getName=function() return name end,
        getTransform=function() return tf end,
        getComponent=function() return sr end,
        setActive=function(self,active) self.active=active end,
        tf=tf, sr=sr, id=name
    }
end
local scene={
    findEntityByTag=function() return {getTransform=function() return {} end,getComponent=function() return cam end} end,
    getEntities=function() return objects end
}
local function vec(x,y,z,a) return {x=x,y=y,z=z,a=a} end
Vector2,Vector3,Color={new=vec},{new=vec},{new=vec}
local action,mx,my,scroll=nil,800,486,0
local seconds=1500
local function yes() return true end
local input={isValid=yes,unregisterActionMap=yes,registerActionMap=yes,registerAction=yes,bindKey2D=yes,
    bindKey=yes,bindMouseButton=yes,pushInputContext=yes,popInputContext=yes,
    isActionDown=function() return false end,
    wasActionPressed=function(_,id) return id=="Emberwild/"..(action or "") end,
    getMousePosition=function() return vec(mx,my) end,getMouseWheel=function() return vec(0,scroll) end,
    getActionVector2=function() return vec(0,0) end}
local window={getWidth=function() return 1600 end,getHeight=function() return 900 end,
    getPixelSize=function() return vec(1600,900) end}
local enum=setmetatable({},{__index=function(_,k) return k end})
dodoe={components=enum,KeyCode=enum,MouseCode=enum,InputActionValueType=enum,
    getWorld=function() return {getActiveScene=function() return scene end} end,
    getInputManager=function() return input end,getWindow=function() return window end,
    getTimeSystem=function() return {getSteadyTimeMs=function() return seconds*1000 end} end,logInfo=print,logWarn=error,
    ScriptBehaviour={extend=function() return {} end}}
dodoe.UIBehaviour=dodoe.ScriptBehaviour
dodoe.getResourceManager=function()
    return {loadSprite=function(_,path,slice)
        assert(path=="Textures/camp.png" and slice>=1 and slice<=9)
        return slice
    end}
end
local manager={over=false}
function manager:isPointerOverUI() return self.over end
function manager:open(path,context)
    local asset=assert(io.open("Assets/"..path))
    local source=asset:read("a")
    asset:close()
    local controls={}
    for id in source:gmatch('"id"%s*:%s*"([^"]+)"') do
        assert(not controls[id])
        controls[id]={setSprite=yes}
    end
    local w={}
    function w:find(id) return controls[id] end
    function w:createElement(kind,id,parent)
        assert(kind=="Panel" and controls[parent] and not controls[id])
        controls[id]={}
        return controls[id]
    end
    local controller=require(assert(source:match('"controller"%s*:%s*"([^"]+)"'),"Missing controller"))
    self.hud=setmetatable({window=w,context=context},{__index=controller})
    self.hud:onOpen(context)
    return w
end
dodoe.getUIManager=function() return manager end
local game=require("Emberwild.Game")
game:onStart()
local function frame(key,x,y)
    action=key
    mx,my=x or 800,y or 486
    game:onUpdate(1/60)
end
local function checkPools()
    local used=0
    for _,pool in pairs(game.view.pools) do
        used=used+pool.used
        for i,slot in ipairs(pool) do
            assert(slot.object.active==(i<=pool.used),slot.object.id)
        end
    end
    assert(used>0 and used<#objects)
    return used
end
local function terrainContains(x,y)
    local terrain=game.view.terrain
    for i=1,terrain.groveCount do
        local g=terrain.groves[i]
        if g.x==x and g.y==y then return true end
    end
    return false
end
frame()
local initial=checkPools()
frame()
assert(checkPools()==initial)
assert(terrainContains(-1,4))
assert(not C.build(game.state,0,{x=-1,y=4}))
frame()
assert(not terrainContains(-1,4))
C.remove(game.state,game.state.buildings[1])
frame()
assert(terrainContains(-1,4))
assert(terrainContains(3,1))
game.state.player.x=1.5
C.gather(game.state,{x=3,y=1})
game.state.player.x=0
frame()
assert(not terrainContains(3,1))
checkPools()
manager.over=true
manager.hud:onAction("Fire")
frame("Click",885,486)
assert(game.ui.tool==0 and #game.state.buildings==0)
manager.over=false
frame("Click",885,486)
frame("Tower")
frame("Click",715,486)
frame("Tower")
frame("Click",1055,486)
assert(#game.state.buildings==3)
frame("Auto")
assert(game.state.wave)
for i=1,25 do frame() end
manager.hud:onAction("Help") frame()
assert(manager.hud.controls.Manual.visible)
frame("Cancel") frame("Map")
assert(manager.hud.controls.Survey.visible and #manager.hud.cells==209)
frame("Cancel")
frame("Pause") assert(game.state.paused) frame("Pause")
scroll=-8
frame()
assert(checkPools()>initial)
scroll=0
for i=1,100 do
    game.state.player={x=i*17-850,y=i*9-450}
    game.view.x,game.view.y=game.state.player.x,game.state.player.y
    frame()
    checkPools()
end
manager.hud:onClose()
assert(not game.hud)
game:onFinalize()
local old=game.state.wood
seconds=seconds+3600
game:onStart()
frame()
checkPools()
assert(math.floor(game.state.wood-old)==120 and #game.state.buildings==3)
manager.hud:onClose()
game:onFinalize()
print("OK: behaviour, camera, input, HUD, pooled slots",#objects)
return objects
