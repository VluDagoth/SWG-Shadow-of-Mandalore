FieldStories=ScreenPlay:new{screenplayName="FieldStories"}
registerScreenPlay("FieldStories",true)

local prefix="FieldStories:"
local crate="object/tangible/camp/camp_crate_s1.iff"
local case="object/tangible/container/drum/large_plain_crate_s01.iff"
-- Coordinates are x, height, y, facing, and optional cell.
local actors={
    bartender={"bartender","Nera Venn, Cantina Bartender",-9,-0.895,1.5,35,1028647,"Ask about Alderaan"},
    courier={"commoner_tatooine","Alderaanian Dispatch Rider",-1266,12,-3532,115,0,"Ask for the transmission route"},
    cache={case,"Damaged Courier Receiver",-1356,12,-3504,70,0,"Recover the transmission"},
    imperial={crate,"Imperial Coordinator's Dispatch Case",-1129,12,-3661,0,0,"Deliver recovered transmission"},
    rebel={crate,"Alliance Coordinator's Dispatch Case",3288,5,-4525,0,0,"Deliver recovered transmission"},
    market={"businessman","Sean's Market Factor",-1125,12,-3673,135,0,"Take or settle a market consignment",1},
    consignment={crate,"Bestine Merchants' Consignment",-1211,12,-3630,0,0,"Sign for market stock",1},
    marshal={"commoner_tatooine","Victor's Patrol Dispatcher",-1131,12,-3615,180,0,"Take or settle a patrol assignment",2},
    patrol={"commoner_tatooine","Bestine Civil Patrol",-1064,12,-3668,220,0,"Check in with the patrol",2},
    recovery={case,"Lost Patrol Satchel",-1025,12,-3725,0,0,"Recover the patrol log",2},
}
local rewards={
    "object/tangible/loot/misc/picture_handheld_s01.iff",
    "object/tangible/furniture/all/frn_all_plant_potted_lg_s1.iff",
}
local function id(obj) return string.format("%d",SceneObject(obj):getObjectID()) end
local function actor(role) return getSceneObject(readData(prefix..role)) end
local function say(p,message) CreatureObject(p):sendSystemMessage(message) end
local function progress(p,key) return readScreenPlayData(p,"FieldStories",key) or "" end
local function save(p,key,value) writeScreenPlayData(p,"FieldStories",key,value) end
local function duty(p)
    if TangibleObject(p):isOnLeave() then return nil end
    if TangibleObject(p):isImperial() then return "imperial" end
    if TangibleObject(p):isRebel() then return "rebel" end
end
local function near(p,obj)
    if not p or not obj or not SceneObject(p):isPlayerCreature() or CreatureObject(p):isDead()
        or CreatureObject(p):isIncapacitated() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost and PlayerObject(ghost):isOnline() and SceneObject(p):getZoneName()==SceneObject(obj):getZoneName()
        and SceneObject(p):getParentID()==SceneObject(obj):getParentID() and SceneObject(p):isInRangeWithObject(obj,6)
end
local function week() return math.floor((os.time()-345600)/604800) end
local function ledgerKey(w) return prefix.."transmissions:"..w end
local function ledger(w) return getQuestStatus(ledgerKey(w)) or "" end
local function winner(w)
    local votes=ledger(w)
    local _,imperial=votes:gsub("I%d+;","")
    local _,rebel=votes:gsub("R%d+;","")
    if imperial>rebel then return "imperial" elseif rebel>imperial then return "rebel" end
end
local function government()
    if not BestineElection.electionEnabled then return 0,0 end
    local term=BestineElection:getElectionNumber()
    if BestineElection:getCurrentPhase()==BestineElection.ELECTION_PHASE then term=term-1 end
    return BestineElection:getElectionWinner(term),term
end
local function lockProp(obj)
    SceneObject(obj):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(obj):clearContainerDefaultAllowPermission(permission)
        SceneObject(obj):setContainerDefaultDenyPermission(permission)
    end
