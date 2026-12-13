includeFile("death_watch_clan_data.lua")
includeFile("vlu_war_forge.lua")
VluDeathWatch=ScreenPlay:new {screenplayName="VluDeathWatch"}
registerScreenPlay("VluDeathWatch",true)
-- Reuse the independently tested transaction primitives, never its faction data.
for _,name in ipairs({"funds","debit","inventory","creditRoom","beginTransaction","near","week","clearWaypoint"}) do
    VluDeathWatch[name]=VluBlackSun[name]
end
function VluDeathWatch:key(p,k) return "VluDeathWatch:"..SceneObject(p):getObjectID()..":"..k end
function VluDeathWatch:value(p,k) return tonumber(readScreenPlayData(p,"VluDeathWatch",k)) or 0 end
function VluDeathWatch:save(p,k,v) writeScreenPlayData(p,"VluDeathWatch",k,tostring(v)) end
function VluDeathWatch:message(p,s) CreatureObject(p):sendSystemMessage("Death Watch: "..s) end
function VluDeathWatch:member(p)
    return p~=nil and SceneObject(p):isPlayerCreature() and CreatureObject(p):getPlayerObject()~=nil
        and VluFactionMembership:isMember(p,"death_watch")
end
function VluDeathWatch:ready(p)
    return self:member(p) and PlayerObject(CreatureObject(p):getPlayerObject()):isOnline()
        and not CreatureObject(p):isDead() and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
end
function VluDeathWatch:rank(p)
    return VluFactionMembership.rankAt(VluDeathWatchData.ranks, self:value(p,"merit"))
end
function VluDeathWatch:titles(p)
    for i=1,self:rank(p) do
        local skill=VluDeathWatchData.ranks[i][3]
        if skill and not CreatureObject(p):hasSkill(skill) then awardSkill(p,skill) end
    end
end
function VluDeathWatch:start()
    if not isZoneEnabled("endor") or getSceneObject(readData("VluDeathWatch:quartermaster"))~=nil then return end
    -- Existing medical-room snapshot, beside (not replacing) the quest droid.
    if getSceneObject(5996329)==nil then printLuaError("Vlu Death Watch: bunker medical cell unavailable"); return end
    -- Cell15's walkable floor ends at x=-78; keep the contact inside the room.
    local p=spawnMobile("endor","vlu_death_watch_quartermaster",-1,-81,-20,-119,90,5996329)
    if p==nil then printLuaError("Vlu Death Watch: quartermaster spawn failed"); return end
    writeData("VluDeathWatch:quartermaster",SceneObject(p):getObjectID())
    SceneObject(p):setObjectMenuComponent("VluDeathWatchContactMenu")
    for _,row in ipairs({{"public_weapon_station",-89,-125},{"public_clothing_station",-94,-120}}) do
        local obj=spawnSceneObject("endor","object/tangible/crafting/station/"..row[1]..".iff",row[2],-20,row[3],5996329,0)
        if obj==nil then printLuaError("Vlu Death Watch: crafting station unavailable") end
    end
    print("Vlu Death Watch: clan quartermaster and bunker services ready")
end
function VluDeathWatch:host(p,id)
    local host=getSceneObject(id)
    if not self:ready(p) or CreatureObject(p):isInCombat() or host==nil then return nil end
    if id~=readData("VluDeathWatch:quartermaster") and readData(id..":VluMembershipRecruiter")~=1 then return nil end
    if SceneObject(p):getZoneName()~=SceneObject(host):getZoneName() or SceneObject(p):getParentID()~=SceneObject(host):getParentID()
        or not SceneObject(p):isInRangeWithObject(host,8) then return nil end
    return host
