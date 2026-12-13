assert(VluAdventureInteriors,"Load private interior framework first")
local D=dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local Release=dofile("scripts/screenplays/vlu_dungeon_release.lua")
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
VluDungeon=VluAdventureInteriors:new{}
-- Draw once before the durable admission commit; stale callbacks cannot reroll it.
function VluDungeon:chooseComplication()
    return ({"blackout","captives","rivals","evacuation"})[getRandomNumber(1,5)]
end
function VluDungeon:startContext(p,generation,journal)
    local context=VluAdventureInteriors.startContext(self,p,generation,journal)
    if context then context.complication=self:chooseComplication() end
    return context
end
function VluDungeon:rivalStage()
    for n,stage in ipairs(self:route().stages) do
        if stage.kills and n~=D[self.routeId].exteriorStage then return n end
    end
end
function VluDungeon:enemyCount(r)
    local count=VluExcavation.enemyCount(self,r)
    if r.complication=="rivals" and r.stage==self:rivalStage() then count=count+2 end
    return count
end
function VluDungeon:channelSeconds(r)
    local seconds=VluExcavation.channelSeconds(self,r)
    if r.complication=="blackout" and r.stage==2 then seconds=seconds+45 end
    return seconds
end
function VluDungeon:advance(owner,r,evidence)
    evidence.complication=r.complication
    evidence.complicationComplete=self:canUse(owner,r) and
        (r.complication~="evacuation" or (r.evacuationUntil and os.time()<r.evacuationUntil))
    return VluAdventureInteriors.advance(self,owner,r,evidence)
end
function VluDungeon:request(anchor,args)
    if not Release.admissions then
        local owner=args:match("^(%d+):0$")
        self:message(owner and getSceneObject(owner),"Dungeon entry is temporarily unavailable. Earned progress and rewards are retained.")
        return
    end
    return VluAdventureInteriors.request(self,anchor,args)
end
function VluDungeon:spawnRaiders(owner,r)
    if D[self.routeId].exteriorStage==r.stage then return VluExcavation.spawnRaiders(self,owner,r) end
    return VluAdventureInteriors.spawnRaiders(self,owner,r)
end
function VluDungeon:admitPlanet(zone) return zone==D[self.routeId].planet end
function VluDungeon:enemyTemplate(r,ordinal)
    if r.complication=="rivals" and r.stage==self:rivalStage() and ordinal and
        ordinal>VluExcavation.enemyCount(self,r) then return "vlu_excavation_raider" end
    local definition=D[self.routeId]
    if definition.exteriorStage==r.stage then return "vlu_dungeon_foundry_prototype" end
    if self:route().stages[r.stage].kind=="boss" then return definition.boss end
    if definition.vaultApproach then return "vlu_vault_response_"..(r.choice or "assault") end
    return definition.guard
end
function VluDungeon:stageEntered(owner,r)
    local definition=D[self.routeId]
    if r.stage==1 then
        -- Persisted selection is authoritative, including old runs with no complication.
        local p=getSceneObject(owner);local backend=p and A.native(p)
        local journal=backend and A.load(backend,owner,C)
        if not journal or not journal.active or journal.active.generation~=r.generation then return false end
        r.complication=journal.active.complication
        local notices={
            blackout="Power failure: the second objective needs forty-five extra seconds of uninterrupted power routing.",
            captives="Escaped captive: recover an extra survivor at the second objective and keep them alive through extraction.",
            rivals="Rival treasure hunters have breached the dungeon. Two additional raiders join the first interior battle.",
            evacuation="Unstable evacuation: the final objective must be completed within three minutes of reaching it."}
        if r.complication then self:message(p,notices[r.complication].." Complete the operation for four bonus expedition tokens.") end
    end
    if r.complication=="evacuation" and r.stage==#self:route().stages then
        r.evacuationUntil=os.time()+180
        self:message(getSceneObject(owner),"Evacuation countdown: three minutes. Reach the marked evacuation objective now.")
    end
    r.holdUntil=0
    if definition.exteriorStage==r.stage then return VluExcavation.stageEntered(self,owner,r) end
    if not VluAdventureInteriors.stageEntered(self,owner,r) then return false end
    local building=r.building and getSceneObject(r.building)
    if building then SceneObject(building):setCustomObjectName(definition.name) end
    local room=self.rooms[self.roomOrder[r.stage]]
    local point=room[3]
    -- Move existing survivors before adding any new rescue group; never replace
    -- the ownership table (which would orphan the earlier complication captive).
    for cid in pairs(r.captives or {}) do
        local captive=getSceneObject(cid)
        if not captive or CreatureObject(captive):isDead() then return false end
        SceneObject(captive):switchZone(r.planet,point[1],point[2],point[3],tonumber(r.cell))
        if SceneObject(captive):getParentID()~=tonumber(r.cell) then return false end
        AiAgent(captive):setFollowObject(getSceneObject(owner))
    end
    local count=r.stage==definition.rescueStage and 3 or 0
    if r.complication=="captives" and r.stage==2 then count=count+1 end
    if count>0 then
        r.captives=r.captives or {}
        for n=1,count do
            local captive=spawnMobile(r.planet,"vlu_dungeon_captive",-1,point[1],point[2],point[3],0,tonumber(r.cell))
            if not captive then return false end
            local cid=id(captive);r.captives[cid]=true;r.mobs[cid]=true
            TangibleObject(captive):setLuaStringData("vlu_excavation_generation",r.generation)
            AiAgent(captive):setAiTemplate("escort");AiAgent(captive):setFollowObject(getSceneObject(owner))
        end
        self:message(getSceneObject(owner),"Survivors recovered. Keep every captive alive and bring them within twenty metres of each objective.")
    end
    return true
