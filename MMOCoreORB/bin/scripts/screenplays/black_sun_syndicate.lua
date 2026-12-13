includeFile("black_sun_syndicate_data.lua")
includeFile("vlu_black_sun_mansion.lua")
includeFile("vlu_mansion_operations.lua")
includeFile("vlu_faction_prestige.lua")
VluBlackSun = ScreenPlay:new {screenplayName="VluBlackSun"}
registerScreenPlay("VluBlackSun", true)

function VluBlackSun:key(p, key) return "VluBlackSun:" .. SceneObject(p):getObjectID() .. ":" .. key end
function VluBlackSun:value(p, key) return tonumber(readScreenPlayData(p, "VluBlackSun", key)) or 0 end
function VluBlackSun:save(p, key, value) writeScreenPlayData(p, "VluBlackSun", key, tostring(value)) end
function VluBlackSun:message(p, text) CreatureObject(p):sendSystemMessage("Black Sun: " .. text) end
function VluBlackSun:member(p)
    return p ~= nil and SceneObject(p):isPlayerCreature()
        and CreatureObject(p):getPlayerObject() ~= nil
        and VluFactionMembership:isMember(p, "black_sun")
end
function VluBlackSun:ready(p)
    return self:member(p) and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
end
function VluBlackSun:rank(p)
    return VluFactionMembership.rankAt(VluBlackSunData.ranks, self:value(p,"merit"))
end
function VluBlackSun:titles(p)
    for i=1,self:rank(p) do
        local skill=VluBlackSunData.ranks[i][3]
        if skill and not CreatureObject(p):hasSkill(skill) then awardSkill(p,skill) end
    end
end
function VluBlackSun:week() return math.floor((os.time()-345600)/604800) end -- Monday UTC
function VluBlackSun:rotateWeek(p)
    local week=self:week()
    if self:value(p,"week") ~= week then
        self:save(p,"previousActivity", self:value(p,"week") == week-1 and self:value(p,"activity") or 0)
        self:save(p,"week",week)
        self:save(p,"activity",0)
    end
end
function VluBlackSun:earn(p, amount)
    self:rotateWeek(p)
    local previousRank=self:rank(p)
    self:save(p,"merit",math.min(1000000,self:value(p,"merit")+amount))
    if self:rank(p)>previousRank then self:message(p,"Promoted to "..VluBlackSunData.ranks[self:rank(p)][2]..".") end
    self:save(p,"activity",math.min(10000,self:value(p,"activity")+amount))
    self:titles(p)
end
function VluBlackSun:funds(p, amount)
    local c=CreatureObject(p)
    return c:getCashCredits() >= 0 and c:getBankCredits() >= 0 and c:getCashCredits()+c:getBankCredits() >= amount
end
function VluBlackSun:debit(p, amount)
    local c=CreatureObject(p)
    local cash=math.min(c:getCashCredits(),amount)
    if cash>0 then c:subtractCashCredits(cash) end
    if cash<amount then c:subtractBankCredits(amount-cash) end
end
function VluBlackSun:beginTransaction(p, kind)
    if self:value(p,"pending") ~= 0 then
        self:message(p,"A previous delivery needs staff verification. No further rewards or purchases were processed.")
        return false
    end
    -- Durable fail-closed marker: a crash during item/credit delivery must never
    -- cause an automatic duplicate/refund. Actor-bound tasks serialize mutations.
    self:save(p,"pending",kind)
    self:save(p,"pendingTime",os.time())
    return true
end
function VluBlackSun:inventory(p)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if inv==nil or SceneObject(inv):isContainerFullRecursive() then
        self:message(p,"Make room in your inventory first."); return nil
    end
    return inv
end
function VluBlackSun:creditRoom(p, amount)
    local n=CreatureObject(p):getBankCredits()
    return n>=0 and n+amount<=2000000000
end