end
local function install(role,row)
    local obj
    if row[1]:match("^object/") then
        obj=spawnSceneObject("tatooine",row[1],row[3],row[4],row[5],row[7],row[6])
        if obj then lockProp(obj) end
    else
        obj=spawnMobile("tatooine",row[1],0,row[3],row[4],row[5],row[6],row[7])
    end
    if not obj then return end
    TangibleObject(obj):setPvpStatusBitmask(0)
    SceneObject(obj):setCustomObjectName(row[2])
    SceneObject(obj):setObjectMenuComponent("FieldStoryMenu")
    TangibleObject(obj):setLuaStringData("fieldRole",role)
    writeData(prefix..role,SceneObject(obj):getObjectID())
    if role=="patrol" then
        AiAgent(obj):setAiTemplate("manualescortwalk")
        AiAgent(obj):setFollowState(4)
        createObserver(DESTINATIONREACHED,"FieldStories","patrolArrived",obj)
        createEvent(5000,"FieldStories","walk",obj,"")
    end
end
local function remove(role)
    local obj=actor(role)
    if obj then SceneObject(obj):destroyObjectFromWorld(); SceneObject(obj):destroyObjectFromDatabase() end
    deleteData(prefix..role)
end
function FieldStories:walk(obj)
    if not obj or actor("patrol")~=obj then return end
    local outbound=readData(prefix.."patrolLeg")==0
    writeData(prefix.."patrolLeg",outbound and 1 or 0)
    AiAgent(obj):stopWaiting()
    AiAgent(obj):setWait(0)
    AiAgent(obj):setNextPosition(outbound and -1075 or -1064,12,outbound and -3657 or -3668,0)
    AiAgent(obj):executeBehavior()
end
function FieldStories:patrolArrived(obj)
    if obj and actor("patrol")==obj then createEvent(10000,self.screenplayName,"walk",obj,"") end
    return 0
end
function FieldStories:start()
    if not isZoneEnabled("tatooine") or actor("controller") then return end
    local obj=spawnActiveArea("tatooine","object/active_area.iff",0,0,0,1,0)
    if obj then
        writeData(prefix.."controller",SceneObject(obj):getObjectID())
        createEvent(1000,self.screenplayName,"refresh",obj,"")
    end
end
function FieldStories:refresh(anchor)
    if not anchor or actor("controller")~=anchor then return end
    local mayor=government()
    for role,row in pairs(actors) do
        if not row[9] or row[9]==mayor then
            if not actor(role) then install(role,row) end
        elseif actor(role) then remove(role) end
    end
    local side=winner(week()-1)
    for _,faction in ipairs({"imperial","rebel"}) do
        local role=faction.."Standard"
        if side==faction then
            if not actor(role) then
                install(role,{"object/tangible/event_perk/banner_"..faction.."_style_01.iff",
                    (faction=="imperial" and "Imperial" or "Alliance").." Alderaan Relief Convoy",-1121,12,-3672,0,0})
            end
        elseif actor(role) then remove(role) end
    end
    createEvent(30000,self.screenplayName,"refresh",anchor,"")
end

function FieldStories:seal(p,side)
    if not side or duty(p)~=side or CreatureObject(p):isInCombat() then return end
    local destination=readScreenPlayData(p,"FieldFreight","destination") or ""
    local hq=destination:match("^%d+$") and getSceneObject(destination)
    if not hq or TangibleObject(hq):getFaction()~=TangibleObject(p):getFaction() then
        return say(p,"Collect a manifest from a friendly headquarters munitions crate first.")
    end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv then return end
    for i=0,SceneObject(inv):getContainerObjectsSize()-1 do
        local item=SceneObject(inv):getContainerObject(i)
        if item and SceneObject(item):getTemplateObjectPath()==VluSquadCatalogue:product("supplies") then
            TangibleObject(item):setLuaStringData("freightSeal",destination..":"..id(p))
            writeScreenPlayData(p,"FieldFreight","sealedPack",id(item))
            return say(p,"Supply pack sealed. Return it to the headquarters that issued your manifest.")
        end
    end
    say(p,"Bring a crafted Squad Supply Pack in your main inventory.")
end

FieldHeadquartersStoresMenu={}
local stores={"Sign a freight manifest","Deliver sealed freight","Donate a mine to the perimeter"}
function FieldHeadquartersStoresMenu:fillObjectMenuResponse(obj,menu,p)
    for i,label in ipairs(stores) do LuaObjectMenuResponse(menu):addRadialMenuItem(19+i,3,label) end
