-- Temporary field bases. All mutations are serialized on the controller;
-- services reserve finite receipts before native player-bound execution.
dofile("scripts/screenplays/vlu_squad_catalogue.lua")
local Life=dofile("scripts/screenplays/vlu_squad_base_lifecycle.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluSquadBases=ScreenPlay:new{screenplayName="VluSquadBases"}
registerScreenPlay("VluSquadBases",true)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function tierFor(name)
    for _,row in ipairs(VluSquadCatalogue.bases) do if row.id==name then return row end end
end
local function finite(n) return type(n)=="number" and n==n and math.abs(n)<math.huge end
local function integer(n) return finite(n) and n>=0 and n<=9007199254740000 and n==math.floor(n) end
local function identity(s) return type(s)=="string" and #s<=20 and s:match("^[1-9]%d*$")~=nil end
local serviceActions={
    medical="Receive field treatment", resupply="Draw field rations", repair="Repair equipped weapon",
    recon="Sweep for hostile contacts", uplink="Request command support",
}
local moduleOrder={"medical","resupply","repair","recon","barricades","turret","uplink"}
local layout=dofile("scripts/screenplays/vlu_squad_base_layout.lua")
local function place(b,owner,path,east,north,heading)
    local x,y=tonumber(b.siteX)+east,tonumber(b.siteY)+north
    local height=getTerrainHeight(owner,x,y)
    if not finite(height) then return nil end
    local halfAngle=math.rad(heading)/2
    return spawnSceneObject(b.planet,path,x,height,y,0,math.cos(halfAngle),0,math.sin(halfAngle),0)
end
local function secureObject(obj,b)
    SceneObject(obj):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(obj):clearContainerDefaultAllowPermission(permission)
        SceneObject(obj):setContainerDefaultDenyPermission(permission)
    end
    TangibleObject(obj):setPvpStatusBitmask(0)
    TangibleObject(obj):setLuaStringData("vlu_squad_base",b.id)
    TangibleObject(obj):setLuaStringData("vlu_squad_active","0")
end
function VluSquadBases:message(p,text)
    if p~=nil then CreatureObject(p):sendSystemMessage("Squad base: "..text) end
end
function VluSquadBases:load()
    local state=Codec.decode(readStringSharedMemory("VluSquadBases:state"))
    if type(state)~="table" or type(state.bases)~="table" or not integer(state.sequence)
        or state.sequence>1000000000 then return nil end
    local count=0
    for key,b in pairs(state.bases) do
        count=count+1
        if count>Life.maxBases or type(b)~="table" or key~=b.id or not identity(key)
            or not identity(b.owner) or not identity(b.kit) or not tierFor(b.tier)
            or type(b.objects)~="table" or type(b.modules)~="table" or type(b.receipts)~="table"
            or type(b.planet)~="string" or not b.planet:match("^[a-z0-9_]+$")
            or type(b.consent)~="boolean" or not finite(tonumber(b.siteX)) or not finite(tonumber(b.siteY))
            or (b.phase~="constructing" and b.phase~="active" and b.phase~="closing")
            or (b.faction~="neutral" and b.faction~="imperial" and b.faction~="rebel") then return nil end
        for _,field in ipairs({"started","deadline","remaining","sequence","lastAttack"}) do
            if not integer(b[field]) then return nil end
        end
        if b.phase=="active" and not integer(b.expires) then return nil end
        if b.raidNext~=nil or b.raidUntil~=nil then
            if not integer(b.raidNext) or b.raidNext<2 or b.raidNext>5 or not integer(b.raidUntil) then return nil end
        end
        if b.area~=nil and not identity(b.area) then return nil end
        if b.conditions~=nil and type(b.conditions)~="table" then return nil end
        for kind,condition in pairs(b.conditions or {}) do
            if type(kind)~="string" or not integer(condition) then return nil end
        end
        local objectCount=0
        for _,objectId in pairs(b.objects) do
            objectCount=objectCount+1
            if objectCount>32 or not identity(objectId) then return nil end
        end
        for _,axis in ipairs({"x","y","z"}) do
            b[axis]=tonumber(b[axis]);if not finite(b[axis]) then return nil end
        end
    end
    return state
end
function VluSquadBases:save(state)
    local copy={sequence=state.sequence,bases={}}
    for key,b in pairs(state.bases) do
        local row={};for field,value in pairs(b) do row[field]=value end
        for _,axis in ipairs({"x","y","z"}) do
            if not finite(b[axis]) then return false end
            row[axis]=string.format("%.17g",b[axis])
        end
        copy.bases[key]=row
    end
    local text=Codec.encode(copy)
    if not text then return false end
    writeStringSharedMemory("VluSquadBases:state",text)
    return true
end
function VluSquadBases:start()
    -- One invisible serialization anchor for every planet. Never reset state
    -- if start is called twice: doing so could duplicate active reservations.
    if getSceneObject(readData("VluSquadBases:controller"))~=nil then return end
    local anchor=spawnActiveArea("tatooine","object/active_area.iff",0,0,0,1,0)
    if anchor==nil then print("Vlu Squad Leader: ERROR unable to create field-base controller");return end
    assert(self:save(Life:newState()))
    writeData("VluSquadBases:controller",SceneObject(anchor):getObjectID())
    createEvent(2000,self.screenplayName,"tick",anchor,"")
    print("Vlu Squad Leader: field-base controller ready; four tiers and seven module types.")
end
function VluSquadBases:queue(method,args)
    local anchor=getSceneObject(readData("VluSquadBases:controller"))
    if anchor~=nil then createEvent(1,self.screenplayName,method,anchor,args);return true end
    return false
end
function VluSquadBases:playerReady(p,tier,kit,combatConsent)
    if p==nil or kit==nil or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    local inventory=SceneObject(p):getSlottedObject("inventory")
    if ghost==nil or inventory==nil or not CreatureObject(p):hasSkill(tier.skill)
        or not PlayerObject(ghost):canPlaceVluSquadBase()
        or SceneObject(kit):getParentID()~=SceneObject(inventory):getObjectID()
        or SceneObject(kit):getTemplateObjectPath()~=VluSquadCatalogue:product(tier.id)
        or TangibleObject(kit):getLuaStringData("vlu_squad_base_spent")~=""
        or TangibleObject(kit):isBroken() then return false end
    local lease=readScreenPlayData(p,"VluSquadBase","nextDeploy") or ""
    if lease~="" and (not lease:match("^[1-9]%d*$") or #lease>12 or tonumber(lease)>os.time()) then return false end
    return not tier.combat or (combatConsent==true and TangibleObject(p):isOvert()
        and (TangibleObject(p):isImperial() or TangibleObject(p):isRebel()))
end
function VluSquadBases:request(anchor,args)
    local owner,kitId,consent=args:match("^(%d+):(%d+):([01])$")
    if not owner then return end
    local p,kit=getSceneObject(owner),getSceneObject(kitId)
    if p==nil or kit==nil then return end
    local name=SceneObject(kit):getTemplateObjectPath():match("^object/tangible/loot/misc/vlu_squad_base_(%a+)%.iff$")
    local tier=tierFor(name)
    if not tier or not self:playerReady(p,tier,kit,consent=="1") then
        self:message(p,"Choose a legal outdoor site, with the required training and an unused kit. Combat bases require overt faction participation; existing deployment cooldowns still apply.");return
    end
    local state=self:load();if not state then return end
    local zone=SceneObject(p):getZoneName()
    local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    -- Like Scout/Ranger camps, deploy at the player's outdoor location. The
    -- native camping gate has already checked water, cities, camps and lairs.
    -- getSpawnArea is an NPC-spawn search: its no-spawn/collision and 1m-flatness
    -- restrictions reject legal campsites and can return a fallback origin.
    -- The native binding requires creature userdata, not a planet-name string.
    local height=getTerrainHeight(p,x,y)
    if not finite(x) or not finite(y) or not finite(height) then
        self:message(p,"The terrain at this campsite is unavailable. Your kit is unspent.");return
    end
    local point={x,height,y}
    local baseId,reason=Life:reserve(state,{owner=owner,kit=kitId,planet=zone,x=x,y=y,tier=tier.id,
        consent=consent=="1",overt=TangibleObject(p):isOvert(),
        faction=TangibleObject(p):isImperial() and "imperial" or "rebel"},os.time())
    if not baseId then self:message(p,"Another reservation, nearby base or world capacity prevents construction.");return end
    local b=state.bases[baseId];b.z=point[2];b.objects={};b.consent=consent=="1"
    b.siteX=string.format("%.17g",point[1]);b.siteY=string.format("%.17g",point[3])
    if not self:save(state) then return end
    self:message(p,"Construction started: remain within 12 metres, standing and out of combat for "..tier.construction.." seconds. The kit is spent only on successful completion.")
end
function VluSquadBases:constructionValid(b)
    local p,kit=getSceneObject(b.owner),getSceneObject(b.kit)
    if not self:playerReady(p,tierFor(b.tier),kit,b.consent) then return false end
    if SceneObject(p):getZoneName()~=b.planet then return false end
    if b.faction~="neutral" then
        local faction=TangibleObject(p):isImperial() and "imperial" or "rebel"
        if faction~=b.faction then return false end
    end
    return (SceneObject(p):getWorldPositionX()-b.x)^2+(SceneObject(p):getWorldPositionY()-b.y)^2<=144
end
function VluSquadBases:spawnCore(b)
    local x,y=tonumber(b.siteX),tonumber(b.siteY)
    local owner=getSceneObject(b.owner)
    if owner==nil or SceneObject(owner):getZoneName()~=b.planet then return nil end
    local core=spawnSceneObject(b.planet,"object/tangible/furniture/all/vlu_squad_base_core.iff",x,b.z,y,0,0)
    if core==nil then return nil end
    b.objects.core=id(core)
    secureObject(core,b)
    TangibleObject(core):setMaxCondition(tierFor(b.tier).health)
    -- Reserve the physical area before committing, but enable its restrictions
    -- only afterward so native placement revalidation does not reject itself.
    local area=spawnActiveArea(b.planet,"object/active_area.iff",x,b.z,y,20,0)
    if area==nil then return nil end
    b.area=id(area);writeData("VluSquadBases:area:"..b.area,tonumber(b.id))
    for _,section in ipairs(layout.fixtures[b.tier]) do
        for _,fixture in ipairs(section) do
            local key,kind=fixture[1],fixture[2]
            if kind=="faction" then kind=b.faction end
            local obj=place(b,owner,"object/tangible/camp/vlu_squad_"..kind..".iff",fixture[3],fixture[4],fixture[5])
            if obj==nil then return nil end
            b.objects[key]=id(obj)
            secureObject(obj,b)
        end
    end
    return core
end
function VluSquadBases:activateObject(obj,b,core,kind)
    -- TangibleObject() reuses one Lua wrapper. Read the core first, before
    -- binding the module wrapper, or later writes silently target the core.
    local faction=TangibleObject(core):getFaction()
    local tangible=TangibleObject(obj)
    tangible:setLuaStringData("vlu_squad_core",id(core))
    tangible:setLuaStringData("vlu_squad_owner",b.owner)
    tangible:setLuaStringData("vlu_squad_expires",tostring(b.expires))
    if kind then tangible:setLuaStringData("vlu_squad_module",kind) end
    if b.faction~="neutral" then
        tangible:setFaction(faction)
        tangible:setPvpStatusBitmask(ATTACKABLE+OVERT)
    end
    createObserver(DAMAGERECEIVED,self.screenplayName,"damaged",obj)
    createObserver(OBJECTDESTRUCTION,self.screenplayName,"destroyed",obj)
    tangible:setLuaStringData("vlu_squad_active","1")
end
function VluSquadBases:removeObjects(b)
    for sequence=1,b.sequence do deleteData("VluSquadBases:receipt:"..b.id..":"..sequence) end
    local remaining={}
    for name,objectId in pairs(b.objects) do
        local obj=getSceneObject(objectId)
        if obj~=nil then
            -- Do not remove an unrelated object if a stale ID is encountered.
            if TangibleObject(obj):getLuaStringData("vlu_squad_base")~=b.id then
                remaining[name]=objectId
            else
                TangibleObject(obj):setLuaStringData("vlu_squad_active","0")
                SceneObject(obj):destroyObjectFromWorld()
                if SceneObject(obj):getZoneName()~="" then remaining[name]=objectId end
            end
        end
    end
    b.objects=remaining
    -- Active areas are not tangibles. Keep their identity separately and never
    -- release this footprint while one of its world objects remains.
    if next(remaining)==nil and b.area~=nil then
        local area=getSceneObject(b.area)
        if area==nil then
            deleteData("VluSquadBases:area:"..b.area);b.area=nil
        elseif readData("VluSquadBases:area:"..b.area)==tonumber(b.id) and SceneObject(area):getZoneName()==b.planet then
            SceneObject(area):destroyObjectFromWorld()
            if SceneObject(area):getZoneName()=="" then
                deleteData("VluSquadBases:area:"..b.area);b.area=nil
            end
        end
    end
    return next(remaining)==nil and b.area==nil
end
function VluSquadBases:refreshDamage(b)
    b.conditions=b.conditions or {}
    for kind,objectId in pairs(b.objects) do
        local obj=getSceneObject(objectId)
        if obj~=nil then
            local condition=TangibleObject(obj):getConditionDamage()
            if condition>(b.conditions[kind] or 0) then Life:damage(b,os.time()) end
            b.conditions[kind]=condition
        elseif b.modules[kind]=="active" then
            Life:destroyModule(b,kind);Life:damage(b,os.time())
        end
    end
end
function VluSquadBases:tick(anchor)
    local state=self:load()
    if not state then createEvent(2000,self.screenplayName,"tick",anchor,"");return end
    local now=os.time()
    for baseId,b in pairs(state.bases) do
        if b.phase=="constructing" then
            if not self:constructionValid(b) or now>b.deadline then
                Life:close(b,"interrupted",now)
                self:message(getSceneObject(b.owner),"Construction interrupted. Your kit remains unspent.")
            elseif Life:constructionReady(b,b.owner,b.kit,now) then
                -- constructionValid and the durable native commit both recheck
                -- camping admission; never switch back to NPC-spawn policy here.
                local p,kit=getSceneObject(b.owner),getSceneObject(b.kit)
                local height=p~=nil and getTerrainHeight(p,tonumber(b.siteX),tonumber(b.siteY)) or nil
                local clear=finite(height)
                if clear then b.z=height end
                local core=clear and self:spawnCore(b) or nil
                local ghost=p and CreatureObject(p):getPlayerObject()
                local committed=core~=nil and ghost~=nil and PlayerObject(ghost):commitVluSquadBase(kit)
                if committed and Life:activate(b,b.owner,b.kit,now,true) then
                    if b.faction~="neutral" then
                        TangibleObject(core):setFaction(CreatureObject(p):getFaction())
                    end
                    local area=getSceneObject(b.area)
                    ActiveArea(area):setNoBuildArea(true)
                    ActiveArea(area):setNoSpawnArea(true)
                    for _,objectId in pairs(b.objects) do self:activateObject(getSceneObject(objectId),b,core) end
                    self:message(p,"Base established. Plan installations at the tactical map table and check supplies at the manifest crate. The camp closes at expiry or server restart. The kit is now spent; your deployment cooldown remains even if the base is destroyed.")
                else
                    Life:close(b,"failed",now)
                    self:message(p,"Construction could not commit. No active base was created.")
                end
            end
        elseif b.phase=="active" then
            self:refreshDamage(b)
            local core=getSceneObject(b.objects.core)
            if core==nil or TangibleObject(core):getConditionDamage()>=TangibleObject(core):getMaxCondition() then
                Life:close(b,"destroyed",now)
            elseif now>=b.expires then Life:close(b,"expired",now) end
            for token,receipt in pairs(b.receipts) do
                if now>=receipt.expires then
                    local claim=readData("VluSquadBases:receipt:"..baseId..":"..token)
                    Life:settleService(b,token,receipt.recipient,now,claim==1 or claim==3)
                    deleteData("VluSquadBases:receipt:"..baseId..":"..token)
                end
            end
            for kind,status in pairs(b.modules) do
                local module=getSceneObject(b.objects[kind])
                if status=="active" and (module==nil or TangibleObject(module):getConditionDamage()>=TangibleObject(module):getMaxCondition()) then
                    Life:destroyModule(b,kind);Life:damage(b,now)
                end
            end
        end
        if b.phase=="closing" and self:removeObjects(b) then Life:removed(state,baseId) end
    end
    assert(self:save(state))
    createEvent(2000,self.screenplayName,"tick",anchor,"")
end
function VluSquadBases:damaged(obj)
    if obj~=nil then self:queue("recordDamage",TangibleObject(obj):getLuaStringData("vlu_squad_base")) end
    return 0
end
function VluSquadBases:recordDamage(anchor,baseId)
    local state=self:load();if not state then return end
    Life:damage(state.bases[baseId],os.time());assert(self:save(state))
end
function VluSquadBases:destroyed(obj)
    -- Next controller tick observes condition/absence and owns all teardown.
    self:damaged(obj);return 0
end
function VluSquadBases:manage(anchor,args)
    local baseId,owner,action=args:match("^(%d+):(%d+):(%a+)$")
    if not baseId then return end
    local state=self:load();local b=state and state.bases[baseId]
    local p=getSceneObject(owner);local core=b and getSceneObject(b.objects.core)
    if not b or not p or not core or b.owner~=owner or not Life:active(b,os.time())
        or not SceneObject(p):isPlayerCreature() or SceneObject(p):getZoneName()~=b.planet
        or not SceneObject(p):isInRangeWithObject(core,6) then return end
    if action=="status" then
        self:message(p,tierFor(b.tier).name..": "..b.remaining.." supplies remaining; "..
            math.max(0,b.expires-os.time()).." seconds until expiry. Dismantling does not refund the kit or clear its deployment cooldown.")
    elseif action=="modules" then
        local sui=SuiListBox.new(self.screenplayName,"moduleSelected")
        sui.setTitle("Squad Base Modules")
        sui.setPrompt("Choose a module. Installations consume a slot and finite supplies; destroyed modules cannot be replaced. Services require being out of combat and share a one-minute cooldown. Sentries contain only 30 shots.")
        for _,kind in ipairs(moduleOrder) do
            local row=VluSquadCatalogue.modules[kind]
            if not row.combat or b.faction~="neutral" then
                sui.add(row.name.." — "..row.install.." installation supplies"..(row.charge>0 and (", "..row.charge.." per use") or ""),baseId..":"..kind)
            end
        end
        sui.sendTo(p)
    elseif VluSquadCatalogue.modules[action] then
        if not CreatureObject(p):hasSkill(tierFor(b.tier).skill) or CreatureObject(p):isInCombat()
            or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() or CreatureObject(p):isRidingMount() then return end
        if b.faction~="neutral" and (not TangibleObject(p):isOvert() or
            (b.faction=="imperial" and not TangibleObject(p):isImperial()) or
            (b.faction=="rebel" and not TangibleObject(p):isRebel())) then return end
        self:refreshDamage(b)
        local prior=b.remaining
        if not Life:install(b,action,owner,os.time()) then
            self:message(p,"No module installed: insufficient supplies, no free slot, module already installed, or recent damage.");assert(self:save(state));return
        end
        local path=action=="barricades" and "object/tangible/container/drum/vlu_squad_barricade.iff"
            or action=="turret" and "object/installation/turret/vlu_squad_sentry.iff"
            or "object/tangible/furniture/all/vlu_squad_module_"..action..".iff"
        local staged={}
        for _,pos in ipairs(layout.modules[action]) do
            local obj=place(b,p,path,pos[1],pos[2],pos[3])
            if obj==nil then
                for _,pending in ipairs(staged) do SceneObject(pending):destroyObjectFromWorld() end
                b.modules[action]=nil;b.remaining=prior;assert(self:save(state));return
            end
            secureObject(obj,b);staged[#staged+1]=obj
        end
        for n,obj in ipairs(staged) do b.objects[action..(n==1 and "" or tostring(n))]=id(obj) end
        if action=="turret" then TangibleObject(staged[1]):setLuaStringData("vlu_squad_shots","30") end
        assert(self:save(state))
        for _,obj in ipairs(staged) do self:activateObject(obj,b,core,action) end
        local row=VluSquadCatalogue.modules[action]
        self:message(p,row.name.." installed for "..row.install.." supplies."..
            (row.charge>0 and (" Each use costs "..row.charge.." supplies; out of combat, once per minute across squad bases.") or " No replacement or ammunition refill is available."))
    elseif action=="pack" then
        local ghost=CreatureObject(p):getPlayerObject()
        if ghost==nil or not PlayerObject(ghost):isOnline() or CreatureObject(p):isInCombat()
            or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() or CreatureObject(p):isRidingMount() then return end
        -- Recheck condition here as well as observing damage, so an earlier
        -- queued pack request cannot outrun the damage observer callback.
        self:refreshDamage(b)
        if Life:close(b,"pack",os.time(),owner) then
            if self:removeObjects(b) then Life:removed(state,baseId) end
            self:message(p,"Base dismantled. The original deployment cooldown is unchanged; no kit or supplies are refunded.")
        else self:message(p,"Cannot dismantle a base within two minutes of taking damage.") end
        assert(self:save(state))
    end
end
function VluSquadBases:moduleSelected(p,box,event,row)
    if p==nil or box==nil or tonumber(event)~=0 then return end
    local n=tonumber(row);if not integer(n) or n>=#moduleOrder then return end
    local page=LuaSuiBoxPage(box):getSuiPageData();if page==nil then return end
    local data=LuaSuiPageData(page):getStoredData(tostring(n))
    if type(data)~="string" or #data>64 then return end
    local baseId,kind=data:match("^(%d+):(%a+)$")
    if baseId and VluSquadCatalogue.modules[kind] then self:queue("manage",baseId..":"..id(p)..":"..kind) end
end
local function canUseEquipment(b,obj,p)
    if not obj or not p or not Life:active(b,os.time())
        or TangibleObject(obj):getLuaStringData("vlu_squad_active")~="1"
        or TangibleObject(obj):getLuaStringData("vlu_squad_base")~=b.id
        or SceneObject(obj):getZoneName()~=b.planet
        or not SceneObject(p):isPlayerCreature() or CreatureObject(p):isDead()
        or CreatureObject(p):isIncapacitated() or CreatureObject(p):isInCombat() or CreatureObject(p):isRidingMount()
        or SceneObject(p):getParentID()~=0 or SceneObject(p):getZoneName()~=b.planet
        or not SceneObject(p):isInRangeWithObject(obj,6)
        or TangibleObject(obj):getConditionDamage()>=TangibleObject(obj):getMaxCondition() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost==nil or not PlayerObject(ghost):isOnline() then return false end
    if b.faction=="neutral" then
        local owner=getSceneObject(b.owner)
        return not TangibleObject(p):isOvert() and (id(p)==b.owner or
            (owner~=nil and CreatureObject(p):isGroupedWith(owner)))
    end
    return TangibleObject(p):isOvert() and ((b.faction=="imperial" and TangibleObject(p):isImperial())
        or (b.faction=="rebel" and TangibleObject(p):isRebel()))
end
function VluSquadBases:serviceEligible(b,kind,p)
    return b and b.modules[kind]=="active" and canUseEquipment(b,getSceneObject(b.objects[kind]),p)
end

local reports={
    ["object/tangible/camp/vlu_squad_manifest.iff"]={key="manifest",label="Read supply manifest"},
    ["object/tangible/camp/vlu_squad_watch.iff"]={key="watch",label="Check perimeter readiness"},
}
function VluSquadBases:readEquipment(anchor,args)
    local baseId,objectId,playerId=args:match("^(%d+):(%d+):(%d+)$")
    if not baseId then return end
    local state=self:load()
    local b=state and state.bases[baseId]
    local obj,p=getSceneObject(objectId),getSceneObject(playerId)
    local report=obj and reports[SceneObject(obj):getTemplateObjectPath()]
    if not b or not report or b.objects[report.key]~=objectId or not canUseEquipment(b,obj,p) then return end
    if report.key=="manifest" then
        local installed={}
        for _,kind in ipairs(moduleOrder) do
            if b.modules[kind] then
                table.insert(installed,VluSquadCatalogue.modules[kind].name.." ("..b.modules[kind]..")")
            end
        end
        self:message(p,string.format("Quartermaster's manifest: %d supplies. Module slots occupied: %d/%d. %s",
            b.remaining,#installed,tierFor(b.tier).slots,table.concat(installed,", ")))
    else
        local sentry=b.objects.turret and getSceneObject(b.objects.turret)
        local rounds=sentry and TangibleObject(sentry):getLuaStringData("vlu_squad_shots")
        local reading=b.modules.turret or "uninstalled"
        if reading=="active" and rounds then reading=reading.." ("..rounds.." rounds)" end
        self:message(p,"Watch report: sentry "..reading..", barricade perimeter "..(b.modules.barricades or "uninstalled")..".")
    end
end
function VluSquadBases:reserveSupport(anchor,args)
    local baseId,kind,recipient=args:match("^(%d+):(%a+):(%d+)$")
    if not serviceActions[kind] then return end
    local state=self:load();local b=state and state.bases[baseId];local p=getSceneObject(recipient)
    if not self:serviceEligible(b,kind,p) then return end
    local token=Life:reserveService(b,kind,recipient,os.time())
    if not token then self:message(p,"Station exhausted or support already pending.");return end
    assert(self:save(state))
    createEvent(1,self.screenplayName,"receiveSupport",p,baseId..":"..token)
end
function VluSquadBases:receiveSupport(p,args)
    local baseId,token=args:match("^(%d+):(%d+)$");if not token or p==nil then return end
    local state=self:load();local b=state and state.bases[baseId]
    local receipt=b and b.receipts[token];if not receipt or receipt.recipient~=id(p) then return end
    local key="VluSquadBases:receipt:"..baseId..":"..token
    if readData(key)~=0 then return end
    writeData(key,3) -- claimed; errors/partial delivery must never refund twice
    local delivered=false
    local cooldown="VluSquadBases:player:"..id(p)..":nextSupport"
    if Life:serviceReady(b,token,id(p),os.time()) and self:serviceEligible(b,receipt.kind,p)
        and readData(cooldown)<=os.time() then
        local ghost=CreatureObject(p):getPlayerObject()
        delivered=ghost~=nil and PlayerObject(ghost):useVluSquadBaseSupport(getSceneObject(b.objects[receipt.kind]),receipt.kind)
        if delivered then writeData(cooldown,os.time()+60) end
    end
    writeData(key,delivered and 1 or 2)
    self:queue("settleSupport",baseId..":"..token..":"..id(p))
    self:message(p,delivered and "Support delivered. One use per minute across all squad bases."
        or "No support delivered. Check injury, range, faction status and the one-minute cooldown; the reserved supplies will be returned.")
end
function VluSquadBases:settleSupport(anchor,args)
    local baseId,token,recipient=args:match("^(%d+):(%d+):(%d+)$");if not token then return end
    local state=self:load();local b=state and state.bases[baseId];if not b then return end
    local key="VluSquadBases:receipt:"..baseId..":"..token;local claim=readData(key)
    if claim~=1 and claim~=2 then return end
    if Life:settleService(b,token,recipient,os.time(),claim==1) then assert(self:save(state));deleteData(key) end
end
VluSquadBaseKitMenu={}
function VluSquadBaseKitMenu:fillObjectMenuResponse(obj,menu,p)
    if obj==nil then return end
    local name=SceneObject(obj):getTemplateObjectPath():match("^object/tangible/loot/misc/vlu_squad_base_(%a+)%.iff$")
    local tier=tierFor(name)
    if tier then
        LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,tier.combat
            and "Construct combat base (overt faction participation)" or "Construct neutral squad camp")
    end
end
function VluSquadBaseKitMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and (n==20 or n==21) then
        local name=SceneObject(obj):getTemplateObjectPath():match("^object/tangible/loot/misc/vlu_squad_base_(%a+)%.iff$")
        local tier=tierFor(name)
        if not tier then return 0 end
        -- Default Use works for every kit, like a Scout camp. Combat kit menus
        -- state the overt requirement; native and controller consent gates stay.
        -- Keep legacy menu21 working for already-open client radial menus.
        if not VluSquadBases:queue("request",id(p)..":"..id(obj)..":"..(tier.combat and "1" or "0")) then
            VluSquadBases:message(p,"Field-base deployment is unavailable. Your kit is unspent.")
        end
    end
    return 0
end
VluSquadBaseCoreMenu={}
function VluSquadBaseCoreMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Review tactical map")
    LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Dismantle base (no refund)")
    LuaObjectMenuResponse(menu):addRadialMenuItem(22,3,"Manage squad base modules")
end
function VluSquadBaseCoreMenu:handleObjectMenuSelect(obj,p,n)
    local actions={[20]="status",[21]="pack",[22]="modules"}
    if obj~=nil and p~=nil and actions[n] then
        local baseId=TangibleObject(obj):getLuaStringData("vlu_squad_base")
        VluSquadBases:queue("manage",baseId..":"..id(p)..":"..actions[n])
    end
    return 0
end
VluSquadBaseServiceMenu={}
function VluSquadBaseServiceMenu:fillObjectMenuResponse(obj,menu,p)
    ParkRewards:baseMenu(obj,menu)
    if not obj then return end
    local report=reports[SceneObject(obj):getTemplateObjectPath()]
    if report then
        if p and report.key=="manifest" and TangibleObject(obj):getLuaStringData("vlu_squad_active")=="1" and (readScreenPlayData(p,"FieldFreight","destination") or "")~="" then
            LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Seal headquarters freight")
        end
        LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,report.label)
        return
    end
    local kind=TangibleObject(obj):getLuaStringData("vlu_squad_module")
    if serviceActions[kind] then
        local charge=VluSquadCatalogue.modules[kind].charge
        LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,serviceActions[kind].." ("..charge.." supplies)")
    end
end
VluSquadBaseInertMenu={}
function VluSquadBaseInertMenu:fillObjectMenuResponse(obj,menu,p) end
function VluSquadBaseInertMenu:handleObjectMenuSelect(obj,p,n) return 0 end
function VluSquadBaseServiceMenu:handleObjectMenuSelect(obj,p,n)
    if ParkRewards:baseSelect(obj,p,n) then return 0 end
    if obj and p and n==21 then
        VluSquadBases:queue("sealFreight",TangibleObject(obj):getLuaStringData("vlu_squad_base")..":"..id(obj)..":"..id(p))
    end
    if obj~=nil and p~=nil and n==20 then
        local baseId=TangibleObject(obj):getLuaStringData("vlu_squad_base")
        if reports[SceneObject(obj):getTemplateObjectPath()] then
            VluSquadBases:queue("readEquipment",baseId..":"..id(obj)..":"..id(p))
        else
            local kind=TangibleObject(obj):getLuaStringData("vlu_squad_module")
            if serviceActions[kind] then VluSquadBases:queue("reserveSupport",baseId..":"..kind..":"..id(p)) end
        end
    end
    return 0
end

function VluSquadBases:sealFreight(anchor,args)
    local base,station,courier=args:match("^(%d+):(%d+):(%d+)$")
    local state=self:load()
    local b=state and state.bases[base]
    local obj,p=getSceneObject(station),getSceneObject(courier)
    if b and b.faction~="neutral" and b.objects.manifest==station and canUseEquipment(b,obj,p) then
        FieldStories:seal(p,b.faction)
    end
end

local raid={
    {"dish","combat_bountyhunter_novice","Bounty Hunter","Jam tracking array"},
    {"cipher","combat_smuggler_novice","Smuggler","Slice access panel"},
    {"scanner","outdoors_bio_engineer_novice","Bio-Engineer","Spoof biometric reader"},
    {"regulator","combat_commando_novice","Commando","Switch shield regulator"},
    {"override","outdoors_squadleader_novice","Squad Leader","Order command overload"},
}
FieldRaidMenu={}
function FieldRaidMenu:fillObjectMenuResponse(obj,menu,p)
    for _,step in ipairs(raid) do
        if SceneObject(obj):getTemplateObjectPath()=="object/tangible/camp/vlu_squad_"..step[1]..".iff" then
            LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,step[4])
            return
        end
    end
end
function FieldRaidMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and n==20 then
        VluSquadBases:queue("raidStation",TangibleObject(obj):getLuaStringData("vlu_squad_base")..":"..id(obj)..":"..id(p))
    end
    return 0
end
function VluSquadBases:raidStation(anchor,args)
    local base,station,raider=args:match("^(%d+):(%d+):(%d+)$")
    if not base then return end
    local state=self:load()
    local b=state and state.bases[base]
    local obj,p=getSceneObject(station),getSceneObject(raider)
    local now=os.time()
    if not b or not Life:active(b,now) or not tierFor(b.tier).combat or not obj or not p
        or not SceneObject(p):isPlayerCreature() or not TangibleObject(p):isOvert()
        or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated()
        or SceneObject(p):getParentID()~=0 or SceneObject(p):getZoneName()~=b.planet
        or SceneObject(obj):getZoneName()~=b.planet or not SceneObject(p):isInRangeWithObject(obj,6)
        or TangibleObject(obj):getLuaStringData("vlu_squad_base")~=base
        or TangibleObject(obj):getConditionDamage()>=TangibleObject(obj):getMaxCondition() then return end
    local enemy=(b.faction=="imperial" and TangibleObject(p):isRebel()) or (b.faction=="rebel" and TangibleObject(p):isImperial())
    if not enemy then return self:message(p,"Only overt enemies can operate these raid stations.") end
    local index=(b.raidUntil or 0)>now and b.raidNext or 1
    local step=raid[index]
    if b.objects[step[1]]~=station or not CreatureObject(p):hasSkill(step[2]) then
        return self:message(p,"Next raid objective: "..step[3].." - "..step[4]..".")
    end
    Life:damage(b,now)
    local alert
    if index==#raid then
        Life:close(b,"destroyed",now)
        alert="Command overload confirmed. The field base is being dismantled."
    else
        b.raidNext=index+1
        b.raidUntil=now+180
        alert=step[4].." complete. Next: "..raid[index+1][3].." - "..raid[index+1][4].." within three minutes."
    end
    assert(self:save(state))
    self:message(p,alert)
    self:message(getSceneObject(b.owner),"Perimeter alarm! "..alert)
end