function VluBlackSun:start()
    -- Player-city regions are not safe to query during screenplay registration.
    -- Retry after world startup; never reinterpret "not online" (-1) as safe.
    for _,hub in ipairs(VluBlackSunData.hubs) do
        if isZoneEnabled(hub.planet) and getPlayerCitySpawnStatus(hub.planet,0,0)<0 then
            createEvent(5000,self.screenplayName,"start",nil,"")
            return
        end
    end
    for i,hub in ipairs(VluBlackSunData.hubs) do
        if isZoneEnabled(hub.planet) and getSceneObject(readData("VluBlackSun:hub:"..i))==nil then
            -- Wide wilderness search accommodates snapshot no-build regions.
            -- Native collision/no-build checks and both city exclusions remain.
            local point=nil
            for attempt=1,10 do
                local candidate=getSpawnPoint(hub.planet,hub.x,hub.y,10,hub.radius or 800,false)
                if candidate~=nil and getCityRegionAt(hub.planet,candidate[1],candidate[3])==nil
                    and getPlayerCitySpawnStatus(hub.planet,candidate[1],candidate[3])==0 then
                    point=candidate; break
                end
            end
            if point~=nil and getCityRegionAt(hub.planet,point[1],point[3])==nil
                and getPlayerCitySpawnStatus(hub.planet,point[1],point[3])==0 then
                local npc=spawnMobile(hub.planet,"vlu_black_sun_quartermaster",-1,point[1],point[2],point[3],0,0)
                if npc~=nil then
                    writeData("VluBlackSun:hub:"..i,SceneObject(npc):getObjectID())
                    writeData("VluBlackSun:host:"..SceneObject(npc):getObjectID(),i)
                    SceneObject(npc):setCustomObjectName(hub.name.." - Black Sun Quartermaster")
                    SceneObject(npc):setObjectMenuComponent("VluBlackSunContactMenu")
                    print("Vlu Black Sun: lounge ready on "..hub.planet)
                    if not VluBlackSunMansion:spawn(i,npc) then
                        print("Vlu Black Sun: retrying safe mansion placement for "..hub.name)
                        createEvent(60000,"VluBlackSunMansion","retrySpawn",nil,tostring(i)..":1")
                    end
                    -- Static scenery cannot be collected as free market stock.
                    for _,prop in ipairs({{"object/static/item/item_chair_modern_loveseat_s01.iff",-3},
                        {"object/static/item/item_chair_cafe_s01.iff",3}}) do
                        spawnSceneObject(hub.planet,prop[1],point[1]+prop[2],getTerrainHeight(npc,point[1]+prop[2],point[3]),point[3],0,0)
                    end
                else printLuaError("Vlu Black Sun: contact spawn failed for "..hub.name) end
            else printLuaError("Vlu Black Sun: no safe lounge position for "..hub.name) end
        end
    end
end
function VluBlackSun:host(p,id)
    local npc=getSceneObject(id)
    if not self:ready(p) or npc==nil or CreatureObject(p):isInCombat() then return nil end
    if readData("VluBlackSun:host:"..id)==0 and readData(id..":VluMembershipRecruiter")~=2 then return nil end
    if SceneObject(p):getZoneName()~=SceneObject(npc):getZoneName()
        or SceneObject(p):getParentID()~=SceneObject(npc):getParentID()
        or not SceneObject(p):isInRangeWithObject(npc,8) or CreatureObject(npc):isDead() then return nil end
    return npc
