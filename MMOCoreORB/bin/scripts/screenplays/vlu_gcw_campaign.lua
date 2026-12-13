local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
local Policy=dofile('scripts/screenplays/vlu_gcw_campaign_policy.lua')
local Schema=dofile('scripts/screenplays/vlu_campaign_schema.lua')
VluGcwCampaign=ScreenPlay:new{screenplayName='VluGcwCampaign'}
registerScreenPlay('VluGcwCampaign',true)
local sites={
    communications={-2750,3760}, shield={-2450,4110}, depot={-2100,3760}, camp={-2450,3410},
}
-- Actual Talus terrain surveyed at 1m spacing over each complete footprint.
-- Keep deterministic sites outside the battlefield no-spawn region; never
-- randomly relocate an assembly onto the neighbouring steep slopes.
local camps={imperial_camp={-2840,3200},rebel_camp={-2150,3290}}
local names={camp='Forward Supply Post',communications='Communications',shield='Shield Generator',
    depot='Supply Depot',imperial_camp='Imperial Forward Camp',rebel_camp='Rebel Forward Camp'}
local equipment = {
    communications = {'field_radio', 'Long-range Field Radio', 'Retune the Relay'},
    shield = {'shield_generator', 'Deflector Shield Generator', 'Reroute Shield Power'},
    depot = {'munitions_chest', 'Depot Munitions Chest', 'Seize the Munitions'},
    camp = {'ration_crate', 'Forward Ration Cache', 'Secure the Supplies'},
    imperial_camp = {'map_table', 'Imperial Command Map'},
    rebel_camp = {'map_table', 'Rebel Field Map'},
}
-- Four pickets inside each surveyed camp footprint, clear of tents and supplies.
local guardPosts = {{-19,9,-45},{19,9,45},{-20,-3,-90},{20,-3,90}}
local function home(site,side) return site==side..'_camp' end
local factions={'imperial','rebel'}
local function id(p) return string.format('%d',SceneObject(p):getObjectID()) end
local function faction(p)
    if TangibleObject(p):isImperial() then return 'imperial' end
    if TangibleObject(p):isRebel() then return 'rebel' end
end
local function other(f) return f=='imperial' and 'rebel' or 'imperial' end
local function size(t) local n=0;for _ in pairs(t) do n=n+1 end;return n end
function VluGcwCampaign:message(p,text) CreatureObject(p):sendSystemMessage('Talus campaign: '..text) end
function VluGcwCampaign:ready(p,allowMounted)
    if p==nil or not SceneObject(p):isPlayerCreature() or SceneObject(p):getZoneName()~='talus'
        or SceneObject(p):getParentID()~=0 or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated()
        or (not allowMounted and CreatureObject(p):isRidingMount()) or not CreatureObject(p):isOvert() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and faction(p)~=nil
end
function VluGcwCampaign:load(p)
    local text,account=readVluCampaignJournal(p)
    if text==nil then return nil end
    if text=='' then return nil,text,account end
    local state=Codec.decode(text)
    if not Schema.valid(state,account) then return nil end
    return state,text,account
end
function VluGcwCampaign:save(p,old,state,points,side)
    local encoded=Codec.encode(state)
    return encoded~=nil and commitVluCampaignJournal(p,old,encoded,points or 0,side or 'world')
end
function VluGcwCampaign:progress(p)
    local state=self:load(p)
    if not state or type(state.total)~='number' then return 0 end
    return state.total
end
function VluGcwCampaign:finales(p)
    local state=self:load(p);return state and state.finales or 0