end
function VluDungeon:canUse(owner,r)
    if r.evacuationUntil and os.time()>=r.evacuationUntil then return false end
    if not VluAdventureInteriors.canUse(self,owner,r) then return false end
    local definition=D[self.routeId];local p=getSceneObject(owner)
    if definition.holdStage==r.stage and (r.holdUntil==0 or os.time()<r.holdUntil) then
        self:message(p,"Hold within eight metres of the controls for sixty uninterrupted seconds and defeat every defender.")
        return false
    end
    for cid in pairs(r.captives or {}) do
        local captive=getSceneObject(cid)
        if not captive or CreatureObject(captive):isDead() or
            SceneObject(captive):getParentID()~=tonumber(r.cell) or
            not SceneObject(captive):isInRangeWithObject(getSceneObject(r.console),20) then
            self:message(p,"Bring every living captive to the objective before proceeding.");return false
        end
    end
    return true
end
function VluDungeon:pulse(owner,r)
    if r.evacuationUntil and os.time()>=r.evacuationUntil then
        self:message(getSceneObject(owner),"The evacuation window closed. Emergency recovery returns you safely; no completion reward is granted.")
        return false
    end
    if D[self.routeId].exteriorStage==r.stage then
        return VluExcavation.ready(self,getSceneObject(owner)) and self:near(getSceneObject(owner),getSceneObject(r.console),600)
    end
    if not VluAdventureInteriors.pulse(self,owner,r) then return false end
    local definition=D[self.routeId];local p=getSceneObject(owner);local console=getSceneObject(r.console)
    for cid in pairs(r.captives or {}) do
        local captive=getSceneObject(cid)
        if not captive or CreatureObject(captive):isDead() then
            self:message(p,"A captive was lost. The rescue failed; your previously earned rewards are retained.");return false
        end
        AiAgent(captive):setFollowObject(p)
    end
    if definition.holdStage==r.stage then
        if self:near(p,console,8) then
            if r.holdUntil==0 then r.holdUntil=os.time()+definition.holdSeconds end
        else r.holdUntil=0;r.channel=0 end
    end
    if definition.coldStage and r.stage>=definition.coldStage and
        not self:near(p,console,5) and os.time()>=(r.coldNext or 0) then
        r.coldNext=os.time()+10
        local health=CreatureObject(p):getHAM(0)
        if health>1 then CreatureObject(p):inflictDamage(p,0,math.min(health-1,math.max(1,math.floor(health*.04))),0) end
        self:message(p,"The breached station drains your body heat. The objective heater shelters you within five metres.")
    end
    return true
end
for key,definition in pairs(D) do
    _G[definition.handler]=VluDungeon:new{screenplayName=definition.handler,routeId=key,label=definition.name,
        buildingTemplate="object/building/general/vlu_adventure_"..definition.layout..".iff",
        cellCount=definition.cells,extentX=definition.extentX,extentY=definition.extentY,
        roomOrder=definition.rooms,vaultApproach=definition.vaultApproach,
        fieldMenu="VluAdventureInteriorMenu"}
    registerScreenPlay(definition.handler,false)
end