end
function VluDeathWatch:showMenu(p,args)
    local id=tonumber(args); local host=id and self:host(p,id)
    if host==nil then return end
    self:titles(p)
    local opts={}
    for _,op in ipairs(VluDeathWatchData.operations) do table.insert(opts,{op.name..(op.group and " (2-8 members)" or " (solo contract)"),0}) end
    table.insert(opts,{"Cancel my operation",0})
    table.insert(opts,{"Bunker medical treatment - 10,000 credits",0})
    table.insert(opts,{"Unlock veteran armor customization - 3 trophies",0})
    for _,item in ipairs(VluDeathWatchData.market) do table.insert(opts,{item.name.." - "..item.cost.." credits / "..item.trophies.." trophies (rank "..VluFactionMembership.serviceRanks[item.rank]..")",0}) end
    table.insert(opts,{"Criminal Turf Wars",0})
    table.insert(opts,{"Contract Token Rewards and Collections",0})
    table.insert(opts,{"Mandalorian War Forge",0})
    writeData(self:key(p,"menuHost"),id); writeData(self:key(p,"menuUntil"),os.time()+60)
    LuaSuiManager():sendListBox(host,p,"Death Watch Clan Privileges",
        "Rank: "..VluDeathWatchData.ranks[self:rank(p)][2]..". Honor: "..self:value(p,"merit")..". War trophies: "..self:value(p,"trophies")..
        ". Four paid completions per character/UTC day. Contracts expire in 30 minutes; group members join their selected captain with a Field Communicator before deployment. "..
        "All members receive 25% less armor wear from combat (not PSG/death decay). Warrior unlocks Stand Your Ground and PvE backup. Both factions share the backup recharge. "..
        "Medical care is available only at the bunker quartermaster. Crafting skills, ingredients and mine hazards still apply. Armory purchase limits: one of each per character/week.",
        2,"Cancel","","Choose",self.screenplayName,"onSelection",8,opts)
end
function VluDeathWatch:onSelection(p,sui,event,index)
    if p==nil or sui==nil or tonumber(event)~=0 then return end
    local host=LuaSuiBox(sui):getUsingObject(); local n=tonumber(index)
    if host==nil or n==nil or n~=math.floor(n) or n<0 or n>=12+#VluDeathWatchData.market then return end
    local id=SceneObject(host):getObjectID()
    if readData(self:key(p,"menuHost"))~=id or readData(self:key(p,"menuUntil"))<os.time() then return end
    deleteData(self:key(p,"menuHost")); deleteData(self:key(p,"menuUntil"))
    createEvent(1,self.screenplayName,"action",p,id..":"..n)
end
function VluDeathWatch:action(p,args)
    local id,n=string.match(args or "","^(%d+):(%d+)$"); id,n=tonumber(id),tonumber(n)
    if id==nil or self:host(p,id)==nil then return end
    if n==11+#VluDeathWatchData.market then VluWarForge:show(p,tostring(id))
    elseif n==10+#VluDeathWatchData.market then VluFactionPrestige:showMenu(p,string.format('%d:death_watch',id))
    elseif n==9+#VluDeathWatchData.market then VluCriminalTurf:showMenu(p,string.format('%d:death_watch',id))
    elseif n<6 then self:accept(p,n+1)
    elseif n==6 then self:cancel(p)
    elseif n==7 then self:medical(p,id)
    elseif n==8 then
        if self:rank(p)>=VluFactionMembership.serviceRanks[3] and self:value(p,"trophies")>=3 and self:value(p,"colors")==0 then
            self:save(p,"trophies",self:value(p,"trophies")-3); self:save(p,"colors",1)
            self:message(p,"Veteran armor color service unlocked. Unequip a piece into your inventory and choose it through the communicator's color service.")
        else self:message(p,"Requires Veteran rank and three trophies, or already unlocked.") end
    else self:purchase(p,n-8) end
end
function VluDeathWatch:medical(p,id)
    if id~=readData("VluDeathWatch:quartermaster") or self:value(p,"medicalReady")>os.time()
        or not self:funds(p,10000) or not self:beginTransaction(p,500) then return end
    self:debit(p,10000); self:save(p,"medicalReady",os.time()+600)
    for i=0,8 do CreatureObject(p):setWounds(i,0); CreatureObject(p):healDamage(i,CreatureObject(p):getMaxHAM(i)) end
    CreatureObject(p):setShockWounds(0)
    self:save(p,"pending",0); self:message(p,"Medical treatment complete. HAM wounds and battle fatigue treated; ten-minute recharge.")
end
function VluDeathWatch:purchase(p,i)
    local item=VluDeathWatchData.market[i]
    if item==nil or self:rank(p)<VluFactionMembership.serviceRanks[item.rank] or self:value(p,"trophies")<item.trophies then self:message(p,"Rank or war trophies insufficient."); return end
    local key="purchase:"..i
    if self:value(p,key)==self:week() then self:message(p,"This item's weekly limit is used."); return end
    if not self:funds(p,item.cost) then self:message(p,"Insufficient credits."); return end
    local inv=self:inventory(p)
    if inv==nil or not self:beginTransaction(p,100+i) then return end
    local obj=giveItem(inv,item.template,-1)
    if obj==nil then self:save(p,"pending",0); self:message(p,"Delivery failed; nothing charged."); return end
    self:save(p,"pendingObject",SceneObject(obj):getObjectID())
    self:debit(p,item.cost); self:save(p,"trophies",self:value(p,"trophies")-item.trophies)
    SceneObject(obj):setCustomObjectName(item.name)
    self:save(p,key,self:week()); self:save(p,"pending",0)
    self:message(p,"Delivered "..item.name..".")