end
function VluBlackSun:showMenu(p,args)
    local id=tonumber(args)
    local npc=id and self:host(p,id) or nil
    if npc==nil then return end
    self:rotateWeek(p); self:titles(p)
    local options={{"Accept a smuggling contract (25,000-credit bond)",0},
        {"Complete the active contract at its dead drop (use field communicator)",0},
        {"Cancel my contract (bond forfeited)",0},
        {"Buy intelligence: personal contraband cache (1,000 Black Sun faction points)",0},
        {"Claim last week's earned dividend (500,000 credits)",0}}
    for _,hub in ipairs(VluBlackSunData.hubs) do table.insert(options,{"Travel to "..hub.name.." - 10,000 credits",0}) end
    for _,item in ipairs(VluBlackSunData.market) do
        table.insert(options,{item.name.." - "..item.cost.." credits (rank "..VluFactionMembership.serviceRanks[item.rank]..")",0})
    end
    local day=math.floor(os.time()/86400)
    writeData(self:key(p,"menuHost"),id)
    table.insert(options,{"Criminal Turf Wars",0})
    table.insert(options,{"Contract Token Rewards and Collections",0})
    writeData(self:key(p,"menuUntil"),os.time()+60)
    writeData(self:key(p,"menuDay"),day)
    LuaSuiManager():sendListBox(npc,p,"Black Sun Syndicate",
        "Rank: "..VluBlackSunData.ranks[self:rank(p)][2]..". Merit: "..self:value(p,"merit")..
        ". This week's activity: "..self:value(p,"activity").."/100 for next week's dividend.\n\n"..
        "Four contracts per character per UTC day; complete within 30 minutes. Each pays 150,000 credits plus the returned bond and 25 merit. Death, resignation, cancellation or expiry forfeits the bond. "..
        "Use a Field Communicator at the waypoint to deliver. Syndicate travel is unavailable with cargo. "..
        "Stock rotates daily; purchase limits reset weekly. Today's contraband: "..VluBlackSunData.market[7+day%3].name..
        ". Services do not change your Rebel/Imperial allegiance.",
        2,"Cancel","","Choose",self.screenplayName,"onSelection",8,options)
end
function VluBlackSun:onSelection(p,sui,event,index)
    if p==nil or sui==nil or tonumber(event)~=0 then return end
    local npc=LuaSuiBox(sui):getUsingObject()
    local n=tonumber(index)
    if npc==nil or n==nil or n~=math.floor(n) or n<0 or n>=10+#VluBlackSunData.market then return end
    local id=SceneObject(npc):getObjectID()
    if readData(self:key(p,"menuHost"))~=id or readData(self:key(p,"menuUntil"))<os.time()
        or readData(self:key(p,"menuDay"))~=math.floor(os.time()/86400) then return end
    deleteData(self:key(p,"menuHost")); deleteData(self:key(p,"menuUntil"))
    createEvent(1,self.screenplayName,"action",p,id..":"..n)
end
function VluBlackSun:action(p,args)
    local id,n=string.match(args or "","^(%d+):(%d+)$")
    id,n=tonumber(id),tonumber(n)
    if id==nil or self:host(p,id)==nil then return end
    if n==9+#VluBlackSunData.market then VluFactionPrestige:showMenu(p,string.format('%d:black_sun',id))
    elseif n==8+#VluBlackSunData.market then VluCriminalTurf:showMenu(p,string.format('%d:black_sun',id))
    elseif n==0 then self:startContract(p,id)
    elseif n==1 then self:message(p,"Use your Field Communicator at the orange contract waypoint to deliver.")
    elseif n==2 then self:cancelContract(p)
    elseif n==3 then self:buyIntel(p,id)
    elseif n==4 then self:dividend(p)
    elseif n>=5 and n<=7 then self:travel(p,n-4)
    elseif n>=8 then self:purchase(p,n-7) end
end
function VluBlackSun:waypoint(p,kind,planet,x,y,name)
    local ghost=CreatureObject(p):getPlayerObject()
    local old=self:value(p,kind.."Waypoint")
    if old~=0 then PlayerObject(ghost):removeWaypoint(old,true) end
    local id=PlayerObject(ghost):addWaypoint(planet,name,"Black Sun operation",x,y,WAYPOINTORANGE,true,true,0,0)
    self:save(p,kind.."Waypoint",id or 0)
end
function VluBlackSun:clearWaypoint(p,kind)
    local id=self:value(p,kind.."Waypoint")
    local ghost=CreatureObject(p):getPlayerObject()
    if id~=0 and ghost~=nil then PlayerObject(ghost):removeWaypoint(id,true) end
    self:save(p,kind.."Waypoint",0)
end
function VluBlackSun:route(p) return VluBlackSunData.routes[self:value(p,"contractRoute")] end
function VluBlackSun:near(p,planet,x,y,distance)
    if SceneObject(p):getZoneName()~=planet or SceneObject(p):getParentID()~=0 then return false end
    local dx,dy=SceneObject(p):getWorldPositionX()-x,SceneObject(p):getWorldPositionY()-y
    return dx*dx+dy*dy<=distance*distance
