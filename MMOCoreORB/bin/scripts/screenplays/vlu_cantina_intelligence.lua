assert(VluExcavation,"Load expedition framework before cantina intelligence")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local cantinas={}
for _,name in ipairs({"corellia/cantina_corellia","naboo/cantina_naboo","tatooine/cantina_tatooine",
    "general/cantina_general","general/ord_cantina","player/city/cantina_corellia",
    "player/city/cantina_naboo","player/city/cantina_tatooine"}) do cantinas["object/building/"..name..".iff"]=true end
VluCantinaIntelligence=VluExcavation:new{screenplayName="VluCantinaIntelligence",routeId="cantina_hunt",
    label="Cantina Intelligence",fieldMenu="VluAdventureInteriorMenu"}
registerScreenPlay("VluCantinaIntelligence",false)
function VluCantinaIntelligence:admitPlanet(zone)
    return ({tatooine=true,lok=true,mandalore=true,chandrila=true,corellia=true,naboo=true})[zone]==true
end
function VluCantinaIntelligence:performanceSite(p)
    if not p or not SceneObject(p):isPlayerCreature() then return nil end
    local c=CreatureObject(p);local ghost=c:getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() or c:isDead() or c:isIncapacitated() or c:isInCombat() or
        not c:hasSkill("social_entertainer_novice") or not (c:isDancing() or c:isPlayingMusic()) then return nil end
    local cell=getSceneObject(SceneObject(p):getParentID())
    local building=cell and getSceneObject(SceneObject(cell):getParentID())
    if building and cantinas[SceneObject(building):getTemplateObjectPath()] then return id(building) end
end
function VluCantinaIntelligence:gather(p)
    if type(STOPENTERTAIN)~="number" then return end
    local site=self:performanceSite(p)
    if not site then self:message(p,"Perform music or dance inside a cantina, then gather rumors through your Activity Journal.");return end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    if not j or (j.rumorReady or 0)>os.time() or (j.rumor and j.rumor.expires>os.time()) then
        self:message(p,"You already have fresh intelligence or your contacts are still waiting. Rumors renew at most once per hour.");return
    end
    local key=self.screenplayName..":performance:"..id(p)
    if readData(key)>os.time() then return end
    dropObserver(STOPENTERTAIN,self.screenplayName,"stopped",p)
    createObserver(STOPENTERTAIN,self.screenplayName,"stopped",p)
    local started=os.time();writeData(key,started+240)
    createEvent(10000,self.screenplayName,"listen",p,site..":"..started..":"..started)
    self:message(p,"Keep performing in this cantina for three uninterrupted minutes to earn a one-hour lead to a hidden quarry.")
end
function VluCantinaIntelligence:stopped(p)
    if p then writeData(self.screenplayName..":performance:"..id(p),0) end
    return 1
end
function VluCantinaIntelligence:listen(p,args)
    if not p then return end
    local site,started,last=args:match("^(%d+):(%d+):(%d+)$")
    started,last=tonumber(started),tonumber(last)
    if not started or not last then return end
    local key=self.screenplayName..":performance:"..id(p)
    if readData(key)~=started+240 then return end
    local now=os.time()
    if self:performanceSite(p)~=site or now-last>20 or now<last then writeData(key,0);dropObserver(STOPENTERTAIN,self.screenplayName,"stopped",p);return end
    if now-started>=180 then
        local backend=A.native(p)
        local committed=backend and A.transition(backend,id(p),C,"earnRumor",{verified=true,started=started,now=now})
        writeData(key,0)
        dropObserver(STOPENTERTAIN,self.screenplayName,"stopped",p)
        self:message(p,committed and "Your audience revealed a hidden quarry. Mark The Last Round on Naboo in your Journal. Find the musician's set list and follow the lead within one hour." or
            "The intelligence could not be recorded. No existing progress was changed.")
    else createEvent(10000,self.screenplayName,"listen",p,site..":"..started..":"..now) end
end
function VluCantinaIntelligence:stageEntered(owner,r)
    if r.stage==1 then
        local p=getSceneObject(owner);local backend=p and A.native(p);local j=backend and A.load(backend,owner,C)
        if not j or not j.active or j.active.generation~=r.generation or not j.active.rumorKind then return false end
        r.rumorKind=j.active.rumorKind
        self:message(p,"Your lead marks a real rendezvous. Follow the waypoint and prepare for its concealed commander and two escorts.")
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluCantinaIntelligence:enemyTemplate(r,n)
    return n==1 and "vlu_nemesis_commander_5" or "vlu_nemesis_disruption"
end
function VluCantinaIntelligence:decorateEnemy(mob,r,n)
    if n==1 then SceneObject(mob):setCustomObjectName(({"The Silent Broker","Ashen Courier","The Masked Relic Keeper"})[r.rumorKind]) end
end
function VluCantinaIntelligence:pulse(owner,r)
    return self:ready(getSceneObject(owner)) and self:near(getSceneObject(owner),getSceneObject(r.console),600)
end