end
function VluDeathWatch:colorMenu(p,comm)
    if self:value(p,"colors")~=1 or CreatureObject(p):isInCombat() then self:message(p,"Unlock the veteran color service with the quartermaster first."); return end
    local inv=SceneObject(p):getSlottedObject("inventory"); if inv==nil then return end
    local opts={}
    for i=0,math.min(250,SceneObject(inv):getContainerObjectsSize())-1 do
        local obj=SceneObject(inv):getContainerObject(i)
        if obj~=nil then
            local path=SceneObject(obj):getTemplateObjectPath()
            for _,item in ipairs(VluDeathWatchData.market) do
                if item.palette and item.template==path then
                    table.insert(opts,{item.name,0}); writeData(self:key(p,"color:"..#opts),SceneObject(obj):getObjectID())
                end
            end
        end
    end
    writeData(self:key(p,"colorCount"),#opts); writeData(self:key(p,"colorUntil"),os.time()+60)
    if #opts==0 then self:message(p,"Unequip a veteran armor piece into your inventory first."); return end
    LuaSuiManager():sendListBox(comm,p,"Death Watch Armor Colors","Select a piece to cycle its supported palette. Repeat to choose another preset.",
        2,"Cancel","","Apply",self.screenplayName,"colorSelection",8,opts)
end
function VluDeathWatch:colorSelection(p,sui,event,index)
    if p==nil or sui==nil or tonumber(event)~=0 then return end
    local comm=LuaSuiBox(sui):getUsingObject(); local n=tonumber(index)
    if comm==nil or not SceneObject(comm):isASubChildOf(p) or SceneObject(comm):getTemplateObjectPath()~="object/tangible/loot/misc/vlu_death_watch_communicator.iff"
        or n==nil or n~=math.floor(n) or n<0 or n>=readData(self:key(p,"colorCount")) or readData(self:key(p,"colorUntil"))<os.time() then return end
    local id=readData(self:key(p,"color:"..(n+1))); deleteData(self:key(p,"colorCount"))
    createEvent(1,self.screenplayName,"colors",p,tostring(id))
end
function VluDeathWatch:colors(p,args)
    if not self:ready(p) or self:value(p,"colors")~=1 or CreatureObject(p):isInCombat() then return end
    local obj=getSceneObject(tonumber(args) or CreatureObject(p):getTargetID())
    if obj==nil or not SceneObject(obj):isASubChildOf(p) then return end
    local path=SceneObject(obj):getTemplateObjectPath()
    if not path:match("^object/tangible/wearables/armor/mandalorian/vlu_death_watch_[a-z_]+%.iff$") then return end
    local choices={0,8,16,24,32,40,48,56}
    local n=(self:value(p,"colorChoice")%#choices)+1
    local changed=false
    for _,var in ipairs({"/private/index_color_1","/private/index_color_2"}) do
        local count=TangibleObject(obj):getPaletteColorCount(var)
        if count>0 then TangibleObject(obj):setCustomizationVariable(var,choices[n]%count); changed=true end
    end
    if changed then self:save(p,"colorChoice",n); self:message(p,"Clan armor palette "..n.." of 8 applied; repeat to cycle.") end
end
function VluDeathWatch:waypoint(p,op,x,y)
    self:clearWaypoint(p,"operation")
    local id=PlayerObject(CreatureObject(p):getPlayerObject()):addWaypoint(op.planet,"Death Watch - "..op.name,"Clan operation",x,y,WAYPOINTORANGE,true,true,0,0)
    self:save(p,"operationWaypoint",id or 0)
end
function VluDeathWatch:cap(p)
    local day=math.floor(os.time()/86400)
    return self:value(p,"paidDay")~=day or self:value(p,"paidCount")<4
end
function VluDeathWatch:accept(p,n)
    if self:value(p,"operation")~=0 or self:value(p,"captain")~=0 or self:value(p,"ready")>os.time() or not self:cap(p) then
        self:message(p,"Finish the current operation, wait for the ten-minute recharge, or return after the daily limit resets."); return end
    local op=VluDeathWatchData.operations[n]
    if op==nil or (op.group and CreatureObject(p):getGroupSize()<2) then self:message(p,"This operation requires a group of at least two."); return end
    local point=getSpawnPoint(op.planet,op.x,op.y,40,180,false)
    if point==nil or getCityRegionAt(op.planet,point[1],point[3])~=nil or getPlayerCitySpawnStatus(op.planet,point[1],point[3])~=0 then
        self:message(p,"No safe operation site is available."); return end
    self:save(p,"operation",n); self:save(p,"generation",self:value(p,"generation")+1)
    self:save(p,"end",os.time()+1800); self:save(p,"x",point[1]); self:save(p,"y",point[3]); self:save(p,"phase",0)
    self:save(p,"group",op.group and CreatureObject(p):getGroupID() or 0)
    self:save(p,"captain",SceneObject(p):getObjectID()); self:save(p,"kills",0); self:save(p,"boarding",0)
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onDeath",p)
    createObserver(OBJECTDESTRUCTION,self.screenplayName,"onDeath",p)
    self:waypoint(p,op,point[1],point[3]); self:schedule(p)
    self:message(p,"Operation accepted. Reach its waypoint and use Deploy Operation. Group members must select you and use Join Captain before deployment.")
end
function VluDeathWatch:join(p)
    local captain=getSceneObject(CreatureObject(p):getTargetID())
    if not self:ready(captain) or captain==p or self:value(p,"captain")~=0 or self:value(p,"ready")>os.time() or not self:cap(p) then return end
    local op=VluDeathWatchData.operations[self:value(captain,"operation")]
    if op==nil or not op.group or self:value(captain,"phase")~=0 or CreatureObject(p):getGroupID()~=self:value(captain,"group")
        or not SceneObject(p):isInRangeWithObject(captain,16) then return end
    self:save(p,"captain",SceneObject(captain):getObjectID()); self:save(p,"joinedGeneration",self:value(captain,"generation"))
    self:save(p,"end",self:value(captain,"end"))
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onDeath",p)
    createObserver(OBJECTDESTRUCTION,self.screenplayName,"onDeath",p)
    self:waypoint(p,op,self:value(captain,"x"),self:value(captain,"y")); self:schedule(p)
    self:message(p,"Joined the captain's operation. Remain grouped, nearby and alive to earn completion credit.")
end
function VluDeathWatch:team(p)
    local op=VluDeathWatchData.operations[self:value(p,"operation")]; if op==nil then return {} end
    local team={p}
    if op.group then
        if CreatureObject(p):getGroupID()~=self:value(p,"group") then return {} end
        for i=0,math.min(8,CreatureObject(p):getGroupSize())-1 do
            local peer=CreatureObject(p):getGroupMember(i)
            if #team<8 and peer~=p and self:ready(peer) and self:value(peer,"captain")==SceneObject(p):getObjectID()
                and self:value(peer,"joinedGeneration")==self:value(p,"generation")
                and self:near(peer,op.planet,self:value(p,"x"),self:value(p,"y"),100) then table.insert(team,peer) end
        end
    end
    return team
end
function VluDeathWatch:deploy(p)
    local op=VluDeathWatchData.operations[self:value(p,"operation")]
    if op==nil or self:value(p,"phase")~=0 or self:value(p,"end")<os.time()
        or not self:near(p,op.planet,self:value(p,"x"),self:value(p,"y"),35) or CreatureObject(p):isInCombat() then return end
    local team=self:team(p)
    if op.group and #team<2 then self:message(p,"At least two enrolled members must be at the site."); return end
    local points={}
    for i=1,op.count do
        local point=getSpawnPoint(op.planet,self:value(p,"x"),self:value(p,"y"),20,45,false)
        if point==nil or getCityRegionAt(op.planet,point[1],point[3])~=nil or getPlayerCitySpawnStatus(op.planet,point[1],point[3])~=0 then
            self:message(p,"Deployment area obstructed; move and retry."); return end
        table.insert(points,point)
    end
    self:save(p,"phase",1); self:save(p,"deployed",os.time())
    -- Physical field objectives use stock static scenery, never free loot.
    local scenery=op.objective=="transport" and "object/static/vehicle/static_lambda_shuttle.iff"
        or op.objective=="stronghold" and "object/static/structure/military/bunker_crate_style_01.iff"
        or op.objective=="defense" and "object/static/item/item_crate_clothing_small.iff" or nil
    if scenery then
        local at=getSpawnPoint(op.planet,self:value(p,"x"),self:value(p,"y"),20,30,false)
        if at==nil then self:cancel(p); return end
        local prop=spawnSceneObject(op.planet,scenery,at[1],at[2],at[3],0,0)
        if prop==nil then self:cancel(p); return end
        writeData(self:key(p,"objective"),SceneObject(prop):getObjectID())
        createEvent(1800000,self.screenplayName,"despawn",prop,"")
    end
    local supply=nil
    if op.objective=="defense" then
        local pt=getSpawnPoint(op.planet,self:value(p,"x"),self:value(p,"y"),2,6,false)
        supply=pt and spawnMobile(op.planet,"vlu_clan_supply_droid",-1,pt[1],pt[2],pt[3],0,0) or nil
        if supply==nil then self:cancel(p); return end
        local id=SceneObject(supply):getObjectID()
        writeData(self:key(p,"supply"),id); writeData("VluDeathWatch:supply:"..id,SceneObject(p):getObjectID())
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"supplyKilled",supply)
        createEvent(1800000,self.screenplayName,"despawn",supply,"")
    end
    for i,point in ipairs(points) do
        local mob=spawnMobile(op.planet,op.mob,-1,point[1],point[2],point[3],0,0)
        if mob==nil then self:cancel(p); return end
        local id=SceneObject(mob):getObjectID()
        writeData(self:key(p,"enemy:"..i),id); writeData("VluDeathWatch:enemy:"..id,SceneObject(p):getObjectID())
        writeData("VluDeathWatch:enemyGeneration:"..id,self:value(p,"generation"))
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"enemyKilled",mob)
        createEvent(1800000,self.screenplayName,"despawn",mob,"")
        CreatureObject(mob):engageCombat(supply or team[1+(i-1)%#team])
    end
    self:message(p,"Opposition deployed. Defeat every assigned target. Only enrolled clan members and their pets can earn kill credit.")
end
function VluDeathWatch:supplyKilled(supply)
    if supply~=nil then
        local captain=getSceneObject(readData("VluDeathWatch:supply:"..SceneObject(supply):getObjectID()))
        if captain~=nil then createEvent(1,self.screenplayName,"supplyLost",captain,tostring(SceneObject(supply):getObjectID())) end
    end
    return 1
end
function VluDeathWatch:supplyLost(p,id)
    if readData(self:key(p,"supply"))==tonumber(id) then self:message(p,"The supply loader was destroyed. Operation failed."); self:cancel(p) end
end
function VluDeathWatch:enemyKilled(mob,killer)
    if mob==nil then return 1 end
    local id=SceneObject(mob):getObjectID(); local captain=getSceneObject(readData("VluDeathWatch:enemy:"..id))
    local gen=readData("VluDeathWatch:enemyGeneration:"..id)
    deleteData("VluDeathWatch:enemy:"..id); deleteData("VluDeathWatch:enemyGeneration:"..id)
    if captain~=nil then
        if killer~=nil and not SceneObject(killer):isPlayerCreature() then
            killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
        end
        createEvent(1,self.screenplayName,"killCredit",captain,gen..":"..(killer and SceneObject(killer):getObjectID() or 0))
    end
    return 1
end
function VluDeathWatch:killCredit(p,args)
    local gen,k=string.match(args or "","^(%d+):(%d+)$"); local killer=k and getSceneObject(tonumber(k))
    local op=VluDeathWatchData.operations[self:value(p,"operation")]
    if op==nil or tonumber(gen)~=self:value(p,"generation") or self:value(p,"phase")~=1 then return end
    local eligible=false
    for _,peer in ipairs(self:team(p)) do if peer==killer and self:ready(peer) then eligible=true end end
    if not eligible then self:message(p,"Outside intervention invalidated this operation."); self:cancel(p); return end
    self:save(p,"kills",self:value(p,"kills")+1)
    if self:value(p,"kills")>=op.count then self:save(p,"phase",2); self:message(p,"Targets defeated. Use Secure Objective at the waypoint to finish.") end
end
function VluDeathWatch:complete(p)
    local n=self:value(p,"operation"); local op=VluDeathWatchData.operations[n]
    if op==nil or self:value(p,"phase")~=2 or self:value(p,"end")<os.time() or CreatureObject(p):isInCombat()
        or not self:near(p,op.planet,self:value(p,"x"),self:value(p,"y"),15) then return end
    if op.objective=="defense" and os.time()-self:value(p,"deployed")<180 then self:message(p,"Hold the shipment site for at least three minutes."); return end
    if op.objective=="defense" then
        local supply=getSceneObject(readData(self:key(p,"supply")))
        if supply==nil or CreatureObject(supply):isDead() then self:cancel(p); return end
    end
    if op.objective=="transport" then
        if self:value(p,"boarding")==0 then
            self:save(p,"boarding",os.time()); self:message(p,"Boarding team dispatched into the landed transport. Hold the cleared landing site for 30 seconds, then Secure Objective again."); return
        end
        if os.time()-self:value(p,"boarding")<30 then return end
    end
    local team=self:team(p); if op.group and #team<2 then return end
    -- Each member consumes their own captain ticket in an actor-bound award task.
    local captain=SceneObject(p):getObjectID(); local gen=self:value(p,"generation")
    for _,peer in ipairs(team) do
        if self:ready(peer) and not CreatureObject(peer):isInCombat() and self:cap(peer) then
            writeData(self:key(peer,"reward"),n); writeData(self:key(peer,"rewardCaptain"),captain)
            writeData(self:key(peer,"rewardGeneration"),gen)
            createEvent(1,self.screenplayName,"award",peer,"")
        end
    end
    self:save(p,"operation",0); self:save(p,"phase",0); self:clearEnemies(p)
end
function VluDeathWatch:award(p)
    local n=readData(self:key(p,"reward")); local captain=readData(self:key(p,"rewardCaptain")); local gen=readData(self:key(p,"rewardGeneration"))
    deleteData(self:key(p,"reward")); deleteData(self:key(p,"rewardCaptain")); deleteData(self:key(p,"rewardGeneration"))
    local op=VluDeathWatchData.operations[n]
    if op==nil or not self:ready(p) or self:value(p,"captain")~=captain or not self:cap(p)
        or (SceneObject(p):getObjectID()~=captain and self:value(p,"joinedGeneration")~=gen)
        or not self:creditRoom(p,op.pay) or not self:beginTransaction(p,600+n) then return end
    self:save(p,"captain",0); self:save(p,"ready",os.time()+600); self:clearWaypoint(p,"operation")
    local day=math.floor(os.time()/86400); local count=self:value(p,"paidDay")==day and self:value(p,"paidCount") or 0
    self:save(p,"paidDay",day); self:save(p,"paidCount",count+1)
    CreatureObject(p):addBankCredits(op.pay,true)
    local previousRank=self:rank(p)
    self:save(p,"merit",math.min(1000000,self:value(p,"merit")+op.honor))
    if self:rank(p)>previousRank then self:message(p,"Promoted to "..VluDeathWatchData.ranks[self:rank(p)][2]..".") end
    self:save(p,"trophies",math.min(10000,self:value(p,"trophies")+(op.group and 2 or 1)))
    PlayerObject(CreatureObject(p):getPlayerObject()):increaseFactionStanding("death_watch",250)
    VluFactionPrestige:earned(p,"death_watch",op.group and 4 or 2)
    self:titles(p); self:save(p,"pending",0)
    self:message(p,"Operation complete: "..op.pay.." credits, "..op.honor.." Honor, war trophies and 250 faction points.")
end
function VluDeathWatch:clearEnemies(p)
    local supplyId=readData(self:key(p,"supply")); deleteData(self:key(p,"supply")); deleteData("VluDeathWatch:supply:"..supplyId)
    local supply=getSceneObject(supplyId); if supply~=nil then SceneObject(supply):destroyObjectFromWorld() end
    local objective=getSceneObject(readData(self:key(p,"objective"))); deleteData(self:key(p,"objective"))
    if objective~=nil then SceneObject(objective):destroyObjectFromWorld() end
    for i=1,8 do local k=self:key(p,"enemy:"..i); local id=readData(k); deleteData(k)
        deleteData("VluDeathWatch:enemy:"..id); deleteData("VluDeathWatch:enemyGeneration:"..id)
        local mob=getSceneObject(id); if mob~=nil then SceneObject(mob):destroyObjectFromWorld() end
    end
end
function VluDeathWatch:cancel(p)
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onDeath",p)
    self:clearEnemies(p); self:save(p,"operation",0); self:save(p,"phase",0); self:save(p,"captain",0)
    self:save(p,"ready",os.time()+600); self:clearWaypoint(p,"operation")
end
function VluDeathWatch:schedule(p)
    if readData(self:key(p,"polling"))~=0 then return end
    writeData(self:key(p,"polling"),1); createEvent(5000,self.screenplayName,"tick",p,"")
end
function VluDeathWatch:tick(p)
    if p==nil then return end
    deleteData(self:key(p,"polling"))
    if not self:member(p) or not PlayerObject(CreatureObject(p):getPlayerObject()):isOnline() or CreatureObject(p):isDead() then self:cancel(p); self:clearBackup(p); return end
    if readData(self:key(p,"reward"))~=0 then self:schedule(p); return end
    if self:value(p,"captain")~=0 then
        local captain=getSceneObject(self:value(p,"captain"))
        if self:value(p,"end")<os.time() or captain==nil or (captain~=p and self:value(captain,"operation")==0) then self:cancel(p) end
    end
    self:updateBackup(p)
    if self:value(p,"captain")~=0 or readData(self:key(p,"backup"))~=0 then self:schedule(p) end
end
function VluDeathWatch:despawn(p) if p~=nil then SceneObject(p):destroyObjectFromWorld() end end
function VluDeathWatch:clearBackup(p)
    local mob=getSceneObject(readData(self:key(p,"backup"))); deleteData(self:key(p,"backup")); deleteData(self:key(p,"backupCombat"))
    if mob~=nil then SceneObject(mob):destroyObjectFromWorld() end
end
function VluDeathWatch:backup(p)
    if self:rank(p)<VluFactionMembership.serviceRanks[2] or SceneObject(p):getParentID()~=0 then return end
    local point=getSpawnPoint(SceneObject(p):getZoneName(),SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),4,12,false)
    if point==nil then return end
    local mob=spawnMobile(SceneObject(p):getZoneName(),"vlu_death_watch_warrior",-1,point[1],point[2],point[3],0,0)
    if mob==nil then return end
    if not CreatureObject(p):bindDeathWatchSupport(mob) then SceneObject(mob):destroyObjectFromWorld(); self:message(p,"Both factions share a 30-minute backup recharge."); return end
    writeData(self:key(p,"backup"),SceneObject(mob):getObjectID()); writeData(self:key(p,"backupUntil"),os.time()+120)
    AiAgent(mob):setFollowObject(p); AiAgent(mob):setAiTemplate("escort")
    createEvent(120000,self.screenplayName,"despawn",mob,""); self:schedule(p)
    self:message(p,"A clan warrior will assist your legal NPC fights for two minutes.")
end
function VluDeathWatch:updateBackup(p)
    local mob=getSceneObject(readData(self:key(p,"backup"))); if mob==nil then deleteData(self:key(p,"backup")); return end
    if not self:ready(p) or os.time()>=readData(self:key(p,"backupUntil")) or CreatureObject(mob):isDead()
        or SceneObject(p):getZoneName()~=SceneObject(mob):getZoneName() or SceneObject(p):getParentID()~=0
        or SceneObject(p):getDistanceTo(mob)>80 then self:clearBackup(p); return end
    local target=getSceneObject(CreatureObject(p):getTargetID())
    if target~=nil and target~=mob and CreatureObject(p):isInCombat() and CreatureObject(p):canUseDeathWatchCombatTarget(target) then
        if readData(self:key(p,"backupCombat"))==0 then AiAgent(mob):setAiTemplate(""); writeData(self:key(p,"backupCombat"),1) end
        CreatureObject(mob):engageCombat(target)
    else
        CreatureObject(mob):clearCombatState(true); AiAgent(mob):setFollowObject(p); AiAgent(mob):setAiTemplate("escort")
        deleteData(self:key(p,"backupCombat"))
    end
end
function VluDeathWatch:onLogin(p)
    if self:member(p) then self:titles(p) end
    -- World actors are not persistent; do not pay a pre-restart cleared mission.
    if self:value(p,"captain")~=0 then self:cancel(p) end
end
function VluDeathWatch:onLogout(p)
    self:cancel(p); self:clearBackup(p); deleteData(self:key(p,"menuHost")); self:clearFieldMenu(p)
end
function VluDeathWatch:onResign(p) self:onLogout(p) end
function VluDeathWatch:onDeath(p) if p~=nil then self:cancel(p); self:clearBackup(p) end; return 1 end
function VluDeathWatch:fieldHost(p,id)
    local obj=id and getSceneObject(id)
    if not self:ready(p) or obj==nil or not SceneObject(obj):isASubChildOf(p)
        or SceneObject(obj):getTemplateObjectPath()~="object/tangible/loot/misc/vlu_death_watch_communicator.iff" then return nil end
    return obj
end
function VluDeathWatch:clearFieldMenu(p)
    deleteData(self:key(p,"fieldMenuHost")); deleteData(self:key(p,"fieldMenuUntil"))
end
function VluDeathWatch:showFieldMenu(p,args)
    local id=tonumber(args); local obj=self:fieldHost(p,id)
    if obj==nil then return end
    -- Server-owned list item IDs bind callbacks to this particular opening.
    -- Keep the generation after cancellation/logout so an old SUI cannot replay.
    local generation=readData(self:key(p,"fieldMenuGeneration"))+1
    writeData(self:key(p,"fieldMenuGeneration"),generation)
    writeData(self:key(p,"fieldMenuHost"),id); writeData(self:key(p,"fieldMenuUntil"),os.time()+60)
    local opts={}
    for _,label in ipairs({"Deploy Operation","Secure Objective","Join Selected Captain","Call Clan Reinforcements",
        "Stand Your Ground","Customize Veteran Armor","Paint selected armor: Bloodguard","Paint selected armor: Wraith",
        "Paint selected armor: Ghost","Paint selected armor: Overlord","Criminal Turf Wars"}) do
        table.insert(opts,{label,generation})
    end
    LuaSuiManager():sendListBox(obj,p,"Death Watch Field Communicator",
        "Choose a field action. Existing rank, contract and recharge requirements still apply.",
        2,"Cancel","","Choose",self.screenplayName,"onFieldSelection",0,opts)
end
function VluDeathWatch:onFieldSelection(p,sui,event,index)
    if p==nil or sui==nil then return end
    local box=LuaSuiListBox(sui); local host=box:getUsingObject()
    if host==nil or box:getMenuSize()~=11 or box:getMenuObjectID(0)~=readData(self:key(p,"fieldMenuGeneration"))
        or SceneObject(host):getObjectID()~=readData(self:key(p,"fieldMenuHost")) then return end
    local expires=readData(self:key(p,"fieldMenuUntil"))
    self:clearFieldMenu(p)
    local n=tonumber(index)
    if tonumber(event)~=0 or expires<os.time() or n==nil or n~=math.floor(n) or n<0 or n>=11
        or self:fieldHost(p,SceneObject(host):getObjectID())==nil then return end
    createEvent(1,self.screenplayName,"fieldAction",p,string.format("%d:%d",SceneObject(host):getObjectID(),20+n))
end
function VluDeathWatch:fieldAction(p,args)
    local id,n=string.match(args or "","^(%d+):(%d+)$"); n=tonumber(n)
    local obj=self:fieldHost(p,tonumber(id))
    if obj==nil then return end
    if n==20 then self:deploy(p) elseif n==21 then self:complete(p) elseif n==22 then self:join(p)
    elseif n==23 then self:backup(p) elseif n==24 then CreatureObject(p):useDeathWatchStandGround()
    elseif n==25 then self:colorMenu(p,obj)
    elseif n~=nil and n>=26 and n<=29 then VluFactionArmorPaint:queue(p,obj,"death_watch",n-25)
    elseif n==30 then VluCriminalTurf:showMenu(p,string.format('%d:death_watch',SceneObject(obj):getObjectID())) end
end
VluDeathWatchContactMenu={}
function VluDeathWatchContactMenu:fillObjectMenuResponse(obj,menu,p) LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Death Watch Clan Services") end
function VluDeathWatchContactMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then createEvent(1,"VluDeathWatch","showMenu",p,tostring(SceneObject(obj):getObjectID())) end
    return 0
end
VluDeathWatchCommunicatorMenu={}
function VluDeathWatchCommunicatorMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Activate Field Communicator")
end
function VluDeathWatchCommunicatorMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then
        createEvent(1,"VluDeathWatch","showFieldMenu",p,string.format("%d",SceneObject(obj):getObjectID()))
    end
    return 0
end