end
function VluGcwCampaign:waypoints(p)
    if not p or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then return false end
    local locations={}
    for _,name in ipairs({'imperial_camp','rebel_camp','camp','communications','shield','depot'}) do
        local obj=getSceneObject(readData('VluCampaign:object:'..name))
        if not obj then self:message(p,'The campaign positions are unavailable; your existing waypoints were preserved.');return false end
        locations[#locations+1]={name=name,x=SceneObject(obj):getWorldPositionX(),y=SceneObject(obj):getWorldPositionY()}
    end
    for _,location in ipairs(locations) do
        local key='waypoint_'..location.name
        local old=tonumber(readScreenPlayData(p,'VluGcwCampaignNavigation',key))
        local waypoint=PlayerObject(ghost):addWaypoint('talus',names[location.name],
            'GCW campaign objective',location.x,location.y,WAYPOINTBLUE,true,true,0)
        if not waypoint or waypoint==0 then self:message(p,'A waypoint could not be added. Please try again.');return false end
        writeScreenPlayData(p,'VluGcwCampaignNavigation',key,tostring(waypoint))
        if old and old~=waypoint then PlayerObject(ghost):removeWaypoint(old,true) end
    end
    self:message(p,'Six campaign waypoints updated: both Forward Camps and all four objectives. Refresh them here after a restart.')
    return true
end
function VluGcwCampaign:enlist(p)
    if not self:ready(p) then return nil end
    local state,text,account=self:load(p);if text==nil then return nil end
    local now=os.time();local side=faction(p)
    if not state then state={version=1,account=account,faction=side,joinedAt=now-86400,
        total=0,finales=0,day=math.floor(now/86400),points=0,lastSequence=0} end
    if state.account~=account then return nil end
    if state.faction~=side then
        state.faction=side;state.joinedAt=now;state.contract=nil
        if not self:save(p,text,state,0,side) then return nil end
        self:message(p,'Changing campaign sides starts a 24-hour reward lock. Permanent rewards remain yours.')
        return nil
    end
    if text=='' and not self:save(p,text,state,0,side) then return nil end
    if now-state.joinedAt<86400 then return nil end
    writeData('VluCampaign:active:'..id(p),now+1200)
    self:claim(p)
    return state
end
function VluGcwCampaign:participant(p)
    if not self:ready(p) or readData('VluCampaign:active:'..id(p))<os.time() then return nil end
    local state=self:load(p)
    if not state or state.faction~=faction(p) or os.time()-state.joinedAt<86400 then return nil end
    if CreatureObject(p):isInCombat() then writeData('VluCampaign:active:'..id(p),os.time()+1200) end
    return state
end
function VluGcwCampaign:start()
    if not isZoneEnabled('talus') then return end
    if getSceneObject(readData('VluCampaign:anchor'))~=nil then return end
    local world,old=self:load(nil);if old==nil then error('Campaign journal unavailable or malformed');return end
    local now=os.time()
    if not world then
        world={version=1,epoch=now,season=1,sequence=0,scores={imperial=0,rebel=0},
            objectives={},supplies={imperial=0,rebel=0},outbox={},history={},contracts={},defense={},nextConvoy=now+60}
    end
    -- Runtime actors are deliberately nonpersistent. Restart cancels unfinished
    -- convoys/assaults without charging anyone; completed reward outbox survives.
    world.actors={};world.capture={};world.nextTick=now;world.boss=nil
    if not self:save(nil,old,world) then createEvent(10000,self.screenplayName,'start',nil,'');return end
    local created={}
    local locations={};for name,point in pairs(sites) do locations[name]=point end
    for name,point in pairs(camps) do locations[name]=point end
    for name,point in pairs(locations) do
        local safe
        if camps[name] then
            -- A clear console point alone does not clear its surroundings.
            -- Native area selection checks a 50m collision sphere, a 35m
            -- no-build margin and <=8m height variation across this footprint.
            safe=getSpawnArea('talus',point[1],point[2],0,0,30,8,false)
        else
            safe=getSpawnPoint('talus',point[1],point[2],0,20,false)
        end
        if type(safe)~='table' or #safe~=3 or (safe[1]==0 and safe[2]==0 and safe[3]==0)
            or getCityRegionAt('talus',safe[1],safe[3])~=nil then
            for _,obj in ipairs(created) do SceneObject(obj):destroyObjectFromWorld() end
            error('Campaign safe placement failed: '..name);return
        end
        -- Native safe-point checks use a 20m collision sphere. Resolve the
        -- entire spaced assembly before spawning any of its own geometry.
        -- Otherwise a tent rejects its neighbouring banner/tool chest.
        local planned={}
        if camps[name] then
            local banner=name=='imperial_camp' and 'bestine_quest_imp_banner' or 'frn_all_banner_rebel'
            local props={
                {'object/static/structure/general/camp_tent_s01.iff',-12,-14},
                {'object/static/structure/general/camp_tent_s01.iff',12,-14},
                {'object/tangible/furniture/all/'..banner..'.iff',-9,0},
                {'object/tangible/furniture/all/frn_all_toolchest_med_s01.iff',9,0},
            }
            for _,prop in ipairs(props) do
                local at=getSpawnPoint('talus',safe[1]+prop[2],safe[3]+prop[3],0,0,false)
                if type(at)~='table' or #at~=3 or getCityRegionAt('talus',at[1],at[3])~=nil then
                    for _,previous in ipairs(created) do SceneObject(previous):destroyObjectFromWorld() end
                    error('Campaign camp prop placement failed: '..name);return
                end
                planned[#planned+1]={template=prop[1],at=at}
            end
        end
        local fieldObject = equipment[name]
        local obj=spawnSceneObject('talus','object/tangible/furniture/all/vlu_campaign_'..fieldObject[1]..'.iff',safe[1],safe[2],safe[3],0,0)
        if obj==nil then
            for _,previous in ipairs(created) do SceneObject(previous):destroyObjectFromWorld() end
            error('Campaign equipment spawn failed: '..name);return
        end
        created[#created+1]=obj
        SceneObject(obj):setCustomObjectName(fieldObject[2])
        writeStringSharedMemory('VluCampaign:site:'..id(obj),name)
        writeData('VluCampaign:object:'..name,SceneObject(obj):getObjectID())
        if camps[name] then
            for _,prop in ipairs(planned) do
                local at=prop.at
                local decoration=spawnSceneObject('talus',prop.template,at[1],at[2],at[3],0,0)
                if not decoration then
                    for _,previous in ipairs(created) do SceneObject(previous):destroyObjectFromWorld() end
                    error('Campaign camp prop placement failed: '..name);return
                end
                created[#created+1]=decoration
                SceneObject(decoration):setCustomObjectName(names[name]..' Equipment')
            end
            print(string.format('Vlu GCW camp ready: %s at %.1f, %.1f; four props and command map.',name,safe[1],safe[3]))
        end
    end
    local anchor=getSceneObject(readData('VluCampaign:object:camp'))
    writeData('VluCampaign:anchor',SceneObject(anchor):getObjectID())
    for name in pairs(camps) do
        local map = getSceneObject(readData('VluCampaign:object:'..name))
        for post = 1, #guardPosts do self:postGuard(map, tostring(post)) end
    end
    createEvent(10000,self.screenplayName,'tick',anchor,'')
    print('Vlu GCW campaign: four field objectives and durable journal ready.')
    print('Vlu GCW campaign: both Forward Camps and four field objectives ready.')
end
function VluGcwCampaign:postGuard(map, index)
    if not map then return end
    local site = readStringSharedMemory('VluCampaign:site:'..id(map))
    local post = guardPosts[tonumber(index)]
    if not camps[site] or not post or readData('VluCampaign:object:'..site) ~= SceneObject(map):getObjectID() then return end
    local x = SceneObject(map):getWorldPositionX() + post[1]
    local y = SceneObject(map):getWorldPositionY() + post[2]
    local side = site == 'imperial_camp' and 'imperial' or 'rebel'
    local guard = spawnMobile('talus', 'vlu_campaign_'..side..'_guard', 300, x, getTerrainHeight(map,x,y), y, post[3], 0)
    if not guard then createEvent(30000, self.screenplayName, 'postGuard', map, index) end
end
function VluGcwCampaign:award(world,players,side,kind,base)
    if size(world.outbox)>=1000 then return false end
    world.sequence=world.sequence+1
    local seq=tostring(world.sequence);local recipients={}
    local comeback=Policy.comeback(world.scores,side)
    local points=base
    if comeback and (kind=='defend' or kind=='ambush' or kind=='sabotage') then points=math.floor(base*1.5) end
    for _,p in ipairs(players) do
        local participant=self:participant(p)
        if participant and participant.faction==side then
            recipients[participant.account]={character=id(p),faction=side,points=points,kind=kind}
        end
    end
    if next(recipients) then
        world.outbox[seq]={at=os.time(),recipients=recipients}
        world.scores[side]=math.min(2000000000,world.scores[side]+points)
    end
    return true
end
-- Destruction observers run while the actor is locked, before native peace
-- clears healing threat. Snapshot identities only; settle on the world anchor.
function VluGcwCampaign:actorDestroyed(npc)
    if not npc then return 1 end
    local actors=CreatureObject(npc):getDamageDealerList() or {}
    for _,p in ipairs(CreatureObject(npc):getHealingThreatList() or {}) do actors[#actors+1]=p end
    local identities={}
    for _,p in ipairs(actors) do
        if p and not SceneObject(p):isPlayerCreature() then p=CreatureObject(p):getOwner() end
        if p and SceneObject(p):isPlayerCreature() and SceneObject(p):isInRangeWithObject(npc,200)
            and size(identities)<2000 then identities[id(p)]=true end
    end
    local encoded=Codec.encode(identities)
    if encoded then writeStringSharedMemory('VluCampaign:death:'..id(npc),encoded) end
    return 1
end
function VluGcwCampaign:deathParticipants(actorId)
    local identities=Codec.decode(readStringSharedMemory('VluCampaign:death:'..actorId))
    if type(identities)~='table' then return nil end
    local players={}
    for playerId in pairs(identities) do
        local p=getSceneObject(playerId);if p then players[#players+1]=p end
    end
    return players
end
function VluGcwCampaign:claim(p)
    if not self:ready(p) then return end
    local world=self:load(nil);local account,old=self:load(p)
    if not world or not account then return end
    local ordered={};for seq in pairs(world.outbox) do ordered[#ordered+1]=tonumber(seq) end;table.sort(ordered)
    for _,sequence in ipairs(ordered) do
        local entry=world.outbox[tostring(sequence)];local reward=entry.recipients[account.account]
        if reward and reward.faction==faction(p) then
            if sequence>account.lastSequence then
                local now=os.time();local day=math.floor(now/86400)
                if account.day>day or now-account.joinedAt<86400 then return end
                if account.day<day then account.day=day;account.points=0 end
                local points=math.min(reward.points,math.max(0,2000-account.points))
                account.points=account.points+points;account.total=math.min(2000000000,account.total+points)
                account.lastSequence=sequence
                if reward.kind=='finale' then account.finales=(account.finales or 0)+1 end
                if not self:save(p,old,account,points,faction(p)) then return end
                if reward.kind=='support' then
                    local camp=getSceneObject(readData('VluCampaign:object:camp'))
                    local staging=getSceneObject(readData('VluCampaign:object:'..faction(p)..'_camp'))
                    if (camp and SceneObject(p):isInRangeWithObject(camp,8)) or
                        (staging and SceneObject(p):isInRangeWithObject(staging,8)) then
                        for _,pool in ipairs({0,3,6}) do CreatureObject(p):healDamage(5000,pool) end
                    end
                end
                self:message(p,'Earned '..points..' campaign points and '..(points*50)..' GCW currency. Career total: '..account.total..'.')
                account,old=self:load(p);if not account then return end
            end
            local anchor=getSceneObject(readData('VluCampaign:anchor'))
            if anchor then createEvent(1,self.screenplayName,'acknowledge',anchor,account.account..':'..sequence) end
        end
    end
end
function VluGcwCampaign:acknowledge(anchor,args)
    local account,seq=args:match('^(%d+):(%d+)$');if not account then return end
    local world,old=self:load(nil);if not world or not world.outbox[seq] then return end
    -- Only a completed native account checkpoint queues this callback.
    world.outbox[seq].recipients[account]=nil
    if not next(world.outbox[seq].recipients) then world.outbox[seq]=nil end
    self:save(nil,old,world)
end
function VluGcwCampaign:tick(anchor)
    if anchor==nil or SceneObject(anchor):getObjectID()~=readData('VluCampaign:anchor') then return end
    local world,old=self:load(nil);if not world then return end
    local now=os.time();if world.nextTick>now then return end
    world.nextTick=now+10
    for key,contract in pairs(world.contracts) do
        if contract.nextAllowed<=now and contract.expires<now then world.contracts[key]=nil end
    end
    for key,expires in pairs(world.defense) do if expires<=now then world.defense[key]=nil end end
    local effects={created={},destroy={},forget={},messages={}}
    local season=Policy.season(now,world.epoch)
    if not season then createEvent(10000,self.screenplayName,'tick',anchor,'');return end
    if season.id~=world.season then
        world.history[tostring(world.season)]={imperial=world.scores.imperial,rebel=world.scores.rebel}
        -- Last twelve seasons retained; lifetime character/guild data untouched.
        for key in pairs(world.history) do if tonumber(key)<season.id-12 then world.history[key]=nil end end
        world.season=season.id;world.scores={imperial=0,rebel=0};world.objectives={};world.supplies={imperial=0,rebel=0}
        world.capture={}
        if world.boss then
            local previous=getSceneObject(world.boss.id)
            if previous then effects.destroy[#effects.destroy+1]=previous end
            effects.forget[#effects.forget+1]=world.boss.id
            world.boss=nil
        end
    end
    for name in pairs(sites) do
        local console=getSceneObject(readData('VluCampaign:object:'..name))
        if console then
            local players=SceneObject(console):getPlayersInRange(25) or {};local sides={imperial={},rebel={}}
            local seen={};local presence={imperial=0,rebel=0}
            for _,p in ipairs(players) do
                -- Contesting does not require accepting an order or earning
                -- rewards. An enemy cannot be ignored for skipping our menu.
                if self:ready(p,true) then presence[faction(p)]=presence[faction(p)]+1 end
                local participant=self:participant(p)
                if participant and not seen[participant.account] and readData('VluCampaign:order:'..id(p))>=now then
                    seen[participant.account]=true;table.insert(sides[participant.faction],p)
                end
            end
            for _,side in ipairs(factions) do
                local duration=Policy.captureSeconds(#sides[side],presence[other(side)])
                local key=name..':'..side
                if duration and world.objectives[name]~=side then
                    world.capture[key]=(world.capture[key] or 0)+10
                    if world.capture[key]%30==0 and world.capture[key]<duration then
                        for _,p in ipairs(sides[side]) do effects.messages[#effects.messages+1]={p,
                            names[name]..': '..world.capture[key]..' / '..duration..' seconds. Stay within 25m.'} end
                    end
                    if world.capture[key]>=duration and self:award(world,sides[side],side,'capture',100) then
                        local previous=world.objectives[name]
                        world.objectives[name]=side;world.capture[key]=0
                        if name=='shield' and previous==other(side) then self:completeContracts(world,sides[side],side,'sabotage') end
                        for _,p in ipairs(sides[side]) do effects.messages[#effects.messages+1]={p,'Your faction captured '..names[name]..'.'} end
                    end
                else
                    if (world.capture[key] or 0)>0 and presence[other(side)]>0 then
                        for _,p in ipairs(sides[side]) do effects.messages[#effects.messages+1]={p,names[name]..' is contested. Clear the enemy to restart capture.'} end
                    end
                    world.capture[key]=0
                end
                if #sides[side]>0 and presence[other(side)]>0 and world.objectives[name]==side and (world.defense[key] or 0)<=now then
                    local defenders={}
                    for _,p in ipairs(sides[side]) do if CreatureObject(p):isInCombat() then defenders[#defenders+1]=p end end
                    if #defenders>0 and self:award(world,defenders,side,'defend',50) then world.defense[key]=now+600 end
                end
            end
        end
    end
    self:convoys(world,now,effects)
    self:assault(world,now,effects)
    if self:save(nil,old,world) then
        for _,entry in ipairs(effects.messages) do self:message(entry[1],entry[2]) end
        for _,obj in ipairs(effects.destroy) do SceneObject(obj):destroyObjectFromWorld() end
        for _,actorId in ipairs(effects.forget) do deleteStringSharedMemory('VluCampaign:death:'..actorId) end
        for _,entry in pairs(world.outbox) do
            for _,reward in pairs(entry.recipients) do
                local p=getSceneObject(reward.character)
                if self:ready(p) then createEvent(1,self.screenplayName,'claim',p,'') end
            end
        end
    else
        for _,obj in ipairs(effects.created) do SceneObject(obj):destroyObjectFromWorld() end
    end
    createEvent(10000,self.screenplayName,'tick',anchor,'')
end
function VluGcwCampaign:near(obj,side,range)
    local result={}
    for _,p in ipairs(SceneObject(obj):getPlayersInRange(range) or {}) do
        if self:participant(p) and faction(p)==side then result[#result+1]=p end
    end;return result
end
function VluGcwCampaign:convoys(world,now,effects)
    if now>=world.nextConvoy then
        world.nextConvoy=now+1800
        for _,side in ipairs(factions) do
            local origin=getSceneObject(readData('VluCampaign:object:'..side..'_camp'))
            if origin and not world.actors[side] and #self:near(origin,side,600)>0 then
                local point=getSpawnPoint('talus',SceneObject(origin):getWorldPositionX(),SceneObject(origin):getWorldPositionY(),10,30,false)
                if type(point)=='table' and #point==3 then
                    local npc=spawnMobile('talus','vlu_campaign_'..side..'_courier',0,point[1],point[2],point[3],0,0)
                    if npc then
                        effects.created[#effects.created+1]=npc
                        createObserver(OBJECTDESTRUCTION,self.screenplayName,'actorDestroyed',npc)
                        world.actors[side]={id=id(npc),expires=now+1200,escorts={}}
                        local goal=getSceneObject(readData('VluCampaign:object:depot'))
                        if goal then
                            AiAgent(npc):stopWaiting()
                            AiAgent(npc):setWait(0)
                            AiAgent(npc):setNextPosition(SceneObject(goal):getWorldPositionX(),SceneObject(goal):getWorldPositionZ(),SceneObject(goal):getWorldPositionY(),0)
                            AiAgent(npc):executeBehavior()
                        end
                    end
                end
            end
        end
    end
    for side,actor in pairs(world.actors) do
        local npc=getSceneObject(actor.id);local goal=getSceneObject(readData('VluCampaign:object:depot'))
        local finished=false
        local attackers=self:deathParticipants(actor.id)
        if attackers then
            finished=self:award(world,attackers,other(side),'ambush',100)
            if finished then self:completeContracts(world,attackers,other(side),'officer') end
        elseif npc==nil then finished=true
        elseif CreatureObject(npc):isDead() then finished=false -- destruction snapshot may still be publishing
        elseif now>=actor.expires then finished=true
        else
            -- Resume a route exhausted by combat/leashing without growing the
            -- patrol queue every tick or replacing an active combat target.
            if goal and not CreatureObject(npc):isInCombat() and AiAgent(npc):getPatrolPointsSize()==0 then
                AiAgent(npc):stopWaiting();AiAgent(npc):setWait(0)
                AiAgent(npc):setNextPosition(SceneObject(goal):getWorldPositionX(),SceneObject(goal):getWorldPositionZ(),SceneObject(goal):getWorldPositionY(),0)
                AiAgent(npc):executeBehavior()
            end
            for _,p in ipairs(self:near(npc,side,60)) do
                local a=self:participant(p);actor.escorts[a.account]=(actor.escorts[a.account] or 0)+10
            end
            if goal and SceneObject(npc):isInRangeWithObject(goal,12) then
                local eligible={}
                for _,p in ipairs(self:near(npc,side,60)) do
                    local a=self:participant(p)
                    if (actor.escorts[a.account] or 0)>=60 then eligible[#eligible+1]=p end
                end
                if self:award(world,eligible,side,'escort',100) then
                    world.supplies[side]=math.min(3,world.supplies[side]+1);finished=true
                end
            end
        end
        if finished then
            if npc then effects.destroy[#effects.destroy+1]=npc end
            effects.forget[#effects.forget+1]=actor.id
            world.actors[side]=nil
        end
    end
end
function VluGcwCampaign:assault(world,now,effects)
    if world.boss then
        local npc=getSceneObject(world.boss.id)
        local players=self:deathParticipants(world.boss.id)
        if players then
            if not self:award(world,players,world.boss.side,'finale',250) then return end
            world.finaleCompleted=world.season
        end
        if players or not npc or now>=world.boss.expires then
            effects.forget[#effects.forget+1]=world.boss.id
            if npc then effects.destroy[#effects.destroy+1]=npc end;world.boss=nil
        end
        return
    end
    if world.finaleCompleted==world.season then return end
    for _,side in ipairs(factions) do
        if Policy.assaultOpen(world,side,now,world.epoch) then
            local console=getSceneObject(readData('VluCampaign:object:shield'))
            if console and #self:near(console,side,150)>0 then
                local point=getSpawnPoint('talus',sites.shield[1],sites.shield[2],30,60,false)
                if type(point)=='table' and #point==3 then
                    local npc=spawnMobile('talus','vlu_campaign_'..other(side)..'_marshal',0,point[1],point[2],point[3],0,0)
                    if npc then
                        createObserver(OBJECTDESTRUCTION,self.screenplayName,'actorDestroyed',npc)
                        effects.created[#effects.created+1]=npc;world.boss={id=id(npc),side=side,expires=now+1800};return
                    end
                end
            end
        end
    end
end
function VluGcwCampaign:interact(p,args)
    local objectId,action=args:match('^(%d+):(%a+)$');local console=objectId and getSceneObject(objectId)
    if not console or not p or not SceneObject(p):isPlayerCreature() then return end
    if SceneObject(p):getZoneName()~=SceneObject(console):getZoneName() or
        SceneObject(p):getParentID()~=SceneObject(console):getParentID() or
        not SceneObject(p):isInRangeWithObject(console,8) then self:message(p,'Move within 8m of the field equipment.');return end
    local site=readStringSharedMemory('VluCampaign:site:'..objectId)
    if not sites[site] and not camps[site] then return end
    if action=='navigate' then self:waypoints(p);return end
    if not self:ready(p) then self:message(p,'Campaign participation requires an overt Imperial or Rebel, alive, outdoors on Talus and dismounted.');return end
    if camps[site] and not home(site,faction(p)) then self:message(p,'This is the opposing faction\'s Forward Camp. Report to your own command map or a battlefield objective.');return end
    local participant=self:enlist(p);if not participant then self:message(p,'Unable to enlist. Check faction, combat readiness, or faction-change reward lock.');return end
    if action=='capture' then
        if camps[site] then self:message(p,'Forward Camps are staging areas. Secure the radio, generator, munitions chest or ration cache.');return end
        local world=self:load(nil)
        writeData('VluCampaign:order:'..id(p),os.time()+600)
        if world and world.objectives[site]==faction(p) then self:message(p,'Your faction already controls '..names[site]..'. Your defense order is active for 10 minutes.');return end
        self:message(p,'Capture order accepted for 10 minutes. Stay within 25m, overt and dismounted. Solo capture takes 180 uncontested seconds; no repeated clicks are needed. Enemy presence or leaving the area resets progress.')
    elseif action=='enlist' then
        self:waypoints(p)
        self:message(p,'Enlisted. Use the equipment at an objective once, and remain within 25m. Forward Camps are not capturable.')
    elseif action=='status' then
        local world=self:load(nil);if not world then return end
        self:message(p,'Season '..world.season..': Imperial '..world.scores.imperial..', Rebel '..world.scores.rebel..
            '. Career points '..participant.total..'. Objectives: communications (-2750,3760), shield (-2450,4110), depot (-2100,3760), camp (-2450,3410). Convoys depart every 30 minutes when participants are present. The last two hours of each 28-day season unlock the stronghold assault for the side holding all three military objectives.')
        for _,name in ipairs({'communications','shield','depot','camp'}) do
            self:message(p,names[name]..': '..(world.objectives[name] or 'unclaimed'))
        end
        if world.objectives.communications==participant.faction then
            for side,actor in pairs(world.actors) do
                local courier=getSceneObject(actor.id)
                if courier and not CreatureObject(courier):isDead() then
                    self:message(p,string.format('Communications intercept: %s courier at %.0f, %.0f.',
                        side,SceneObject(courier):getWorldPositionX(),SceneObject(courier):getWorldPositionY()))
                end
            end
        end
    else
        local anchor=getSceneObject(readData('VluCampaign:anchor'))
        if anchor then createEvent(1,self.screenplayName,'contractRequest',anchor,id(p)..':'..args) end
    end
end
function VluGcwCampaign:completeContracts(world,players,side,kind)
    for _,p in ipairs(players) do
        local a=self:participant(p);local contract=a and world.contracts[a.account]
        if contract and contract.kind==kind and contract.side==side and contract.expires>=os.time()
            and VluFactionMembership:isMember(p,'death_watch') then
            if self:award(world,{p},side,kind,100) then contract.kind='completed' end
        end
    end
end
function VluGcwCampaign:contractRequest(anchor,args)
    local playerId,objectId,action=args:match('^(%d+):(%d+):(%a+)$')
    local p=playerId and getSceneObject(playerId);local console=objectId and getSceneObject(objectId)
    if not console or not self:ready(p) or not SceneObject(p):isInRangeWithObject(console,8) then return end
    local a=self:participant(p);local world,old=self:load(nil);if not a or not world then return end
    local site=readStringSharedMemory('VluCampaign:site:'..objectId);local now=os.time();local side=faction(p)
    if size(world.outbox)>=1000 then self:message(p,'Reward settlement is busy; nothing has been consumed. Try again shortly.');return end
    if action=='support' then
        local key='support:'..a.account
        if (site~='camp' and not home(site,side)) or world.objectives.camp~=side or world.supplies[side]<=0 or (world.defense[key] or 0)>now then
            self:message(p,'Support requires your faction\'s camp, a delivered supply charge, and the ten-minute recovery cooldown.');return
        end
        world.supplies[side]=world.supplies[side]-1;world.defense[key]=now+600
        self:award(world,{p},side,'support',0)
    else
        local member=(action=='smuggle' or action=='intelligence') and 'black_sun' or 'death_watch'
        if not Policy.roleAllowed(action,member,side,side) or not VluFactionMembership:isMember(p,member) then
            self:message(p,'This contract requires the matching Black Sun or Death Watch membership.');return
        end
        local contract=world.contracts[a.account]
        if contract and contract.kind==action and contract.side==side and contract.expires>=now then
            local target=action=='smuggle' and 'depot' or action=='intelligence' and 'communications' or nil
            if target~=site or now-contract.started<60 then self:message(p,'Complete your assigned field objective before claiming.');return end
            if action=='intelligence' and world.objectives.communications~=other(side) then
                self:message(p,'Intelligence must be stolen from enemy-controlled communications.');return
            end
            contract.kind='completed';self:award(world,{p},side,action,action=='intelligence' and 75 or 100)
        else
            if site~='camp' and not home(site,side) then self:message(p,'Accept new contracts at your faction\'s Forward Camp. Refresh campaign waypoints to find it.');return end
            if contract and contract.nextAllowed>now then self:message(p,'Your next contract becomes available one hour after accepting the previous one.');return end
            if not contract and size(world.contracts)>=1000 then self:message(p,'Campaign contract capacity reached; try again later.');return end
            world.contracts[a.account]={kind=action,side=side,started=now,expires=now+1200,nextAllowed=now+3600}
            self:message(p,({smuggle='Deliver the sealed shipment to the depot (-2100,3760).',intelligence='Steal intelligence at enemy-held communications (-2750,3760).',
                officer='Defeat an enemy armored supply courier; deal damage or provide healing during its fight.',sabotage='Help capture the enemy shield objective (-2450,4110).'})[action]..' Report back with the shipment or intelligence using the same field order. Deadline: 20 minutes. No attacks on your own GCW faction.')
        end
    end
    if self:save(nil,old,world) then createEvent(1,self.screenplayName,'claim',p,'')
    else self:message(p,'Campaign journal busy; no charge or completion committed. Please try again.') end
end
VluCampaignConsoleMenu={}
function VluCampaignConsoleMenu:fillObjectMenuResponse(obj,menu,p)
    local site=readStringSharedMemory('VluCampaign:site:'..id(obj))
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,camps[site] and 'Take Campaign Orders' or (equipment[site] and equipment[site][3] or 'Begin Capture / Renew Order'))
    LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,'Campaign Status / Claim Rewards')
    LuaObjectMenuResponse(menu):addRadialMenuItem(22,3,'Black Sun: Supply Smuggling')
    LuaObjectMenuResponse(menu):addRadialMenuItem(23,3,'Black Sun: Military Intelligence')
    LuaObjectMenuResponse(menu):addRadialMenuItem(24,3,'Death Watch: Courier Hunt')
    LuaObjectMenuResponse(menu):addRadialMenuItem(25,3,'Death Watch: Shield Sabotage')
    LuaObjectMenuResponse(menu):addRadialMenuItem(26,3,'Use Delivered Camp Supplies')
    LuaObjectMenuResponse(menu):addRadialMenuItem(27,3,'Refresh Campaign Waypoints')
end
function VluCampaignConsoleMenu:handleObjectMenuSelect(obj,p,n)
    local action=({[20]='capture',[21]='status',[22]='smuggle',[23]='intelligence',[24]='officer',[25]='sabotage',[26]='support',[27]='navigate'})[n]
    if obj and p and action then
        if n==20 and camps[readStringSharedMemory('VluCampaign:site:'..id(obj))] then action='enlist' end
        createEvent(1,'VluGcwCampaign','interact',p,id(obj)..':'..action)
    end
    return 0
end