end
function VluBlackSun:startContract(p,id)
    local d=VluBlackSunData
    if self:value(p,"contractRoute")~=0 then self:message(p,"Finish or cancel your active contract first."); return end
    if self:value(p,"contractReady")>os.time() then self:message(p,"Your next contract is not available yet."); return end
    local day=math.floor(os.time()/86400)
    local count=self:value(p,"contractDay")==day and self:value(p,"contractCount") or 0
    if count>=d.contractsPerDay then self:message(p,"Today's four contract attempts are used. Rejoining does not reset them."); return end
    if not self:funds(p,d.bond) then self:message(p,"The contract requires a 25,000-credit bond."); return end
    local hub=readData("VluBlackSun:host:"..id)
    if hub==0 then hub=1 end
    local route=d.routes[hub]
    -- Give a safe, real outdoor destination, never an unchecked coordinate.
    local point=getSpawnPoint(route.planet,route.x,route.y,10,route.radius or 60,false)
    if point==nil or getCityRegionAt(route.planet,point[1],point[3])~=nil
        or getPlayerCitySpawnStatus(route.planet,point[1],point[3])~=0 then self:message(p,"That route is unavailable. No bond charged."); return end
    if not self:beginTransaction(p,1) then return end
    self:debit(p,d.bond)
    self:save(p,"contractDay",day); self:save(p,"contractCount",count+1)
    self:save(p,"contractRoute",hub); self:save(p,"contractStart",os.time())
    self:save(p,"contractEnd",os.time()+d.contractSeconds)
    self:save(p,"contractX",point[1]); self:save(p,"contractY",point[3])
    self:save(p,"ambush",getRandomNumber(1,100)<=40 and 1 or 0)
    self:save(p,"pending",0)
    self:waypoint(p,"contract",route.planet,point[1],point[3],"Black Sun - "..route.name)
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
    createObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
    self:message(p,"Sealed cargo entrusted to you. Deliver using your Field Communicator within 30 minutes. Rival interception is possible; cargo is recorded in your contract ledger, not a tradable item.")
    self:schedule(p)
end
function VluBlackSun:cancelContract(p)
    if self:value(p,"contractRoute")==0 then return end
    self:save(p,"contractRoute",0)
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
    self:save(p,"contractReady",os.time()+VluBlackSunData.contractCooldown)
    self:clearWaypoint(p,"contract"); self:clearAmbush(p)
    self:message(p,"Contract closed; its bond is forfeited. A new attempt is available in ten minutes.")
end
function VluBlackSun:deliver(p)
    local route=self:route(p)
    if route==nil then self:message(p,"You do not have an active contract."); return end
    if os.time()>self:value(p,"contractEnd") then self:cancelContract(p); return end
    if CreatureObject(p):isInCombat() or not self:near(p,route.planet,self:value(p,"contractX"),self:value(p,"contractY"),15)
        or os.time()-self:value(p,"contractStart")<VluBlackSunData.contractMinimumSeconds then
        self:message(p,"Reach the dead drop, leave combat, and allow at least three minutes for the receiving team."); return
    end
    local pay=VluBlackSunData.payment+VluBlackSunData.bond
    if not self:creditRoom(p,pay) or not self:beginTransaction(p,2) then return end
    -- Invalidate the attempt before granting either credits or progression.
    self:save(p,"contractRoute",0)
    self:save(p,"contractReady",os.time()+VluBlackSunData.contractCooldown)
    dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
    CreatureObject(p):addBankCredits(pay,true)
    self:earn(p,VluBlackSunData.merit)
    PlayerObject(CreatureObject(p):getPlayerObject()):increaseFactionStanding("black_sun",250)
    VluFactionPrestige:earned(p,"black_sun",2)
    self:save(p,"pending",0); self:clearWaypoint(p,"contract"); self:clearAmbush(p)
    self:message(p,"Delivery accepted: 150,000 credits, returned bond, 25 merit and 250 Black Sun faction points.")
