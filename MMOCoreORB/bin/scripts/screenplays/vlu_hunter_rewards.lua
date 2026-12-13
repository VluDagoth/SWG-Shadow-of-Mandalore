local P=dofile("scripts/screenplays/vlu_hunter_policy.lua")
VluHunterRewards=ScreenPlay:new {screenplayName="VluHunterRewards",catalogue={
    {name="Wrist Targeting Module — permanent unlock",kind="module",module=1,cost=30,rank=2},
    {name="Capture Module — permanent unlock",kind="module",module=2,cost=30,rank=2},
    {name="Adaptive Shield Module — four-contract chain reward",kind="module",module=3,cost=50,rank=3,chain=true},
    {name="Tracking Droid Uplink — permanent unlock",kind="tracking",cost=40,rank=3},
    {name="Hunter's Lodge Deed — standard large player house",kind="item",cost=100,rank=4,
        template="object/tangible/deed/player_house_deed/generic_house_large_deed.iff"},
    {name="Guild Trophy Display",kind="item",cost=15,rank=2,
        template="object/tangible/veteran_reward/frn_vet_display_stand.iff"},
    {name="Guild Lodge Reception Table",kind="item",cost=10,rank=1,
        template="object/tangible/furniture/modern/table_modern_style_01.iff"},
    {name="Guild Lodge Lounge Couch",kind="item",cost=10,rank=1,
        template="object/tangible/furniture/modern/couch_modern_style_02.iff"},
    {name="Kinetic Beskar Crafting Reinforcement",kind="loot",cost=20,rank=2,group="vlu_beskar_kinetic"},
    {name="Energy Beskar Crafting Reinforcement",kind="loot",cost=20,rank=2,group="vlu_beskar_energy"},
    {name="Thermal Beskar Crafting Reinforcement",kind="loot",cost=20,rank=2,group="vlu_beskar_thermal"},
    {name="Guild Armor Finish Service — permanent unlock",kind="finish",cost=30,rank=3},
}}
for _,r in ipairs({{"helmet","Helmet"},{"chest_plate","Chestplate"},{"leggings","Leggings"},
    {"boots","Boots"},{"gloves","Gloves"},{"bicep_l","Left Bicep"},{"bicep_r","Right Bicep"},
    {"bracer_l","Left Bracer"},{"bracer_r","Right Bracer"},{"belt","Belt"}}) do
    table.insert(VluHunterRewards.catalogue,{name="Beskar-Reinforced Hunting "..r[2],kind="item",
        cost=20,rank=2,template="object/tangible/wearables/armor/bounty_hunter/vlu_hunter_"..r[1]..".iff"})
end
registerScreenPlay("VluHunterRewards",true)
function VluHunterRewards:start() end
local function key(p,k) return "VluHunterRewards:"..string.format("%d",SceneObject(p):getObjectID())..":"..k end
local function value(p,k,max)
    return P.number(readScreenPlayData(p,"VluHunterGuild",k),0,max)
end
local function save(p,k,n) writeScreenPlayData(p,"VluHunterGuild",k,n) end
function VluHunterRewards:menu(p,title,text,rows)
    local serial=readData(key(p,"serial"))+1
    writeData(key(p,"serial"),serial);writeData(key(p,"expires"),os.time()+60)
    for _,row in ipairs(rows) do row[2]=serial*1000+row[2] end
    LuaSuiManager():sendListBox(p,p,title,text,2,"Cancel","","Choose",
        self.screenplayName,"selection",32,rows)