end
function FieldHeadquartersStoresMenu:handleObjectMenuSelect(obj,p,n)
    local mode=({[20]="contract",[21]="deliver",[22]="mine"})[n]
    if mode and near(p,obj) then
        local cell=SceneObject(obj):getParent()
        local hq=cell and SceneObject(cell):getParent()
        if hq and SceneObject(hq):isBuildingObject() then BuildingObject(hq):useHeadquartersStores(p,obj,mode) end
    end
    return 0
end

-- Keep the parcel identity across relogs. A misplaced parcel must be retrieved;
-- a destroyed one can be issued again, and an expired one can be repurposed.
local function parcel(p,kind,assignment,issue)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv then return nil end
    local ref=progress(p,kind)
    local item=ref:match("^%d+$") and getSceneObject(ref)
    local path="object/tangible/loot/misc/vlu_field_"..kind..".iff"
    if item and SceneObject(item):getTemplateObjectPath()~=path then item=nil end
    if item and SceneObject(item):getParentID()~=SceneObject(inv):getObjectID() then
        say(p,"Move your assigned cargo back to your main inventory.")
        return nil
    end
    if issue then
        if not item then
            if not SceneObject(inv):isContainerFullRecursive() then item=giveItem(inv,path,-1) end
            if not item then say(p,"Make room in your main inventory to collect the cargo.");return nil end
            save(p,kind,id(item))
        end
        TangibleObject(item):setLuaStringData("fieldAssignment",assignment)
    end
    if item and TangibleObject(item):getLuaStringData("fieldAssignment")==assignment then return item end
    say(p,"Collect the missing cargo from the assignment's pickup location.")
end
local function consume(item)
    SceneObject(item):destroyObjectFromWorld()
    SceneObject(item):destroyObjectFromDatabase()
end

local clues={
    "Find the dispatch rider in north Bestine, /waypoint tatooine -1266 -3532.",
    "The rider traced a receiver west of Bestine, /waypoint tatooine -1356 -3504. Recover its transmission.",
    imperial="Take the transmission to the Imperial coordinator's dispatch case in Bestine, /waypoint tatooine -1129 -3661.",
    rebel="Take the transmission to the Alliance coordinator's dispatch case in Mos Eisley, /waypoint tatooine 3288 -4525.",
}
function FieldStories:alderaan(p,role)
    local side=duty(p)
    if not side then return say(p,"The rider needs a courier on active duty with the Empire or the Alliance.") end
    local w=week()
    local key=w..":"..side..":"
    local state=progress(p,"dispatch")
    local votes=ledger(w)
    local character=id(p)
    if votes:match("[IR]"..character..";") then return say(p,"Your transmission is already in this week's count.") end
    if role=="bartender" then
        if state~=key.."2" and state~=key.."3" then state=key.."1";save(p,"dispatch",state) end
        return say(p,state==key.."3" and clues[side] or clues[state==key.."2" and 2 or 1])
    elseif role=="courier" and state==key.."1" then
        save(p,"dispatch",key.."2");return say(p,clues[2])
    elseif role=="cache" and (state==key.."2" or state==key.."3") then
        if not parcel(p,"transmission",key,true) then return end
        save(p,"dispatch",key.."3");return say(p,clues[side])
    elseif role==side and state==key.."3" then
        local item=parcel(p,"transmission",key,false)
        if not item then return end
        -- One durable record contains both the player's receipt and faction vote.
        setQuestStatus(ledgerKey(w),votes..(side=="imperial" and "I" or "R")..character..";")
        consume(item)
        return say(p,"Transmission delivered. The winning faction flies its relief convoy standard in Bestine next week.")
    end
    say(p,"Ask Nera Venn at the Bestine cantina for your current lead.")
end

