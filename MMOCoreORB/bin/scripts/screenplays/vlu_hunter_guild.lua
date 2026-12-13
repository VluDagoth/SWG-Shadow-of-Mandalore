local P=dofile("scripts/screenplays/vlu_hunter_policy.lua")
VluHunterGuild=ScreenPlay:new {screenplayName="VluHunterGuild"}
registerScreenPlay("VluHunterGuild",true)
function VluHunterGuild:start() end
local function key(p,k)
    return "VluHunterGuild:"..string.format("%d",SceneObject(p):getObjectID())..":"..k
end
function VluHunterGuild:ready(p)
    return p~=nil and SceneObject(p):isPlayerCreature() and CreatureObject(p):canUseHunterGuild()
end
function VluHunterGuild:message(p,text)
    if p then CreatureObject(p):sendSystemMessage("Hunter's Guild: "..text) end
end
function VluHunterGuild:load(p)
    local function read(k,d,max)
        return P.number(readScreenPlayData(p,self.screenplayName,k),d,max)
    end
    local s={rep=read("rep",0,10000),specialization=read("specialization",0,3),
        respec=read("respecReady",0),loadoutReady=read("loadoutReady",0),slots={}}
    s.rank=P.rank(s.rep)
    for i=1,4 do s.slots[i]=read("slot"..i,i==1 and 1 or i==2 and 5 or 0,7) end
    if s.rank==0 or not s.specialization or not s.respec or not s.loadoutReady or
        not P.loadout(s.rank,s.slots) then return nil end
    return s
end
function VluHunterGuild:menu(p,title,text,options)
    local serial=readData(key(p,"serial"))+1
    writeData(key(p,"serial"),serial);writeData(key(p,"expires"),os.time()+60)
    for _,r in ipairs(options) do r[2]=serial*1000+r[2] end
    LuaSuiManager():sendListBox(p,p,title,text,2,"Cancel","","Choose",
        self.screenplayName,"selection",32,options)
end
function VluHunterGuild:showMenu(p)
    if not self:ready(p) then return end
    local s=self:load(p)
    if not s then self:message(p,"Your Guild record requires staff verification.");return end
    for i=1,s.rank do
        local title="vlu_hunter_rank_"..i
        if not CreatureObject(p):hasSkill(title) then awardSkill(p,title) end
    end
    local text=P.ranks[s.rank].." — Reputation "..s.rep.."/10000\nSpecialization: "..
        (P.specializations[s.specialization] or "Unassigned")..
        "\nTechnique slots: "..P.slots(s.rank)..
        "\nMark one legally attackable quarry with Target Analysis. Marking never grants PvP rights."..
        "\nA qualifying PvP contract grants 15 reputation, up to three awards per UTC day; "..
        "the same target account grants reputation only once per seven days."
    for i=1,P.slots(s.rank) do
        text=text.."\nSlot "..i..": "..(s.slots[i]==0 and "Empty" or P.techniques[s.slots[i]].name)
    end
    self:menu(p,"Hunter's Dossier",text,{
        {"Techniques and recharge status",1},{"Change equipped techniques",2},{"Choose specialization",3},
        {"Guild contracts",4},{"Guild requisitions and equipment",5},{"Tracking uplink: mark quarry position",6}})
end
function VluHunterGuild:selection(p,sui,event,index)
    if not self:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not P.integer(n,0,box:getMenuSize()-1) or readData(key(p,"expires"))<os.time() then return end
    local value=box:getMenuObjectID(n);local serial=readData(key(p,"serial"))
    if math.floor(value/1000)~=serial then return end
    deleteData(key(p,"expires"))
    createEvent(1,self.screenplayName,"action",p,tostring(value-serial*1000))