end
function VluBlackSun:purchase(p,i)
    local item=VluBlackSunData.market[i]
    if item==nil then return end
    if self:rank(p)<VluFactionMembership.serviceRanks[item.rank] then self:message(p,"That purchase requires a higher syndicate rank."); return end
    local day=math.floor(os.time()/86400)
    if item.rotation~=nil and day%3~=item.rotation then self:message(p,"That contraband is not in today's shipment."); return end
    local key="purchase:"..i
    local count=self:value(p,key..":week")==self:week() and self:value(p,key..":count") or 0
    if item.limit~=nil and count>=item.limit then self:message(p,"You have reached that item's weekly limit."); return end
    if not self:funds(p,item.cost) then self:message(p,"Insufficient credits. Nothing charged."); return end
    local inv=self:inventory(p)
    if inv==nil or not self:beginTransaction(p,100+i) then return end
    local obj=giveItem(inv,item.template,-1)
    if obj==nil then self:save(p,"pending",0); self:message(p,"Delivery failed. Nothing charged."); return end
    self:save(p,"pendingObject",SceneObject(obj):getObjectID())
    self:debit(p,item.cost)
    SceneObject(obj):setCustomObjectName(item.name)
    if item.palette then
        -- Use supported palette variables and validate their range, not an
        -- unverified custom appearance or malformed client customization string.
        for _,var in ipairs({"/private/index_color_1","/private/index_color_2"}) do
            local colors=TangibleObject(obj):getPaletteColorCount(var)
            if colors>0 then TangibleObject(obj):setCustomizationVariable(var,math.min(colors-1,var:sub(-1)=="1" and 0 or 8)) end
        end
    end
    self:save(p,key..":week",self:week()); self:save(p,key..":count",count+1)
    self:save(p,"pending",0)
    self:message(p,"Purchased "..item.name..".")
end
function VluBlackSun:dividend(p)
    self:rotateWeek(p)
    local week=self:week()-1
    if self:value(p,"dividendWeek")>=week or self:value(p,"previousActivity")<VluBlackSunData.dividendRequired then
        self:message(p,"Earn at least 100 activity merit in a Monday-to-Sunday UTC week, then claim once during the following week. Login alone earns nothing."); return
    end
    if not self:creditRoom(p,VluBlackSunData.dividendCredits) or not self:beginTransaction(p,3) then return end
    self:save(p,"dividendWeek",week)
    CreatureObject(p):addBankCredits(VluBlackSunData.dividendCredits,true)
    self:save(p,"pending",0); self:message(p,"Your earned weekly dividend of 500,000 credits has been deposited.")
end
function VluBlackSun:travel(p,i)
    return VluBlackSunMansion:enter(p,i)