function FieldStories:civic(p,role,n,mayor,term)
    if actors[role][9]~=mayor then return say(p,"This administration's mandate has ended.") end
    if role=="market" and (n==21 or n==22) then
        local price=n==21 and 250 or 600
        local inv=SceneObject(p):getSlottedObject("inventory")
        if not inv or SceneObject(inv):isContainerFullRecursive() then return say(p,"Make room for your purchase.") end
        if CreatureObject(p):getCashCredits()<price then return say(p,"The factor accepts cash credits.") end
        local item=giveItem(inv,rewards[n-20],-1)
        if item then CreatureObject(p):subtractCashCredits(price);say(p,"The factor hands you your purchase.") end
        return
    end
    local job=term..":"..mayor..":"
    local state=progress(p,"bestine")
    if state==job.."paid" then return say(p,"You have completed this administration's assignment.") end
    local sean=mayor==1
    local employer=sean and "market" or "marshal"
    local first=sean and "Collect the merchants' consignment at /waypoint tatooine -1211 -3630."
        or "Check in with the civil patrol near /waypoint tatooine -1064 -3668."
    if role==employer then
        if state==job.."return" then
            if CreatureObject(p):getBankCredits()>2000000000-750 then return say(p,"Make room in your bank account first.") end
            local cargo=parcel(p,sean and "consignment" or "patrol_log",job,false)
            if not cargo then return end
            save(p,"bestine",job.."paid")
            consume(cargo)
            CreatureObject(p):addBankCredits(750,true)
            return say(p,"Your assignment is complete. The city deposited 750 credits.")
        end
        if state~=job.."recover" then save(p,"bestine",job.."accepted");return say(p,first) end
    elseif (state==job.."accepted" or (sean and state==job.."return")) and (role=="consignment" or role=="patrol") then
        if sean then
            if not parcel(p,"consignment",job,true) then return end
            save(p,"bestine",job.."return")
            return say(p,"Return the consignment to Sean's market factor at -1125 -3673.")
        end
        save(p,"bestine",job.."recover");state=job.."recover"
    elseif (state==job.."recover" or state==job.."return") and role=="recovery" then
        if not parcel(p,"patrol_log",job,true) then return end
        save(p,"bestine",job.."return");return say(p,"Take the log to Victor's patrol dispatcher at -1131 -3615.")
    end
    if state==job.."recover" then return say(p,"Find the lost patrol satchel at /waypoint tatooine -1025 -3725.") end
    say(p,"Speak with "..(sean and "Sean's market factor at -1125 -3673." or "Victor's patrol dispatcher at -1131 -3615."))
end

FieldStoryMenu={}
function FieldStoryMenu:fillObjectMenuResponse(obj,menu,p)
    local role=TangibleObject(obj):getLuaStringData("fieldRole")
    local row=actors[role]
    if not row then return end
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,row[8])
    if role=="market" then
        LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Buy a handheld picture (250 cash)")
        LuaObjectMenuResponse(menu):addRadialMenuItem(22,3,"Buy a potted plant (600 cash)")
    elseif role=="imperial" or role=="rebel" then
        LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Seal headquarters freight")
    elseif role=="bartender" then
        LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Ask who secured the relief convoy")
    end
end
function FieldStoryMenu:handleObjectMenuSelect(obj,p,n)
    local anchor=actor("controller")
    if anchor and obj and p and n>=20 and n<=22 then
        local role=TangibleObject(obj):getLuaStringData("fieldRole")
        local row=actors[role]
        if row and (row[9] or (n==21 and (role=="imperial" or role=="rebel"))) then
            createEvent(1,"FieldStories","playerAction",p,id(obj)..":"..n)
        else
            createEvent(1,"FieldStories","interact",anchor,id(p)..":"..id(obj)..":"..n)
        end
    end
    return 0
end
function FieldStories:interact(anchor,args)
    local player,object,action=args:match("^(%d+):(%d+):(%d+)$")
    if not player or not anchor or actor("controller")~=anchor then return end
    local p,obj=getSceneObject(player),getSceneObject(object)
    self:dispatch(p,obj,tonumber(action))
end
function FieldStories:playerAction(p,args)
    local object,action=args:match("^(%d+):(%d+)$")
    if object then self:dispatch(p,getSceneObject(object),tonumber(action)) end
end
function FieldStories:dispatch(p,obj,n)
    if not near(p,obj) then return end
    local role=TangibleObject(obj):getLuaStringData("fieldRole")
    local row=actors[role]
    if not row or actor(role)~=obj then return end
    if n==21 and (role=="imperial" or role=="rebel") then return self:seal(p,role) end
    if n==21 and role=="bartender" then
        local side=winner(week()-1)
        return say(p,side and ("Last week's transmissions secured the relief convoy for the "..(side=="rebel" and "Alliance." or "Empire."))
            or "Neither faction secured last week's convoy. This week's transmissions decide who flies the standard next Monday.")
    end
    if n~=20 and not (role=="market" and (n==21 or n==22)) then return end
    if row[9] then return self:civic(p,role,n,government()) end
    self:alderaan(p,role)
end