end
function VluHunterGuild:action(p,arg)
    if not self:ready(p) then return end
    local s=self:load(p);local a=tonumber(arg)
    if not s or not P.integer(a,1,999) then return end
    if a==1 then
        local lines={}
        for _,t in ipairs(P.techniques) do
            local cd=P.number(readScreenPlayData(p,self.screenplayName,"cooldown:"..t.command),0)
            lines[#lines+1]=t.name.." — "..P.ranks[t.rank].."; "..
                (not cd and "record invalid" or tostring(math.max(0,cd-os.time())).." seconds remaining")
        end
        self:menu(p,"Hunter Techniques",table.concat(lines,"\n"),{{"Return to Dossier",9}})
    elseif a==4 then VluHunterContracts:showMenu(p)
    elseif a==5 then VluHunterRewards:showMenu(p)
    elseif a==6 then
        local raw=readScreenPlayData(p,self.screenplayName,"quarry") or ""
        if #raw>20 or not raw:match("^%d+$") then return end
        local target=getSceneObject(tonumber(raw))
        if not target or not CreatureObject(p):trackHunterQuarry(target) then
            self:message(p,"An unlocked uplink, legal marked quarry within 512m on this planet, and a ready ten-second recharge are required.");return
        end
        local ghost=CreatureObject(p):getPlayerObject()
        local old=P.number(readScreenPlayData(p,self.screenplayName,"trackingWaypoint"),0,9007199254740991)
        -- Waypoint IDs can exceed the ordinary twelve-digit counter format.
        local previous=readScreenPlayData(p,self.screenplayName,"trackingWaypoint") or ""
        if previous:match("^%d+$") and #previous<=16 then old=tonumber(previous) end
        if old and old~=0 then PlayerObject(ghost):removeWaypoint(old,true) end
        local marker=PlayerObject(ghost):addWaypoint(SceneObject(target):getZoneName(),"Marked Quarry",
            "Last known uplink position; this marker does not update automatically.",
            SceneObject(target):getWorldPositionX(),SceneObject(target):getWorldPositionY(),WAYPOINTGREEN,true,true,0,0) or 0
        writeScreenPlayData(p,self.screenplayName,"trackingWaypoint",string.format("%d",marker))
    elseif a==9 then self:showMenu(p)
    elseif a==2 then
        local options={}
        for i=1,P.slots(s.rank) do options[#options+1]={"Edit slot "..i,20+i} end
        self:menu(p,"Technique Loadout","Change only outside combat. Each change has a 60-second lockout; ability cooldowns are not reset.",options)
    elseif a==3 then
        self:menu(p,"Hunter Specialization",
            "Choose one specialization. Pursuer builds 7 rather than 5 analysis per eligible hit. "..
            "Enforcer gains +20 ordinary attack defense. Executioner improves Breach Shot's relative armor penetration by 5 percentage points. "..
            "Changes require leaving combat and have a 24-hour lockout. Existing ability cooldowns remain.",
            {{"Pursuer",11},{"Enforcer",12},{"Executioner",13}})
    elseif a>=21 and a<=24 then
        local slot=a-20;if slot>P.slots(s.rank) then return end
        local options={{"Clear slot",100+slot*10}}
        for t,data in ipairs(P.techniques) do
            if data.rank<=s.rank then options[#options+1]={data.name,100+slot*10+t} end
        end
        self:menu(p,"Equip Technique — Slot "..slot,"A technique can occupy only one slot.",options)
    elseif a>=11 and a<=13 then
        if CreatureObject(p):isInCombat() or s.respec>os.time() then
            self:message(p,"Leave combat and wait for the specialization lockout to expire.");return
        end
        if s.specialization==a-10 then return end
        writeScreenPlayData(p,self.screenplayName,"respecReady",os.time()+86400)
        writeScreenPlayData(p,self.screenplayName,"specialization",a-10)
        self:showMenu(p)
    elseif a>=110 and a<=147 then
        local slot=math.floor((a-100)/10);local technique=(a-100)%10
        if slot<1 or slot>P.slots(s.rank) or technique>7 or
            CreatureObject(p):isInCombat() or s.loadoutReady>os.time() then return end
        s.slots[slot]=technique
        if not P.loadout(s.rank,s.slots) then
            self:message(p,"That technique is locked or already equipped in another slot.");return
        end
        writeScreenPlayData(p,self.screenplayName,"loadoutReady",os.time()+60)
        writeScreenPlayData(p,self.screenplayName,"slot"..slot,technique)
        self:showMenu(p)
    end
end
