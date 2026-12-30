local L=require("Emberwild.Land")
local Camp=require("Emberwild.Camp")
local sizes=require("Emberwild.Frames")
local V={}
V.__index=V
local X,Y=34,26.18
V.tileWidth,V.tileHeight=X,Y
local function v3(x,y,z) return Vector3.new(x,y,z) end
local function hide(slot)
    if slot.object.setActive then
        slot.object:setActive(false)
    else
        -- Older hosts only support moving unused sprites out of the view.
        slot.tf=slot.tf or slot.object:getTransform()
        slot.tf.position=v3(100000,100000,0)
        slot.x=nil
    end
    slot.active=false
end

function V.new(scene)
    local camera=assert(scene:findEntityByTag("PrimaryCamera"))
    local self=setmetatable({
        camera=camera:getComponent(dodoe.components.CameraComponent),
        tf=camera:getTransform(), window=dodoe.getWindow(), pools={}, zoom=1,
        terrain={groves={},rivers={}}, terrainPools={}
    },V)
    for _,object in ipairs(scene:getEntities()) do
        local name=object:getName():match("^EW_(%w+)_")
        if name and sizes[name] then
            local pool=self.pools[name] or {used=0}
            self.pools[name]=pool
            local slot={object=object}
            hide(slot)
            pool[#pool+1]=slot
        end
    end
    for name in pairs(sizes) do assert(self.pools[name],"Missing sprite pool "..name) end
    for name,pool in pairs(self.pools) do
        if name=="ground0" or name:match("^grove") then
            self.terrainPools[#self.terrainPools+1]=pool
        end
    end
    return self
end

function V:follow(player,dt,scroll)
    local w=self.window
    self.width,self.height=math.max(1,w:getWidth()),math.max(1,w:getHeight())
    local pixels=w:getPixelSize()
    local aspect=pixels.y>0 and pixels.x/pixels.y or self.width/self.height
    self.zoom=math.max(.72,math.min(1.68,self.zoom*1.1^scroll))
    local z=self.zoom*math.max(1,aspect/(16/9))
    self.halfY,self.halfX=180/z,180*aspect/z
    local k=1-math.exp(-12*dt)
    self.x=self.x and self.x+(player.x-self.x)*k or player.x
    self.y=self.y and self.y+(player.y-self.y)*k or player.y
    if self.cameraZoom~=z then self.camera.zoom=z self.cameraZoom=z end
    local x,y=self.x*X,-self.y*Y+2*self.halfY*.04
    if self.cameraX~=x or self.cameraY~=y then
        self.tf.position=v3(x,y,0)
        self.cameraX,self.cameraY=x,y
    end
end

function V:tile(mx,my)
    return {x=L.round(self.x+(mx/self.width-.5)*2*self.halfX/X),
            y=L.round(self.y+(my/self.height-.54)*2*self.halfY/Y)}
end

-- Reuse the scene sprite pools for world objects.
-- The scale is relative to the original slice (1 px per unit). (x,y) is the centre.
function V:draw(name,x,y,w,h,layer,order,r,g,b,a,flip,angle)
    local pool=self.pools[name]
    local slot=pool[pool.used+1]
    if not slot then
        if not pool.warned then dodoe.logWarn("Emberwild pool full: "..name) pool.warned=true end
        return
    end
    pool.used=pool.used+1
    if not slot.active then
        if slot.object.setActive then slot.object:setActive(true) end
        slot.tf=slot.tf or slot.object:getTransform()
        slot.sr=slot.sr or slot.object:getComponent(dodoe.components.SpriteRendererComponent)
        slot.active=true
    end
    local dims=sizes[name]
    w=w or h*dims[1]/dims[2]
    local tf,sr=slot.tf,slot.sr
    if slot.x~=x or slot.y~=y then tf.position=v3(x,y,0) slot.x,slot.y=x,y end
    if slot.w~=w or slot.h~=h then tf.scale=v3(w/dims[1],h/dims[2],1) slot.w,slot.h=w,h end
    angle=angle or 0
    if slot.angle~=angle then tf.rotation=v3(0,0,angle) slot.angle=angle end
    if slot.layer~=layer then sr.sorting_layer=layer slot.layer=layer end
    if slot.order~=order then sr.order_in_layer=order slot.order=order end
    flip=flip or false
    r,g,b,a=r or 1,g or 1,b or 1,a or 1
    if slot.r~=r or slot.g~=g or slot.b~=b or slot.a~=a then
        sr.color=Color.new(r,g,b,a)
        slot.r,slot.g,slot.b,slot.a=r,g,b,a
    end
    if slot.flip~=flip then sr.flip=flip slot.flip=flip end
end

local heights={ [0]=3.1,2.52,2.46,.81,.88,.67,.49,.4,.91 }
local structures={ [0]=1.15,1.83,1.55 }
local function obscures(treeX,treeY,h,p)
    return treeY>=p.y and (treeY-p.y)*Y<h and math.abs(treeX-p.x)*X<h*.38
end
-- Interpolate neighbouring row edges only where the river continues.
-- The centre of every traversable tile stays dry, including single-tile fords.
local function edge(s,x,y,d)
    if L.at(s,x,y)==-2 then
        if L.at(s,x+d,y)==-2 then return d end
    elseif L.at(s,x-d,y)==-2 then return -d end
    return 0
end
function V:river(s,river,light)
    local left,right,y=river.left,river.right,river.y
    local a,b,c,d=river.a,river.b,river.c,river.d
    local strips=(a==0 and b==0 and c==0 and d==0) and 1 or 4
    for j=1,strips do
        local f=(j-.5)/strips-.5
        local x0=left-.5+math.abs(f)*(f<0 and a or c)
        local x1=right+.5+math.abs(f)*(f<0 and b or d)
        self:draw("marks0",(x0+x1)*.5*X,-(y+f)*Y,(x1-x0)*X+.2,Y/strips+.25,-4,0,.21*light,.35*light,.4*light)
    end
    local wave=math.sin(s.clock*1.4+y)
    self:draw("marks0",((left+right)*.5+.27*wave)*X,-y*Y,12+6*wave,.7,-3,0,.6,.78,.81,.45)
end

-- Terrain geometry only changes at tile boundaries or when the player edits the land.
-- Reuse records as the camera moves to avoid allocating a table per tile per frame.
local function rebuildTerrain(cache,s,x0,x1,y0,y1)
    cache.x0,cache.x1,cache.y0,cache.y1=x0,x1,y0,y1
    cache.revision=s.terrainRevision
    cache.groveCount,cache.riverCount=0,0
    local built={}
    for _,b in ipairs(s.buildings) do built[L.key(b.x,b.y)]=true end
    for y=y0,y1+4 do
        local run
        for x=x0-2,x1+3 do
            local id=L.at(s,x,y)
            if id==-2 and not run then run=x end
            if run and (id~=-2 or x==x1+3) then
                cache.riverCount=cache.riverCount+1
                local river=cache.rivers[cache.riverCount] or {}
                river.left,river.right,river.y=run,x-1,y
                river.a,river.b=edge(s,run,y-1,-1),edge(s,x-1,y-1,1)
                river.c,river.d=edge(s,run,y+1,-1),edge(s,x-1,y+1,1)
                cache.rivers[cache.riverCount]=river
                run=nil
            end
            if id>=0 and not built[L.key(x,y)] then
                cache.groveCount=cache.groveCount+1
                local g=cache.groves[cache.groveCount] or {}
                local f=L.rand(x,y,42)
                g.x,g.y,g.h=x,y,heights[id]*X*(.84+f*.27)
                g.name,g.flip,g.tree,g.alpha="grove"..id,f<.5,id<3,1
                if g.tree then
                    for _,b in ipairs(s.buildings) do
                        if obscures(x,y,g.h,b) then g.alpha=.3 break end
                    end
                end
                cache.groves[cache.groveCount]=g
            end
        end
    end
end

function V:background(s,light)
    local x0,x1=math.floor(self.x-self.halfX/X),math.ceil(self.x+self.halfX/X)
    local y0,y1=math.floor(self.y-self.halfY/Y-1),math.ceil(self.y+self.halfY/Y+1)
    local cache=self.terrain
    local rebuild=cache.x0~=x0 or cache.x1~=x1 or cache.y0~=y0 or cache.y1~=y1
        or cache.revision~=s.terrainRevision
    if rebuild then rebuildTerrain(cache,s,x0,x1,y0,y1) end
    for i=1,cache.riverCount do
        self:river(s,cache.rivers[i],light)
    end
    local row=math.floor(self.y)
    if not rebuild and not s.wave and not cache.wave and cache.light==light
        and cache.row==row and cache.px==s.player.x and cache.py==s.player.y then
        -- Only these pools are exclusive to the static part of the background.
        for _,pool in ipairs(self.terrainPools) do pool.used=pool.last end
        return
    end
    cache.light,cache.row,cache.px,cache.py,cache.wave=light,row,s.player.x,s.player.y,not not s.wave
    for j=y0//12,y1//12 do for i=x0//12,x1//12 do
        self:draw("ground0",(i*12+6)*X,-(j*12+6)*Y,12*X+.12,12*Y+.12,-5,0,.77*light,.84*light,.86*light)
    end end
    for i=1,cache.groveCount do
        local g=cache.groves[i]
        local alpha=g.alpha
        if g.tree then
            if obscures(g.x,g.y,g.h,s.player) then alpha=.3 end
            if s.wave and alpha==1 then
                for _,e in ipairs(s.wave.pack) do
                    if obscures(g.x,g.y,g.h,e) then alpha=.3 break end
                end
            end
        end
        local l=light+(1-light)*math.max(0,1-L.dist(s.player,g)*.32)
        self:draw(g.name,g.x*X,-g.y*Y+g.h/2,nil,g.h,0,(g.y-row)*100,l,l,l,alpha,g.flip)
    end
end
function V:actor(name,p,height,flip,light,offset,bob)
    local h=height*X
    self:draw(name,p.x*X,-p.y*Y+h/2+(bob or 0),nil,h,0,
        L.round((p.y-math.floor(self.y))*100)+offset,light,light,light,1,flip)
end
function V:ring(p,r,ok)
    self:draw("marks2",p.x*X,-p.y*Y,X*r*2.1,Y*r*2.1,-1,0,1,ok and .88 or .22,.46,.85)
end

function V:render(s,ui)
    for _,pool in pairs(self.pools) do pool.last=pool.used pool.used=0 end
    local t=s.clock
    local light=math.floor(64*(.72+.26*math.sin((t+30)*math.pi/90)))/64
    if dodoe.profileScope then
        dodoe.profileScope("Emberwild::background",self.background,self,s,light)
    else
        self:background(s,light)
    end
    for _,b in ipairs(s.buildings) do
        self:actor("camp"..b.type,b,structures[b.type],false,b.type==1 and light or 1,2)
        if b.type==0 then
            self:draw("marks1",b.x*X,-b.y*Y+14,162,142,1,0,1,.54,.12,.38+.045*math.sin(t*8))
        elseif b.type==2 then
            self:draw("marks1",b.x*X+4,-b.y*Y+24,72,70,1,0,.35,.87,1,.42)
        end
    end
    local frame=ui.dir
    if ui.walk then frame=frame+({0,1,0,2})[1+math.floor(ui.stride)%4] end
    local p=s.player
    local bob=ui.walk and math.abs(math.sin(ui.stride*math.pi/2))*2 or math.sin(t*2.6)*.65
    self:draw("marks1",p.x*X,-p.y*Y,54,15,-1,0,.04,.04,.05,.8)
    self:actor("walker"..frame,p,1.82,ui.flip,1,6,bob)
    self:draw("marks1",p.x*X+(ui.flip and -14 or 14),-p.y*Y+15+bob,109,101,1,0,1,.68,.21,.43)
    if s.wave then
        for _,e in ipairs(s.wave.pack) do
            local h=e.tough and .94 or .7
            self:actor(e.tough and "camp4" or "camp3",e,h,e.flip,.96,4,math.abs(math.sin(t*9+e.index))*2)
            self:draw("marks0",e.x*X,-e.y*Y+h*X+4,20*e.hp/e.max,2,2,0,e.slow and .34 or .94,e.slow and .9 or .26,.23)
        end
    end
    for i=#ui.shots,1,-1 do
        local f=ui.shots[i]
        local u=(t-f.time)/.19
        if u>=1 then table.remove(ui.shots,i) else
            self:draw("marks0",f.x+f.dx*u,f.y+f.dy*u,13,1.2,2,1,1,.85,.55,1,false,math.deg(math.atan(f.dy,f.dx)))
        end
    end
    if ui.tool then
        local q=ui.cursor
        local ok=not Camp.check(s,ui.tool,q)
        if ui.tool~=0 and s.buildings[1] then self:ring(s.buildings[1],6,true) end
        self:ring(q,Camp.plans[ui.tool].range,ok)
        local h=structures[ui.tool]*X
        self:draw("camp"..ui.tool,q.x*X,-q.y*Y+h/2,nil,h,2,3,1,ok and 1 or .25,.68,.66)
    elseif ui.selection then
        self:ring(ui.selection,Camp.plans[ui.selection.type].range,true)
    end
    for _,pool in pairs(self.pools) do
        for i=pool.used+1,pool.last do hide(pool[i]) end
    end
end
function V.arrow(ui,from,to,t)
    local x,y=from.x*X,-from.y*Y+1.25*X
    ui.shots[#ui.shots+1]={x=x,y=y,dx=to.x*X-x,dy=-to.y*Y+.4*X-y,time=t}
end
return V
