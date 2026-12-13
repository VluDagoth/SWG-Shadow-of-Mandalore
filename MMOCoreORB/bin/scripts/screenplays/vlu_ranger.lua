includeFile("vlu_ranger_data.lua")
local D=VluRangerData
local P=dofile("scripts/screenplays/vlu_ranger_policy.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluRanger=ScreenPlay:new{screenplayName="VluRanger"}
registerScreenPlay("VluRanger",true)
local function key(p,k) return "VluRanger:"..string.format("%d",SceneObject(p):getObjectID())..":"..k end
function VluRanger:message(p,text) CreatureObject(p):sendSystemMessage("Ranger: "..text) end
function VluRanger:ready(p) return p~=nil and CreatureObject(p):canUseRangerService() end
function VluRanger:save(p,s)
    assert(P.valid(s),"Invalid Ranger ledger")
    writeScreenPlayData(p,self.screenplayName,"ledger",assert(Codec.encode(s)))
end
function VluRanger:load(p)
    local raw=readScreenPlayData(p,self.screenplayName,"ledger")
    local s
    if not raw or raw=="" then s=P.new() else s=Codec.decode(raw) end
    if not P.valid(s) then self:message(p,"Your expedition ledger needs staff verification.");return end
    if s.pending~="" then self:message(p,"A previous reward transaction needs staff reconciliation. No duplicate payout made.");return end
    P.day(s,os.time())
    if s.route~=0 and os.time()>=s.expires then self:close(p,s);self:message(p,"Your expedition expired.") end
    return s
end
function VluRanger:start() end
function VluRanger:titles(p,s)
    for _,row in ipairs(D.titles) do
        if s.reputation>=row[1] and not CreatureObject(p):hasSkill(row[2]) then awardSkill(p,row[2]) end
    end
end
function VluRanger:clearWaypoint(p,s)
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost and s.waypoint~=0 then PlayerObject(ghost):removeWaypoint(s.waypoint,true) end
    s.waypoint=0
end
function VluRanger:close(p,s)
    self:clearWaypoint(p,s);s.route=0;s.stage=0;s.specimens=0;s.ready=os.time()+600
    self:save(p,s)
end
function VluRanger:waypoint(p,s)
    local row=D.routes[s.route];if not row then return end
    local site=row.sites[math.min(3,s.stage+1)]
    local ghost=CreatureObject(p):getPlayerObject();if not ghost then return end
    self:clearWaypoint(p,s)
    s.waypoint=PlayerObject(ghost):addWaypoint(row.planet,row.name,"Expedition field site",site[1],site[2],WAYPOINTGREEN,true,true,0,0) or 0
    self:save(p,s)
end
function VluRanger:atSite(p,row,stage,radius)
    local site=row.sites[stage]
    if not site or SceneObject(p):getParentID()~=0 or SceneObject(p):getZoneName()~=row.planet then return false end
    local x=SceneObject(p):getWorldPositionX()-site[1]
    local y=SceneObject(p):getWorldPositionY()-site[2]
    return x*x+y*y<=radius*radius
end
function VluRanger:showMenu(p)
    if not self:ready(p) then return end
    local s=self:load(p);if not s then return end
    self:titles(p,s)
    local options={{"Mark expedition destination",1},{"Survey this checkpoint",2},{"Complete expedition",3},{"Abandon expedition",4}}
    for i,row in ipairs(D.routes) do options[#options+1]={row.name.." ("..row.reputation.." reputation)",10+i} end
    for i,row in ipairs(D.rewards) do options[#options+1]={row.name.." - "..row.cost.." field marks",20+i} end
    local serial=readData(key(p,"menuSerial"))+1
    if serial>=1000000000 then return end
    writeData(key(p,"menuSerial"),serial);writeData(key(p,"menuUntil"),os.time()+60)
    for _,row in ipairs(options) do row[2]=serial*100+row[2] end
    LuaSuiManager():sendListBox(p,p,"Expedition Journal",
        "Reputation: "..s.reputation.." | Field marks: "..s.marks.."\n"..
        "Route: "..(D.routes[s.route] and D.routes[s.route].name or "None").." | Checkpoints: "..s.stage.."/3 | Specimens: "..s.specimens.."\n\n"..
        "Survey three marked wilderness checkpoints in order, then harvest qualifying wild creatures outdoors on that planet. "..
        "Dune Sea: three level-20+ specimens; Endor: three level-40+ specimens; Dathomir: two level-65+ specimens. "..
        "Finish at the final checkpoint. Minimum journey: three minutes; deadline: one hour; four attempts daily. "..
        "Successful harvests from level-50+ wild creatures also have a 20% chance to earn three field marks, capped at 20 marks daily. "..
        "Field marks buy components and trophies; expedition reputation permanently unlocks titles. No automatic PvP exposure.",
        2,"Cancel","","Choose",self.screenplayName,"selection",32,options)
end
function VluRanger:selection(p,sui,event,index)
    if not self:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize() or readData(key(p,"menuUntil"))<os.time() then return end
    local encoded=box:getMenuObjectID(n)
    local serial=readData(key(p,"menuSerial"))
    if math.floor(encoded/100)~=serial then return end
    local action=encoded-serial*100
    deleteData(key(p,"menuUntil"))
    createEvent(1,self.screenplayName,"action",p,tostring(action))
end
function VluRanger:action(p,raw)
    if not self:ready(p) or CreatureObject(p):isInCombat() then return end
    local s=self:load(p);if not s then return end
    local action=tonumber(raw)
    if action==1 then self:waypoint(p,s)
    elseif action==4 then self:close(p,s);self:message(p,"Expedition abandoned.")
    elseif action==2 then
        local row=D.routes[s.route]
        if not row or s.stage>=3 or not self:atSite(p,row,s.stage+1,64) then self:message(p,"Reach the marked checkpoint on foot first.");return end
        s.stage=s.stage+1;self:save(p,s);self:waypoint(p,s)
        self:message(p,s.stage==3 and "Survey complete. Harvest the required specimens in this area." or "Checkpoint recorded. Next site marked.")
    elseif action==3 then
        local row=D.routes[s.route]
        if not row or not P.complete(s,row,os.time()) or not self:atSite(p,row,3,64) then
            self:message(p,"Complete the survey and specimens, allow three minutes, then return to the final checkpoint.");return
        end
        if CreatureObject(p):getBankCredits()>2000000000-row.credits then self:message(p,"Bank balance is too high for this payout.");return end
        s.pending="expedition:"..s.started;self:save(p,s)
        CreatureObject(p):addBankCredits(row.credits)
        s.reputation=s.reputation+row.marks;s.marks=s.marks+row.marks;s.pending=""
        self:close(p,s);self:titles(p,s);self:message(p,"Expedition completed: "..row.credits.." credits and "..row.marks.." reputation/field marks.")
    elseif action and action>10 and action<14 then
        local row=D.routes[action-10];local ok,why=P.accept(s,row,os.time())
        if not ok then self:message(p,why);return end
        s.route=action-10;s.stage=0;s.specimens=0;s.started=os.time();s.expires=os.time()+3600;s.attempts=s.attempts+1
        self:save(p,s);self:waypoint(p,s);self:message(p,"Expedition accepted. Follow the three checkpoints.")
    elseif action and action>20 and action<=20+#D.rewards then
        local row=D.rewards[action-20]
        if s.marks<row.cost or s.reputation<(row.reputation or 0) then self:message(p,"More field marks or reputation are required.");return end
        local inv=SceneObject(p):getSlottedObject("inventory")
        if not inv or SceneObject(inv):isContainerFullRecursive() then self:message(p,"Make inventory room first.");return end
        s.pending="purchase:"..action;self:save(p,s)
        local delivered
        if row.loot then delivered=CreatureObject(p):grantRangerLoot(row.loot)
        else local obj=giveItem(inv,row.template,-1);delivered=obj~=nil
            if obj then SceneObject(obj):setCustomObjectName(row.name) end
        end
        if delivered then s.marks=s.marks-row.cost end
        s.pending="";self:save(p,s)
        self:message(p,delivered and "Reward delivered." or "Delivery failed; no marks spent.")
    end
end
function VluRanger:onHarvest(p,creature)
    if not self:ready(p) or not creature then return end
    local s=self:load(p);if not s then return end
    local level=CreatureObject(creature):getLevel()
    local row=D.routes[s.route]
    if row and s.stage==3 and level>=row.level and s.specimens<row.specimens
        and SceneObject(p):getParentID()==0 and SceneObject(p):getZoneName()==row.planet then
        s.specimens=s.specimens+1;self:message(p,"Expedition specimen recorded: "..s.specimens.."/"..row.specimens)
    end
    if level>=50 and s.fieldMarks<20 and getRandomNumber(1,100)<=20 then
        local earned=math.min(3,20-s.fieldMarks);s.fieldMarks=s.fieldMarks+earned;s.marks=s.marks+earned
        self:message(p,"Rare specimen recovered: "..earned.." field marks added to your journal.")
    end
    self:save(p,s)
end
function VluRanger:onLogin(p)
    if not p or not CreatureObject(p):hasSkill("outdoors_ranger_novice") then return end
    local s=self:load(p);if not s then return end
    self:titles(p,s)
    if s.route~=0 then self:waypoint(p,s) end
end