end
function VluBlackSun:buyIntel(p,id)
    if self:value(p,"intelEnd")>os.time() then self:message(p,"Recover your existing cache first."); return end
    local day=math.floor(os.time()/86400)
    if self:value(p,"intelDay")==day then self:message(p,"Your intelligence contact has no more reliable leads today."); return end
    local ghost=CreatureObject(p):getPlayerObject()
    if PlayerObject(ghost):getFactionStanding("black_sun")<VluBlackSunData.intelligenceCost then self:message(p,"This lead costs 1,000 Black Sun faction points."); return end
    local hub=readData("VluBlackSun:host:"..id); if hub==0 then hub=1 end
    local route=VluBlackSunData.routes[hub]
    local point=getSpawnPoint(route.planet,route.x,route.y,200,route.radius or 400,false)
    if point==nil or getCityRegionAt(route.planet,point[1],point[3])~=nil
        or getPlayerCitySpawnStatus(route.planet,point[1],point[3])~=0 then self:message(p,"No reliable lead is available. No points charged."); return end
    if not self:beginTransaction(p,5) then return end
    PlayerObject(ghost):decreaseFactionStanding("black_sun",VluBlackSunData.intelligenceCost)
    self:save(p,"intelDay",day); self:save(p,"intelRoute",hub)
    self:save(p,"intelX",point[1]); self:save(p,"intelY",point[3])
    self:save(p,"intelEnd",os.time()+VluBlackSunData.intelligenceSeconds)
    self:save(p,"intelLoot",getRandomNumber(1,#VluBlackSunData.cacheLoot))
    self:save(p,"pending",0)
    self:waypoint(p,"intel",route.planet,point[1],point[3],"Black Sun - Intercepted Cache Coordinates")
    self:message(p,"Your contact has intercepted a sealed shipment. Reach the orange waypoint within 20 minutes and use Recover Cache on your Field Communicator.")
end
function VluBlackSun:recoverCache(p)
    local route=VluBlackSunData.routes[self:value(p,"intelRoute")]
    if route==nil or self:value(p,"intelEnd")<os.time() then
        self:clearWaypoint(p,"intel")
        self:message(p,"You have no current intelligence lead."); return
    end
    if CreatureObject(p):isInCombat() or not self:near(p,route.planet,self:value(p,"intelX"),self:value(p,"intelY"),10) then
        self:message(p,"Recover the cache at its waypoint while out of combat."); return
    end
    local item=VluBlackSunData.cacheLoot[self:value(p,"intelLoot")]
    local inv=self:inventory(p)
    if item==nil or inv==nil or not self:beginTransaction(p,6) then return end
    local obj=giveItem(inv,item.template,-1)
    if obj==nil then self:save(p,"pending",0); return end
    self:save(p,"pendingObject",SceneObject(obj):getObjectID())
    self:save(p,"intelRoute",0); self:save(p,"intelEnd",0)
    SceneObject(obj):setCustomObjectName(item.name)
    self:earn(p,10); self:save(p,"pending",0); self:clearWaypoint(p,"intel")
    self:message(p,"Recovered "..item.name.." and earned 10 merit.")
end
function VluBlackSun:schedule(p)
    if readData(self:key(p,"polling"))~=0 then return end
    writeData(self:key(p,"polling"),1)
    createEvent(5000,self.screenplayName,"tick",p,"")
end
function VluBlackSun:clearAmbush(p)
    for i=1,2 do
        local key=self:key(p,"ambusher:"..i)
        local mob=getSceneObject(readData(key))
        deleteData(key)
        if mob~=nil then SceneObject(mob):destroyObjectFromWorld() end
    end
end
function VluBlackSun:tick(p)
    if p==nil then return end
    deleteData(self:key(p,"polling"))
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost==nil or not PlayerObject(ghost):isOnline() then self:clearAmbush(p); self:clearBackup(p); return end
    if not self:member(p) or CreatureObject(p):isDead() then self:cancelContract(p); self:clearBackup(p); return end
    local route=self:route(p)
    if route~=nil then
        if os.time()>self:value(p,"contractEnd") then self:cancelContract(p)
        elseif self:value(p,"ambush")==1 and not CreatureObject(p):isRidingMount()
            and self:near(p,route.planet,self:value(p,"contractX"),self:value(p,"contractY"),500)
            and os.time()-self:value(p,"contractStart")>60 then
            self:save(p,"ambush",0) -- at most once per attempt, even across relogs
            for i=1,2 do
                local point=getSpawnPoint(route.planet,SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),24,40,false)
                if point~=nil and getCityRegionAt(route.planet,point[1],point[3])==nil
                    and getPlayerCitySpawnStatus(route.planet,point[1],point[3])==0 then
                    local mob=spawnMobile(route.planet,"vlu_black_sun_interceptor",-1,point[1],point[2],point[3],0,0)
                    if mob~=nil then
                        writeData(self:key(p,"ambusher:"..i),SceneObject(mob):getObjectID())
                        CreatureObject(mob):engageCombat(p)
                        createEvent(600000,self.screenplayName,"despawnTemporary",mob,"")
                    end
                end
            end
            self:message(p,"Rival syndicate interceptors have found your cargo!")
        end
    end
    self:updateBackup(p)
    if self:route(p)~=nil or readData(self:key(p,"backup"))~=0 then self:schedule(p) end
end
function VluBlackSun:onLogin(p)
    VluBlackSunMansion:recover(p)
    if self:member(p) then self:titles(p) end
    if self:value(p,"intelEnd")<os.time() then self:clearWaypoint(p,"intel") end
    if self:route(p)~=nil then
        dropObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"onContractDeath",p)
        self:schedule(p)
    end
