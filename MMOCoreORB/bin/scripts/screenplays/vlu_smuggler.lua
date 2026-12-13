includeFile("vlu_smuggler_data.lua")
local D=VluSmugglerData
local Policy=dofile("scripts/screenplays/vlu_smuggler_policy.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluSmuggler=ScreenPlay:new{screenplayName="VluSmuggler"}
registerScreenPlay("VluSmuggler",true)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function key(p,k) return "VluSmuggler:"..id(p)..":"..k end
local function hub(i) return getSceneObject(readData("VluSmuggler:hub:"..i)) end
function VluSmuggler:message(p,text) CreatureObject(p):sendSystemMessage("Underworld: "..text) end
function VluSmuggler:ready(p)
    return p~=nil and SceneObject(p):isPlayerCreature() and CreatureObject(p):canUseSmugglerService()
end
function VluSmuggler:load(p)
    local raw=readScreenPlayData(p,self.screenplayName,"ledger")
    local s=raw and raw~="" and Codec.decode(raw) or Policy.new(os.time())
    if not Policy.valid(s) then self:message(p,"Your contract ledger needs staff verification. No transaction was made.");return nil end
    s.heat=Policy.heat(s.heat,s.heatAt,os.time())
    if os.time()-s.heatAt>=600 then s.heatAt=os.time() end
    return s,raw
end
function VluSmuggler:save(p,s)
    assert(Policy.valid(s),"Invalid Smuggler ledger")
    writeScreenPlayData(p,self.screenplayName,"ledger",assert(Codec.encode(s)))
end
function VluSmuggler:near(p,obj,distance)
    return p and obj and SceneObject(p):getParentID()==0 and SceneObject(obj):getParentID()==0
        and SceneObject(p):getZoneName()==SceneObject(obj):getZoneName()
        and SceneObject(p):isInRangeWithObject(obj,distance)
end
function VluSmuggler:contact(p)
    for i=1,#D.hubs do if self:near(p,hub(i),12) then return i end end
end
function VluSmuggler:funds(p,n)
    local c=CreatureObject(p)
    return c:getBankCredits()>=0 and c:getCashCredits()>=0 and c:getBankCredits()+c:getCashCredits()>=n
end
function VluSmuggler:debit(p,n)
    local c=CreatureObject(p);local bank=math.min(c:getBankCredits(),n)
    c:subtractBankCredits(bank);c:subtractCashCredits(n-bank)
end
function VluSmuggler:start()
    for i,row in ipairs(D.hubs) do
        if isZoneEnabled(row.planet) then createEvent(60000,self.screenplayName,"place",nil,i..":0") end
    end
end
function VluSmuggler:place(_,args)
    local i,attempt=args:match("^(%d+):(%d+)$");i,attempt=tonumber(i),tonumber(attempt)
    local row=D.hubs[i];if not row then return end
    if hub(i) and getSceneObject(readData("VluSmuggler:terminal:"..i)) then return end
    local function retry()
        if attempt<10 then createEvent(30000,self.screenplayName,"place",nil,i..":"..(attempt+1))
        else printLuaError("Vlu Smuggler: contact or terminal unavailable on "..row.planet) end
    end
    local npc=hub(i)
    if not npc then
        local at=getSpawnPoint(row.planet,row.x,row.y,250,2500,false)
        if not self:safePoint(row.planet,at) then retry();return end
        npc=spawnMobile(row.planet,"vlu_smuggler_contact",-1,at[1],at[2],at[3],0,0)
        if not npc then retry();return end
        SceneObject(npc):setCustomObjectName(row.name.." - Underworld Contact")
        SceneObject(npc):setObjectMenuComponent("VluSmugglerContactMenu")
        writeData("VluSmuggler:hub:"..i,SceneObject(npc):getObjectID())
    end
    local terminalAt=getSpawnPoint(row.planet,SceneObject(npc):getWorldPositionX(),SceneObject(npc):getWorldPositionY(),3,6,false)
    if self:safePoint(row.planet,terminalAt) then
        local terminal=spawnSceneObject(row.planet,"object/tangible/terminal/vlu_smuggler_shipping.iff",terminalAt[1],terminalAt[2],terminalAt[3],0,0)
        if terminal then
            SceneObject(terminal):setCustomObjectName("Underworld Shipping Terminal")
            writeData("VluSmuggler:terminal:"..i,SceneObject(terminal):getObjectID())
            print("Vlu Smuggler: contact and shipping terminal ready on "..row.planet)
            return
        end
    end
    retry()
end
function VluSmuggler:safePoint(planet,at)
    return type(at)=="table" and #at==3 and not (at[1]==0 and at[2]==0 and at[3]==0)
        and getCityRegionAt(planet,at[1],at[3])==nil and getPlayerCitySpawnStatus(planet,at[1],at[3])==0
end
function VluSmuggler:waypoint(p,s,planet,x,y,label)
    local ghost=CreatureObject(p):getPlayerObject()
    if s.waypoint and s.waypoint~=0 then PlayerObject(ghost):removeWaypoint(s.waypoint,true) end
    s.waypoint=PlayerObject(ghost):addWaypoint(planet,label,"Underworld contract",x,y,WAYPOINTORANGE,true,true,0,0) or 0
    self:save(p,s)
end
function VluSmuggler:titles(p,s)
    for _,row in ipairs(D.titles) do
        if s.reputation>=row[1] and not CreatureObject(p):hasSkill(row[2]) then awardSkill(p,row[2]) end
    end
end
function VluSmuggler:bindMenu(p,actions,options)
    local serial=readData(key(p,"menuSerial"))+1
    assert(serial<1000000000,"Smuggler menu serial exhausted")
    writeData(key(p,"menuSerial"),serial)
    for i,row in ipairs(options) do row[2]=serial*100+i end
    writeStringSharedMemory(key(p,"menu"),assert(Codec.encode(actions)))
    writeData(key(p,"menuUntil"),os.time()+60)
end
function VluSmuggler:showMenu(p)
    if not self:ready(p) then return end
    local s=self:load(p);if not s then return end
    local actions={};local options={}
    local function add(label,action) options[#options+1]={label,0};actions[tostring(#options)]=action end
    add("Refresh route waypoint","waypoint")
    add("Deliver cargo at destination contact","deliver")
    add("Cancel current shipment (bond forfeited)","cancel")
    add("Bribe customs inspection - 200,000 credits","inspection")
    add("Bluff customs (one attempt; failure brings an extra enforcer)","customsbluff")
    add("Conceal cargo (one attempt; failure brings an extra enforcer)","customsconceal")
    add("Fight the customs inspection (extra enforcer)","customsfight")
    add("Safehouse: reduce Heat by 20 - 100,000 credits","laylow")
    add("Safehouse travel to next contact - 25,000 credits (no cargo or bounty)","travel")
    add("Slice shipping terminal: reroute cargo (Slicing I, one chip)","slice:1")
    add("Slice shipping terminal: bypass customs (Slicing III, one chip)","slice:2")
    add("Slice shipping terminal: bonus dispatch (Slicing IV, one chip, extra commander)","slice:3")
    for i,row in ipairs(D.contracts) do add("Contract: "..row.name.." (reputation "..row.reputation..")","offer:"..i) end
    for i,row in ipairs(D.hubs) do if hub(i) then add("Find contact: "..row.name.." ("..row.planet..")","find:"..i) end end
    for i,row in ipairs(D.rewards) do add(row.name.." - "..row.cost.." underworld marks","buy:"..i) end
    self:bindMenu(p,actions,options)
    local row=D.contracts[s.contract]
    LuaSuiManager():sendListBox(p,p,"Underworld Network",
        "Reputation: "..s.reputation.." | Marks: "..s.marks.." | Heat: "..s.heat.."/100\n"..
        "Contract: "..(row and row.name or "None").." | Stage: "..s.phase.."\n\n"..
        "Accept contracts at a contact, travel to the marked interception site, defeat BOTH elite waves, then deliver to the destination contact. "..
        "Enemies are level 350 with Heavy armor; commanders are level 400. Higher-tier, high-Heat and crew routes add enemies. "..
        "Four attempts per UTC day, 30-minute deadline, minimum three-minute journey. All routes require a 100,000-credit refundable success bond. "..
        "Contested routes additionally fund a NONREFUNDABLE 250,000-credit PvP bounty lasting 30 minutes even after delivery or cancellation. "..
        "Heat decays by five per ten minutes; it does not itself authorize PvP. Crew operation rewards go to the accepting courier only.",
        2,"Cancel","","Choose",self.screenplayName,"selection",32,options)
end
function VluSmuggler:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index)
    if not n or n~=math.floor(n) or n<0 or readData(key(p,"menuUntil"))<os.time() then return end
    local box=LuaSuiListBox(sui)
    if n>=box:getMenuSize() or box:getMenuObjectID(n)~=readData(key(p,"menuSerial"))*100+n+1 then return end
    local choices=Codec.decode(readStringSharedMemory(key(p,"menu")) or "")
    local action=choices and choices[tostring(n+1)]
    deleteStringSharedMemory(key(p,"menu"));deleteData(key(p,"menuUntil"))
    if action then createEvent(1,self.screenplayName,"action",p,action) end
end
function VluSmuggler:action(p,action)
    if not self:ready(p) then return end
    local s,raw=self:load(p);if not s then return end
    if s.pending~="" then self:message(p,"A previous transaction needs reconciliation. No further changes made.");return end
    local command,n=action:match("^(%a+):(%d+)$");n=tonumber(n)
    if command=="offer" and D.contracts[n] then
        -- A second explicitly worded acceptance, including PvP, is mandatory.
        local row=D.contracts[n]
        local options={{"I accept these conditions",0}}
        self:bindMenu(p,{["1"]="accept:"..n},options)
        LuaSuiManager():sendListBox(p,p,row.name,
            "Success reward: "..row.credits.." credits, returned 100,000-credit bond and "..row.marks.." marks. "..
            "Death, expiry or cancellation forfeits the bond. Extremely dangerous mandatory encounters. "..
            (row.contested and "PVP WARNING: accepting also spends 250,000 credits on a player bounty against YOU for 30 minutes. Bounty Hunters can attack you. Delivery, cancellation, travel and logout do not cancel that exposure. The bounty deposit is NOT refunded." or
            "This contract does not add PvP exposure; any existing GCW, duel or bounty rights remain.")..
            (row.crew and " Up to six nearby group members are registered now. Only the accepting courier receives the payout." or " Only your own kills and your controlled pets count; use a Crew Operation for group assistance."),
            2,"Cancel","","Accept",self.screenplayName,"selection",32,options)
        return
    elseif command=="accept" then self:accept(p,s,n)
    elseif command=="find" and D.hubs[n] and hub(n) then
        local obj=hub(n)
        self:waypoint(p,s,D.hubs[n].planet,SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY(),D.hubs[n].name)
    elseif command=="buy" then self:buy(p,s,n)
    elseif command=="slice" then self:sliceTerminal(p,s,n)
    elseif action=="cancel" then self:close(p,s,"Shipment cancelled; bond forfeited. Existing PvP exposure is unchanged.")
    elseif action=="deliver" then self:deliver(p,s)
    elseif action=="waypoint" then self:routeWaypoint(p,s)
    elseif action=="customsbluff" or action=="customsconceal" or action=="customsfight" then
        if CreatureObject(p):isInCombat() or os.time()>=s.expires then return end
        local result=Policy.inspection(s,action:sub(8),CreatureObject(p):hasSkill("combat_smuggler_master"),getRandomNumber(1,100))
        if not result then return end
        s.inspection=result.inspection;s.heat=result.heat;s.heatAt=os.time()
        self:save(p,s)
        self:message(p,result.passed and "Customs cleared your cargo. Both mandatory interception waves still remain." or
            "Customs is hostile. Heat increased by 10 (maximum 100); an extra enforcer joins each interception wave. This decision cannot be retried.")
    elseif action=="inspection" then
        if s.phase~="transit" or s.inspection~=1 or CreatureObject(p):isInCombat() or not self:funds(p,200000) then return end
        if type(payVluSmugglerInspection)~="function" or SceneObject(p):getParentID()~=0 or os.time()>=s.expires then
            self:message(p,"Inspection payment is unavailable. No credits were spent.");return
        end
        s.inspection=2
        local after=Policy.valid(s) and Codec.encode(s)
        if not after or not payVluSmugglerInspection(p,raw,after) then
            self:message(p,"Inspection payment could not be committed. No credits were spent; refresh the menu before retrying.");return
        end
        self:message(p,"Inspection bribe accepted. The two mandatory interception waves still remain.")
    elseif action=="laylow" then
        if s.phase~="idle" or not self:contact(p) or CreatureObject(p):isInCombat() or s.heat==0 or not self:funds(p,100000) then return end
        s.pending="laylow";self:save(p,s);self:debit(p,100000);s.heat=math.max(0,s.heat-20);s.pending="";self:save(p,s)
        self:message(p,"Your contact has erased some leads. Heat reduced by 20. Outstanding bounties remain.")
    elseif action=="travel" then
        local source=self:contact(p);local destination=source and source%#D.hubs+1;local obj=destination and hub(destination)
        if s.phase~="idle" or not obj or CreatureObject(p):isInCombat() or not CreatureObject(p):canUseSmugglerTravel() or not self:funds(p,25000) then return end
        local at=getSpawnPoint(D.hubs[destination].planet,SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY(),3,8,false)
        if not self:safePoint(D.hubs[destination].planet,at) then return end
        s.pending="travel";self:save(p,s);self:debit(p,25000)
        SceneObject(p):switchZone(D.hubs[destination].planet,at[1],at[2],at[3],0)
        s.pending="";self:save(p,s)
    end
end
function VluSmuggler:accept(p,s,n)
    local row=D.contracts[n];local source=self:contact(p)
    if not row or not source or CreatureObject(p):isInCombat() then return end
    local allowed,reason=Policy.canAccept(s,row,os.time(),math.floor(os.time()/86400))
    if not allowed then self:message(p,reason);return end
    if row.blackSun and not VluFactionMembership:isMember(p,"black_sun") then return end
    local destination=source%#D.hubs+1;local contact=hub(destination)
    if not contact then self:message(p,"Destination contact unavailable. Nothing charged.");return end
    local at=getSpawnPoint(D.hubs[destination].planet,SceneObject(contact):getWorldPositionX(),SceneObject(contact):getWorldPositionY(),300,600,false)
    if not self:safePoint(D.hubs[destination].planet,at) then self:message(p,"No safe interception site is available. Nothing charged.");return end
    if not self:funds(p,D.bond+(row.contested and 250000 or 0)) then self:message(p,"Insufficient credits for this contract's deposits.");return end
    local crew={[id(p)]=true}
    if row.crew then
        local count=CreatureObject(p):getGroupSize()
        if count<2 or count>6 then self:message(p,"Crew Operations require a group of two to six players.");return end
        for i=0,count-1 do
            local member=CreatureObject(p):getGroupMember(i)
            if not member or not self:near(p,member,32) or not SceneObject(member):isPlayerCreature() then
                self:message(p,"Gather the entire crew at this contact first.");return
            end
            crew[id(member)]=true
        end
    end
    s.pending="accept:"..n;self:save(p,s)
    if row.contested and not CreatureObject(p):fundSmugglerBounty() then
        s.pending="";self:save(p,s);self:message(p,"Contested exposure unavailable. No contract bond charged.");return
    end
    self:debit(p,D.bond)
    local day=math.floor(os.time()/86400)
    s.count=s.day==day and s.count+1 or 1;s.day=day;s.generation=s.generation+1
    s.contract=n;s.source=source;s.destination=destination;s.started=os.time();s.expires=os.time()+D.duration
    s.phase="transit";s.wave=0;s.x=tostring(at[1]);s.y=tostring(at[3]);s.crew=crew;s.mobs={};s.slice=0;s.bonus=0
    s.heat=math.min(100,s.heat+row.heat);s.heatAt=os.time();s.inspection=getRandomNumber(1,100)<=s.heat and 1 or 0
    s.contestedUntil=row.contested and CreatureObject(p):getScreenPlayState("vluSmugglerBountyUntil") or 0
    s.pending="";self:save(p,s);self:routeWaypoint(p,s);self:schedule(p)
    dropObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
    createObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
    self:message(p,"Shipment accepted. Cargo is recorded in your contract ledger and cannot be traded. "..
        (s.inspection==1 and "A customs inspection is waiting: bluff, conceal your cargo, bribe it, use a pass, or fight. Bluff and conceal attempts are final; failure adds Heat and an enforcer to each wave." or "Proceed to your interception waypoint."))
end
function VluSmuggler:routeWaypoint(p,s)
    if s.phase=="idle" then return end
    local obj=hub(s.destination)
    if s.phase=="delivery" and obj then
        self:waypoint(p,s,D.hubs[s.destination].planet,SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY(),"Deliver contraband - "..D.hubs[s.destination].name)
    else self:waypoint(p,s,D.hubs[s.destination].planet,tonumber(s.x),tonumber(s.y),"Contraband interception site") end
end
function VluSmuggler:clearMobs(p,s)
    for who in pairs(s.mobs) do
        local obj=getSceneObject(tonumber(who))
        if obj and readStringSharedMemory(key(obj,"owner"))==id(p)..":"..s.generation then
            deleteStringSharedMemory(key(obj,"owner"));SceneObject(obj):destroyObjectFromWorld()
        end
    end
    s.mobs={}
end
function VluSmuggler:close(p,s,reason)
    if s.phase=="idle" then return end
    self:clearMobs(p,s)
    dropObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
    s.phase="idle";s.contract=0;s.ready=os.time()+D.cooldown;s.crew={}
    if s.waypoint and s.waypoint~=0 then PlayerObject(CreatureObject(p):getPlayerObject()):removeWaypoint(s.waypoint,true);s.waypoint=0 end
    self:save(p,s);self:message(p,reason)
end
function VluSmuggler:atSite(p,s,distance)
    if SceneObject(p):getParentID()~=0 or SceneObject(p):getZoneName()~=D.hubs[s.destination].planet then return false end
    local dx=SceneObject(p):getWorldPositionX()-tonumber(s.x);local dy=SceneObject(p):getWorldPositionY()-tonumber(s.y)
    return dx*dx+dy*dy<=distance*distance
end
function VluSmuggler:wave(p,s)
    local row=D.contracts[s.contract];local planet=D.hubs[s.destination].planet
    local count=2+row.tier+(s.heat>=60 and 1 or 0)+(row.crew and 3 or 0)+((s.inspection==1 or s.inspection==3) and 1 or 0)+(s.bonus==1 and 1 or 0)
    local points={}
    for i=1,count do
        local at=getSpawnPoint(planet,tonumber(s.x),tonumber(s.y),20,55,false)
        if not self:safePoint(planet,at) then return false end
        points[i]=at
    end
    s.wave=s.wave+1;s.phase="fight";s.mobs={}
    for i,at in ipairs(points) do
        local kind=s.wave==2 and i>=count-s.bonus and "commander" or ({"interceptor","inspector","rival"})[1+(i-1)%3]
        local mob=spawnMobile(planet,"vlu_smuggler_"..kind,-1,at[1],at[2],at[3],0,0)
        if not mob then self:clearMobs(p,s);return false end
        s.mobs[id(mob)]=true
        writeStringSharedMemory(key(mob,"owner"),id(p)..":"..s.generation)
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        createEvent(D.duration*1000,self.screenplayName,"despawn",mob,"")
        CreatureObject(mob):engageCombat(p)
    end
    self:save(p,s);self:message(p,"Interception wave "..s.wave.."/2: defeat all "..count.." enemies.")
    return true
end
function VluSmuggler:killed(mob,killer)
    if not mob then return 1 end
    local token=readStringSharedMemory(key(mob,"owner")) or "";deleteStringSharedMemory(key(mob,"owner"))
    local owner,generation=token:match("^(%d+):(%d+)$");local p=owner and getSceneObject(tonumber(owner))
    if killer and not SceneObject(killer):isPlayerCreature() then
        killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
    end
    if p then createEvent(1,self.screenplayName,"creditKill",p,generation..":"..id(mob)..":"..(killer and id(killer) or "0")) end
    return 1
end
function VluSmuggler:creditKill(p,args)
    if not self:ready(p) then return end
    local generation,mob,who=args:match("^(%d+):(%d+):(%d+)$");local s=self:load(p)
    if not s or s.phase~="fight" or s.generation~=tonumber(generation) or not s.mobs[mob] then return end
    if not s.crew[who] or not self:atSite(p,s,160) then self:close(p,s,"Outside intervention or leaving the operation invalidated this shipment.");return end
    s.mobs[mob]=nil
    if next(s.mobs)==nil then
        if s.wave<2 then
            if not self:wave(p,s) then self:close(p,s,"Counterattack could not deploy; contract closed.");return end
        else s.phase="delivery";self:message(p,"Both waves defeated. Deliver to the destination contact.");self:routeWaypoint(p,s) end
    end
    self:save(p,s)
end
function VluSmuggler:deliver(p,s)
    local row=D.contracts[s.contract]
    if not row or s.phase~="delivery" or os.time()>=s.expires or os.time()-s.started<D.minimum
        or not self:near(p,hub(s.destination),12) or CreatureObject(p):isInCombat() then return end
    if s.contestedUntil>0 and CreatureObject(p):getScreenPlayState("vluSmugglerBountyCredits")==0 then
        self:close(p,s,"The interception bounty was collected; shipment failed.");return
    end
    local pay=math.floor(row.credits*(s.bonus==1 and 1.25 or 1))+D.bond
    local marks=row.marks+(s.bonus==1 and 5 or 0)
    if CreatureObject(p):getBankCredits()+pay>2000000000 then self:message(p,"Make room in your bank balance first.");return end
    s.pending="delivery:"..s.generation;s.phase="idle";s.ready=os.time()+D.cooldown;self:save(p,s)
    CreatureObject(p):addBankCredits(pay,true)
    s.reputation=math.min(1000000,s.reputation+marks);s.marks=math.min(1000000,s.marks+marks)
    s.contract=0;s.pending="";s.crew={};self:save(p,s);self:titles(p,s)
    dropObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
    if s.waypoint and s.waypoint~=0 then PlayerObject(CreatureObject(p):getPlayerObject()):removeWaypoint(s.waypoint,true);s.waypoint=0;self:save(p,s) end
    self:message(p,"Delivery paid "..pay.." credits including bond, plus "..marks.." reputation and underworld marks. Outstanding bounties are unchanged.")
end
function VluSmuggler:sliceTerminal(p,s,n)
    local skills={[1]="combat_smuggler_slicing_01",[2]="combat_smuggler_slicing_03",[3]="combat_smuggler_slicing_04"}
    local source=self:contact(p)
    local terminal=source and getSceneObject(readData("VluSmuggler:terminal:"..source))
    if not skills[n] or not source or not self:near(p,terminal,12) or s.phase~="transit" or s.slice~=0
        or CreatureObject(p):isInCombat() or not CreatureObject(p):hasSkill(skills[n]) then return end
    if n==2 and s.inspection~=1 then self:message(p,"There is no active inspection to bypass.");return end
    local dest,at
    if n==1 then
        dest=s.destination%#D.hubs+1;if dest==s.source then dest=dest%#D.hubs+1 end
        local target=hub(dest);if not target then return end
        at=getSpawnPoint(D.hubs[dest].planet,SceneObject(target):getWorldPositionX(),SceneObject(target):getWorldPositionY(),300,600,false)
        if not self:safePoint(D.hubs[dest].planet,at) then return end
    end
    local inv=SceneObject(p):getSlottedObject("inventory");local chip
    if not inv then return end
    for i=0,SceneObject(inv):getContainerObjectsSize()-1 do
        local obj=SceneObject(inv):getContainerObject(i)
        if obj and SceneObject(obj):getTemplateObjectPath()=="object/tangible/loot/misc/vlu_smuggler_slice_chip.iff" then chip=obj;break end
    end
    if not chip then self:message(p,"An Encrypted Slicing Chip is required in your main inventory.");return end
    s.pending="slice:"..id(chip);self:save(p,s)
    SceneObject(chip):destroyObjectFromWorld();SceneObject(chip):destroyObjectFromDatabase()
    s.slice=n
    if n==1 then s.destination=dest;s.x=tostring(at[1]);s.y=tostring(at[3])
    elseif n==2 then s.inspection=2
    else s.bonus=1 end
    s.pending="";self:save(p,s);self:routeWaypoint(p,s)
    self:message(p,({"Manifest rerouted. The original deadline and PvP exposure remain.",
        "Customs bypassed. Mandatory interception waves remain.",
        "Bonus dispatch unlocked: an additional final-wave commander, +25% contract credits and +5 marks/reputation on success."})[n])
end
function VluSmuggler:buy(p,s,n)
    local row=D.rewards[n]
    if not row or not self:contact(p) or CreatureObject(p):isInCombat() or s.marks<row.cost then return end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then self:message(p,"Make inventory room first. No marks spent.");return end
    s.pending="purchase:"..n;self:save(p,s)
    if row.loot then
        if not CreatureObject(p):grantSmugglerLoot(row.loot) then
            s.pending="";self:save(p,s);self:message(p,"Component delivery failed; no marks spent.");return
        end
    else
        local obj=giveItem(inv,row.template,-1)
        if not obj then s.pending="";self:save(p,s);self:message(p,"Item delivery failed; no marks spent.");return end
        SceneObject(obj):setCustomObjectName(row.name)
    end
    s.marks=s.marks-row.cost;s.pending="";self:save(p,s)
    self:message(p,"Purchased "..row.name..".")
end
function VluSmuggler:schedule(p)
    if readData(key(p,"polling"))~=0 then return end
    writeData(key(p,"polling"),1);createEvent(5000,self.screenplayName,"tick",p,"")
end
function VluSmuggler:tick(p)
    if not p then return end
    deleteData(key(p,"polling"));local s=self:load(p);if not s or s.phase=="idle" then return end
    local c=CreatureObject(p);local ghost=c:getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then
        self:clearMobs(p,s);if s.phase=="fight" then s.phase="transit";s.wave=0 end;self:save(p,s);return
    end
    if c:isDead() or not c:hasSkill("combat_smuggler_novice") or os.time()>=s.expires
        or (s.contestedUntil>0 and c:getScreenPlayState("vluSmugglerBountyCredits")==0) then
        self:close(p,s,"Shipment lost or expired; contract bond forfeited.");return
    end
    if s.phase=="transit" and self:ready(p) and self:atSite(p,s,100) then
        if not self:wave(p,s) then self:message(p,"No safe interception positions yet; remain nearby.") end
    end
    self:schedule(p)
end
function VluSmuggler:onLogin(p)
    if not p or not CreatureObject(p):hasSkill("combat_smuggler_novice") then return end
    local s=self:load(p);if not s then return end
    -- Runtime opponents do not survive a world restart; restart both waves,
    -- never count missing entities as defeated. Persisted completed fights stay complete.
    if s.phase=="fight" then self:clearMobs(p,s);s.phase="transit";s.wave=0;self:save(p,s) end
    self:titles(p,s)
    if s.phase~="idle" then
        dropObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
        createObserver(PLAYERKILLED,self.screenplayName,"onCourierKilled",p)
        self:routeWaypoint(p,s);self:schedule(p)
    end
end
function VluSmuggler:onCourierKilled(p)
    if p then
        local s=self:load(p)
        if s and s.phase~="idle" then createEvent(1,self.screenplayName,"courierKilled",p,tostring(s.generation)) end
    end
    return 1
end
function VluSmuggler:courierKilled(p,generation)
    if not p then return end
    local s=self:load(p)
    if s and s.phase~="idle" and s.generation==tonumber(generation) then self:close(p,s,"Courier killed; shipment and bond lost.") end
end
function VluSmuggler:despawn(obj)
    if obj then deleteStringSharedMemory(key(obj,"owner"));SceneObject(obj):destroyObjectFromWorld() end
end
VluSmugglerContactMenu={}
function VluSmugglerContactMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Underworld Network")
end
function VluSmugglerContactMenu:handleObjectMenuSelect(obj,p,n)
    if n==20 and VluSmuggler:near(p,obj,12) then createEvent(1,"VluSmuggler","showMenu",p,"") end
    return 0
end
VluSmugglerToolMenu={}
function VluSmugglerToolMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Use Underworld Tool")
end
function VluSmugglerToolMenu:handleObjectMenuSelect(obj,p,n)
    if n==20 and obj and p then createEvent(1,"VluSmuggler","useTool",p,id(obj)) end
    return 0
end
function VluSmuggler:useTool(p,args)
    if not self:ready(p) then return end
    local obj=getSceneObject(tonumber(args));local inv=SceneObject(p):getSlottedObject("inventory")
    if not obj or not inv or SceneObject(obj):getParentID()~=SceneObject(inv):getObjectID() then return end
    local path=SceneObject(obj):getTemplateObjectPath();local s=self:load(p)
    if not s or s.pending~="" then return end
    if path=="object/tangible/loot/misc/vlu_smuggler_escape.iff" then CreatureObject(p):useSmugglerEscapeTool(obj);return end
    if CreatureObject(p):isInCombat() then return end
    if path=="object/tangible/loot/misc/vlu_smuggler_transponder.iff" and s.heat>0 then s.heat=math.max(0,s.heat-30)
    elseif path=="object/tangible/loot/misc/vlu_smuggler_pass.iff" and s.phase=="transit" and s.inspection==1 then s.inspection=2
    else return end
    s.pending="tool:"..id(obj);self:save(p,s)
    SceneObject(obj):destroyObjectFromWorld();SceneObject(obj):destroyObjectFromDatabase()
    s.pending="";self:save(p,s);self:message(p,"Underworld tool used. Existing bounties remain unchanged.")
end