end
function VluHunterRewards:showMenu(p)
    if not VluHunterGuild:ready(p) then return end
    local s=VluHunterGuild:load(p);local marks=value(p,"marks",1000000)
    if not s or not marks then return end
    local rows={}
    for i,r in ipairs(self.catalogue) do
        rows[#rows+1]={r.name.." — "..r.cost.." marks ("..P.ranks[r.rank]..")",i}
    end
    rows[#rows+1]={"Configure installed module",100}
    rows[#rows+1]={"Choose four-piece hunting armor bonus",101}
    rows[#rows+1]={"Apply unlocked armor finish to carried hunting armor",102}
    self:menu(p,"Guild Requisitions",
        "Guild marks: "..marks..". Inventory deliveries require free space. Modules are permanent unlocks; only one is active at a time. "..
        "The Shield Module requires completing all four distinct Guild contracts. The Tracking Droid Uplink reduces Master probe/seeker search and tracking intervals from five to three seconds and adds five tracking reports. "..
        "It also unlocks local marked-quarry snapshots in the Dossier. Crafting reinforcements retain the established component rolls. "..
        "The Lodge is a personal, placeable large house: ordinary lot, placement, maintenance and storage rules apply.",rows)
end
function VluHunterRewards:selection(p,sui,event,index)
    if not VluHunterGuild:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not P.integer(n,0,box:getMenuSize()-1) or readData(key(p,"expires"))<os.time() then return end
    local v=box:getMenuObjectID(n);local serial=readData(key(p,"serial"))
    if math.floor(v/1000)~=serial then return end
    deleteData(key(p,"expires"));createEvent(1,self.screenplayName,"action",p,tostring(v-serial*1000))
end
function VluHunterRewards:action(p,arg)
    if not VluHunterGuild:ready(p) or CreatureObject(p):isInCombat() then return end
    local s=VluHunterGuild:load(p);local n=tonumber(arg)
    if not s or not P.integer(n,1,999) or value(p,"rewardPending",1000)~=0 then return end
    if n==100 then
        self:menu(p,"Installed Module",
            "One active module. Wrist: +5 quarry accuracy. Capture: +1 analysis per eligible hit and capture at 20% rather than 15% Health. "..
            "Shield: reserve increases from 20% to 25% of maximum Health, still capped at 30,000. "..
            "Changes have a 60-second lockout and never reset ability cooldowns.",
            {{"Wrist Targeting Module",111},{"Capture Module",112},{"Adaptive Shield Module",113},{"No module",110}})
        return
    elseif n==101 then
        self:menu(p,"Hunting Armor Set",
            "Requires four distinct equipped Guild hunting armor pieces. Select one bonus: +10 quarry accuracy or +10 ordinary attack defense. "..
            "Changes share the 60-second equipment lockout.",
            {{"Precision Set — +10 quarry accuracy",121},{"Bulwark Set — +10 defense",122}})
        return
    elseif n==102 then
        if value(p,"unlockFinish",1)~=1 then return end
        self:menu(p,"Guild Armor Finish",
            "Applies palette choice 1 or 2 to carried, unequipped Guild hunting armor. Unsupported palette channels are left unchanged; "..
            "condition and combat statistics are preserved.",{{"Palette choice 1",131},{"Palette choice 2",132}})
        return
    elseif n>=110 and n<=113 or n==121 or n==122 then
        local ready=value(p,"equipmentReady")
        if not ready or ready>os.time() then return end
        if n<=113 and n~=110 and value(p,"unlockModule"..(n-110),1)~=1 then return end
        save(p,"equipmentReady",os.time()+60)
        if n<=113 then save(p,"module",n-110) else save(p,"armorBonus",n-120) end
        VluHunterGuild:message(p,"Guild equipment configuration updated.");return
    elseif n==131 or n==132 then
        if value(p,"unlockFinish",1)~=1 then return end
        local inv=SceneObject(p):getSlottedObject("inventory");if not inv then return end
        local changed=0
        for i=0,math.min(1000,SceneObject(inv):getContainerObjectsSize())-1 do
            local item=SceneObject(inv):getContainerObject(i)
            local path=SceneObject(item):getTemplateObjectPath()
            if path:match("^object/tangible/wearables/armor/bounty_hunter/vlu_hunter_[a-z_]+%.iff$") then
                for _,channel in ipairs({"/private/index_color_1","/private/index_color_2"}) do
                    local count=TangibleObject(item):getPaletteColorCount(channel)
                    if count and count>n-131 then TangibleObject(item):setCustomizationVariable(channel,n-131);changed=changed+1 end
                end
            end
        end
        VluHunterGuild:message(p,"Updated "..changed.." supported palette channels.");return
    end
    local r=self.catalogue[n];local marks=value(p,"marks",1000000)
    if not r or not marks or s.rank<r.rank or marks<r.cost then return end
    local unlock=r.kind=="module" and "unlockModule"..r.module or r.kind=="tracking" and "unlockTracking" or
        r.kind=="finish" and "unlockFinish" or nil
    if unlock and value(p,unlock,1)~=0 then return end
    if r.chain then for i=1,4 do if value(p,"completedRoute"..i,1)~=1 then
        VluHunterGuild:message(p,"Complete each of the four different Guild contracts first.");return end end end
    local inv
    if not unlock then
        inv=SceneObject(p):getSlottedObject("inventory")
        if not inv or SceneObject(inv):isContainerFullRecursive() then
            VluHunterGuild:message(p,"Make room in your inventory first.");return
        end
    end
    save(p,"rewardPending",n)
    if unlock then save(p,unlock,1)
    else
        local item,problem=VluFactionPrestige:deliver(p,inv,r)
        if not item then
            if problem~="ambiguous" then save(p,"rewardPending",0) end
            VluHunterGuild:message(p,"Delivery could not be confirmed. Marks were not charged.");return
        end
        writeScreenPlayData(p,"VluHunterGuild","rewardObject",string.format("%d",SceneObject(item):getObjectID()))
        SceneObject(item):setCustomObjectName(r.name)
    end
    save(p,"marks",marks-r.cost);save(p,"rewardPending",0)
    VluHunterGuild:message(p,"Delivered "..r.name..".")
end