end
function VluBlackSun:onResign(p)
    VluBlackSunMansion:recover(p)
    self:cancelContract(p)
    self:clearBackup(p)
    deleteData(self:key(p,"menuHost"))
    self:clearFieldMenu(p)
end
function VluBlackSun:onLogout(p)
    VluBlackSunMansion:recover(p)
    self:clearAmbush(p)
    self:clearBackup(p)
    deleteData(self:key(p,"menuHost"))
    self:clearFieldMenu(p)
end
function VluBlackSun:onContractDeath(p)
    if p~=nil then self:cancelContract(p) end
    return 1
end
function VluBlackSun:despawnTemporary(p)
    if p~=nil then SceneObject(p):destroyObjectFromWorld() end
end
function VluBlackSun:clearBackup(p)
    local key=self:key(p,"backup")
    deleteData(self:key(p,"backupCombat"))
    local mob=getSceneObject(readData(key)); deleteData(key)
    if mob~=nil then SceneObject(mob):destroyObjectFromWorld() end
end
function VluBlackSun:backup(p)
    if self:rank(p)<VluFactionMembership.serviceRanks[2] or self:value(p,"backupReady")>os.time() or SceneObject(p):getParentID()~=0 then
        self:message(p,"Backup requires Operative rank, open ground, and a recovered 30-minute cooldown."); return
    end
    local point=getSpawnPoint(SceneObject(p):getZoneName(),SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),4,12,false)
    if point==nil then return end
    self:clearBackup(p)
    local mob=spawnMobile(SceneObject(p):getZoneName(),"vlu_black_sun_enforcer",-1,point[1],point[2],point[3],0,0)
    if mob==nil then return end
    if not CreatureObject(p):bindBlackSunSupport(mob) then SceneObject(mob):destroyObjectFromWorld(); return end
    self:save(p,"backupReady",os.time()+1800)
    writeData(self:key(p,"backup"),SceneObject(mob):getObjectID())
    writeData(self:key(p,"backupUntil"),os.time()+120)
    createEvent(120000,self.screenplayName,"despawnTemporary",mob,"")
    AiAgent(mob):setFollowObject(p); AiAgent(mob):setAiTemplate("escort")
    self:message(p,"An enforcer will support your attacks against hostile wild NPCs for two minutes. They cannot attack players or pets.")
    self:schedule(p)
end
function VluBlackSun:updateBackup(p)
    local mob=getSceneObject(readData(self:key(p,"backup")))
    if mob==nil then deleteData(self:key(p,"backup")); return end
    if not self:ready(p) or os.time()>=readData(self:key(p,"backupUntil")) or CreatureObject(mob):isDead()
        or SceneObject(p):getZoneName()~=SceneObject(mob):getZoneName() or SceneObject(p):getParentID()~=0
        or SceneObject(p):getDistanceTo(mob)>80 then self:clearBackup(p); return end
    local target=getSceneObject(CreatureObject(p):getTargetID())
    if target~=nil and target~=mob and CreatureObject(p):isInCombat()
        and CreatureObject(p):canUseBlackSunCombatTarget(target,true) then
        if readData(self:key(p,"backupCombat"))==0 then
            -- Escort is movement-only: restore the normal combat tree first.
            AiAgent(mob):setAiTemplate("")
            writeData(self:key(p,"backupCombat"),1)
        end
        CreatureObject(mob):engageCombat(target)
    else
        CreatureObject(mob):clearCombatState(true)
        AiAgent(mob):setFollowObject(p)
        if readData(self:key(p,"backupCombat"))~=0 then AiAgent(mob):setAiTemplate("escort") end
        deleteData(self:key(p,"backupCombat"))
    end
end
function VluBlackSun:fieldHost(p,id)
    local obj=id and getSceneObject(id)
    if not self:ready(p) or not PlayerObject(CreatureObject(p):getPlayerObject()):isOnline()
        or obj==nil or not SceneObject(obj):isASubChildOf(p)
        or SceneObject(obj):getTemplateObjectPath()~="object/tangible/loot/misc/vlu_black_sun_communicator.iff" then return nil end
    return obj
end
function VluBlackSun:clearFieldMenu(p)
    deleteData(self:key(p,"fieldMenuHost")); deleteData(self:key(p,"fieldMenuUntil"))
end
function VluBlackSun:showFieldMenu(p,args)
    local id=tonumber(args); local obj=self:fieldHost(p,id)
    if obj==nil then return end
    -- Match the Death Watch communicator: bind server-owned item IDs to this
    -- opening and preserve generation across cancellation/logout.
    local generation=readData(self:key(p,"fieldMenuGeneration"))+1
    writeData(self:key(p,"fieldMenuGeneration"),generation)
    writeData(self:key(p,"fieldMenuHost"),id); writeData(self:key(p,"fieldMenuUntil"),os.time()+60)
    local opts={}
    for _,label in ipairs({"Deliver Smuggled Cargo","Recover Intelligence Cache","Call Criminal Backup",
        "Dirty Tricks (Selected Target)","Syndicate Progress and Ability Details","Paint selected armor: Thug",
        "Paint selected armor: Henchman","Paint selected armor: Guard","Paint selected armor: Assassin","Criminal Turf Wars"}) do
        table.insert(opts,{label,generation})
    end
    LuaSuiManager():sendListBox(obj,p,"Black Sun Field Communicator",
        "Choose a field action. Existing rank, contract and recharge requirements still apply.",
        2,"Cancel","","Choose",self.screenplayName,"onFieldSelection",0,opts)
end
function VluBlackSun:onFieldSelection(p,sui,event,index)
    if p==nil or sui==nil then return end
    local box=LuaSuiListBox(sui); local host=box:getUsingObject()
    if host==nil or box:getMenuSize()~=10 or box:getMenuObjectID(0)~=readData(self:key(p,"fieldMenuGeneration"))
        or SceneObject(host):getObjectID()~=readData(self:key(p,"fieldMenuHost")) then return end
    local expires=readData(self:key(p,"fieldMenuUntil"))
    self:clearFieldMenu(p)
    local n=tonumber(index)
    if tonumber(event)~=0 or expires<os.time() or n==nil or n~=math.floor(n) or n<0 or n>=10
        or self:fieldHost(p,SceneObject(host):getObjectID())==nil then return end
    local action=n==9 and 30 or 20+n
    createEvent(1,self.screenplayName,"fieldAction",p,string.format("%d:%d",SceneObject(host):getObjectID(),action))
end
function VluBlackSun:fieldAction(p,args)
    local id,n=string.match(args or "","^(%d+):(%d+)$")
    local obj=self:fieldHost(p,tonumber(id))
    n=tonumber(n)
    if obj==nil then return end
    if n==20 then self:deliver(p)
    elseif n==21 then self:recoverCache(p)
    elseif n==22 then self:backup(p)
    elseif n==23 then CreatureObject(p):useBlackSunDirtyTricks()
    elseif n==24 then
        self:message(p,"Rank: "..VluBlackSunData.ranks[self:rank(p)][2].."; merit "..self:value(p,"merit")..". Dirty Tricks: Operative rank, -25 accuracy for 8 seconds, 90-second recharge and 30-second target immunity; normal legal targets only, within 16m and sight. Backup is PvE-only.")
    elseif n~=nil and n>=25 and n<=28 then VluFactionArmorPaint:queue(p,obj,"black_sun",n-24)
    elseif n==30 then VluCriminalTurf:showMenu(p,string.format('%d:black_sun',SceneObject(obj):getObjectID())) end
end
VluBlackSunContactMenu={}
function VluBlackSunContactMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Black Sun Syndicate Services")
end
function VluBlackSunContactMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then createEvent(1,"VluBlackSun","showMenu",p,tostring(SceneObject(obj):getObjectID())) end
    return 0
end
VluBlackSunCommunicatorMenu={}
function VluBlackSunCommunicatorMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Activate Field Communicator")
end
function VluBlackSunCommunicatorMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then
        createEvent(1,"VluBlackSun","showFieldMenu",p,string.format("%d",SceneObject(obj):getObjectID()))
    end
    return 0
end
