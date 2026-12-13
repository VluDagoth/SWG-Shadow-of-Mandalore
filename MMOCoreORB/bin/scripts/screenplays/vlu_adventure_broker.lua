-- Disabled until the entire paired release passes its gates. This interface
-- exposes only implemented handlers, not every proposed catalogue route.
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
local WA=dofile("scripts/screenplays/vlu_adventure_world_adapter.lua")
local Journal=dofile("scripts/screenplays/vlu_activity_journal_model.lua")
local Dungeons=dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")
local DungeonRelease=dofile("scripts/screenplays/vlu_dungeon_release.lua")
VluAdventureBroker=ScreenPlay:new{screenplayName="VluAdventureBroker"}
registerScreenPlay("VluAdventureBroker",false)
local order=C.rewardOrder
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function key(p,s) return "VluAdventureBroker:"..id(p)..":"..s end
function VluAdventureBroker:start() end
function VluAdventureBroker:ready(p,host)
    if not p or not host or not SceneObject(p):isPlayerCreature()
        or SceneObject(p):getZoneName()~=SceneObject(host):getZoneName()
        or SceneObject(p):getParentID()~=SceneObject(host):getParentID()
        or not SceneObject(p):isInRangeWithObject(host,8)
        or TangibleObject(host):getLuaStringData("vlu_adventure_broker")~="1" then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
        and not CreatureObject(p):isInCombat()
end
function VluAdventureBroker:message(p,text)
    if p then CreatureObject(p):sendSystemMessage("Expeditions: "..text) end
end
function VluAdventureBroker:menu(p,host,title,text,choices)
    if not self:ready(p,host) then return end
    local serial=readData(key(p,"serial"))+1
    if serial>1000000 then self:message(p,"The expedition menu has reached its session limit. Please contact staff.");return end
    local state={serial=serial,host=id(host),expires=os.time()+60,choices={}}
    local rows={}
    for n,choice in ipairs(choices) do
        state.choices[tostring(n)]=choice.action
        rows[n]={choice.label,serial*100+n}
    end
    writeData(key(p,"serial"),serial)
    writeStringSharedMemory(key(p,"menu"),assert(Codec.encode(state)))
    LuaSuiManager():sendListBox(host,p,title,text,2,"Cancel","","Choose",
        self.screenplayName,"selection",32,rows)
end
function VluAdventureBroker:show(p,host)
    if not self:ready(p,host) then return end
    if VluAdventureProgression then VluAdventureProgression:reconcile(p) end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    if not j then self:message(p,"Your expedition record needs verification. No rewards were changed.");return end
    local choices={{label="View expedition rewards",action="rewards"},
        {label="Galactic Activity Journal",action="journal_1"},
        {label="View artifact collections",action="collections"}}
    if j.pending then table.insert(choices,1,{label="Collect your pending reward",action="claim"}) end
    -- The survey handler checks legal wilderness, current run and cooldowns.
    choices[#choices+1]={label="Survey for an archaeological expedition",action="survey"}
    choices[#choices+1]={label="Begin a Great Hunt on Mandalore",action="hunt"}
    choices[#choices+1]={label="Search for the lost convoy on Hoth",action="hoth"}
    choices[#choices+1]={label="Intercept your underworld rival",action="nemesis"}
    choices[#choices+1]={label="Establish a guild field campaign",action="guild"}
    choices[#choices+1]={label="View your guild's campaign progress",action="guild_progress"}
    choices[#choices+1]={label="Request defector rescue (voluntary local PvP)",action="defector_request"}
    choices[#choices+1]={label="Mark defector operations for rescue / interception",action="defector_find"}
    choices[#choices+1]={label="Review contested salvage (opt-in PvP)",action="salvage"}
    choices[#choices+1]={label="Disable and board an enemy NPC walker",action="walker_boarding"}
    choices[#choices+1]={label="Board the stolen shipment (Death Watch)",action="boarding"}
    choices[#choices+1]={label="Infiltrate the Obsidian Vault (Black Sun)",action="heist"}
    choices[#choices+1]={label="Enter the rotating ruin challenge",action="challenge"}
    choices[#choices+1]={label="Uncover the shipment's Mandalorian legacy",action="finale"}
    choices[#choices+1]={label="Recover interrupted expedition progress",action="recover"}
    local text="Expedition tokens: "..j.tokens..". Earn tokens by completing expeditions. "..
        "A full inventory never forfeits a paid reward; use Collect your pending reward after making room."
    if j.active then text=text.."\nCurrent expedition: "..C.routes[j.active.route].name end
    self:menu(p,host,"Expedition Bureau",text,choices)
end
function VluAdventureBroker:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 then return end
    local host=LuaSuiBox(sui):getUsingObject()
    if not self:ready(p,host) then return end
    local state=Codec.decode(readStringSharedMemory(key(p,"menu")) or "")
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if type(state)~="table" or state.host~=id(host) or type(state.expires)~="number"
        or state.expires<os.time() or type(state.serial)~="number" or type(state.choices)~="table"
        or not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize() then return end
    local choice=state.choices[tostring(n+1)]
    if type(choice)~="string" or box:getMenuObjectID(n)~=state.serial*100+n+1 then return end
    deleteStringSharedMemory(key(p,"menu")) -- consume before queueing any mutation
    createEvent(1,self.screenplayName,"action",p,id(host)..":"..choice)
end
function VluAdventureBroker:action(p,args)
    local hostId,action=args:match("^(%d+):([%w_]+)$")
    local host=hostId and getSceneObject(hostId)
    if not action or not self:ready(p,host) then return end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    if not j then return end
    if action:match("^begin_[a-z_]+$") then
        local definition=Dungeons[action:sub(7)]
        local handler=definition and _G[definition.handler]
        if not handler or not handler:queue("request",p) then self:message(p,"Dungeon admission is unavailable; nothing was spent.") end
    elseif action:match("^journal_%d+$") then
        local page=Journal.entries(C,j,"",tonumber(action:match("(%d+)$")))
        if not page then return end
        local choices={}
        for _,row in ipairs(page.rows) do
            choices[#choices+1]={label=(row.active and "[Active] " or "")..row.name..
                " — completed "..row.completed,action="activity_"..row.id}
        end
        if self.screenplayName=="VluActivityJournal" then
            choices[#choices+1]={label="Capture selected live bounty target",action="bounty_capture"}
            choices[#choices+1]={label="Escape bounty restraints",action="bounty_escape"}
            choices[#choices+1]={label="Gather rumors while performing in a cantina",action="cantina_gather"}
        end
        if page.page>1 then choices[#choices+1]={label="Previous page",action="journal_"..(page.page-1)} end
        if page.page<page.pages then choices[#choices+1]={label="Next page",action="journal_"..(page.page+1)} end
        if self.screenplayName=="VluActivityJournal" then
            choices[#choices+1]={label="Faction campaigns, public dungeons and exploration",action="directory"}
        end
        if self.screenplayName~="VluActivityJournal" then choices[#choices+1]={label="Return to Bureau",action="home"} end
        self:menu(p,host,"Galactic Activity Journal", "Expeditions — page "..page.page.." of "..page.pages..
            ". Select an activity to inspect objectives, requirements, rewards and your saved progress.",choices)
    elseif action:match("^activity_[a-z_]+$") then
        local route=action:sub(10)
        local text=Journal.detail(C,j,route,os.time())
        if not text then return end
        local choices={{label="Back to activities",action="journal_1"},{label="Return",action="home"}}
        local active=j.active and j.active.route==route
        if not active then text=VluJournalTrailSites:description(p,route).."\n"..text end
        if route=="cantina_hunt" then
            text=text.."\nGather a fresh rumor while performing in a cantina before following this trail."
        end
        if route:match("^beast_") then text=text.."\nMaster Creature Handlers must bring their selected companion." end
        local dungeon=Dungeons[route]
        if dungeon then
            text=text.."\nSolo expedition against elite level-350 enemies. "..dungeon.tips
            if not DungeonRelease.admissions then text=text.."\nDungeon admission is temporarily closed." end
        end
        table.insert(choices,1,{label=active and "Mark current objective" or "Mark field site",action="track_"..route})
        self:menu(p,host,"Galactic Activity Journal",text,choices)
    elseif action:match("^track_[a-z_]+$") then
        VluActivityJournal:track(p,action:sub(7))
    elseif action=="defector_request" then
        if VluUnderworldStrongholds then VluUnderworldStrongholds:queue("defector",p,nil,"") end
    elseif action=="defector_find" then
        if VluUnderworldStrongholds then VluUnderworldStrongholds:markDefectors(p) end
    elseif action=="home" then self:show(p,host)
    elseif action=="recover" then
        if type(readVluAdventureWorld)~="function" then self:message(p,"Recovery is temporarily unavailable.");return end
        local world=WA.load(WA.native(p),C)
        if not world then self:message(p,"The expedition recovery record needs verification. Nothing was changed.");return end
        if world.claims[id(p)] then
            if not WA.claim(WA.native(p),C,id(p)) then self:message(p,"Your earned progress is retained. Try recovery again shortly.");return end
            j=A.load(backend,id(p),C)
            if not j then return end
        end
        if j.escape and (not VluAdventureTravel or not VluAdventureTravel:recover(p)) then
            self:message(p,"Your safe return is still pending. Your rewards are retained.");return
        end
        if j.active then
            local handler=({excavation=VluExcavation,hunt=VluGreatHunts,hoth=VluHothExpeditions,
                nemesis=VluAdventureNemesis,guild=VluGuildExpeditions,salvage=VluContestedSalvage,
                convoy_escort=VluConvoyEscort,convoy_raid=VluConvoyRaid,cantina_hunt=VluCantinaIntelligence,walker_boarding=VluWalkerBoarding,boarding=VluBoardingRaid,heist=VluObsidianHeist,challenge=VluRuinsChallenge,finale=VluShipmentFinale,
                beast_experiment=VluBeastExperiment,beast_rescue=VluBeastRescue,
                beast_pack=VluBeastPack,beast_trial=VluBeastTrial,prison_ship=VluPrisonShip,
                siege_foundry=VluSiegeFoundry,treasury_vault=VluTreasuryVault,
                subglacial_station=VluSubglacialStation,slaver_citadel=VluSlaverCitadel})[j.active.route]
            local state=handler and handler:load();local active=false
            if not state then self:message(p,"This expedition needs staff verification. Nothing was abandoned.");return end
            for owner,r in pairs(state.runs) do
                if r.generation==j.active.generation and (owner==id(p) or (r.members and r.members[id(p)])) then active=true end
            end
            if active then self:message(p,"Your expedition is still running. Return to its objective.");return end
            if not A.transition(backend,id(p),C,"abandon",j.active.id,os.time()) then
                self:message(p,"Recovery is busy. Your saved progress is retained; try again shortly.");return
            end
        end
        self:message(p,"Recovery complete. Earned rewards are retained; interrupted attempts can be retried after their short cooldown.")
    elseif action=="guild_progress" then
        if type(readVluAdventureGuild)~="function" or type(readVluAdventureWorld)~="function" then
            self:message(p,"Guild campaign records are temporarily unavailable.");return
        end
        -- Never accept a guild identifier from the menu or faction standing.
        local guild=readVluAdventureGuild(p)
        if type(guild)~="string" or not guild:match("^[1-9]%d*$") then
            self:message(p,"Join a player guild to view its shared campaign record.");return
        end
        local world=WA.load(WA.native(p),C)
        if not world then self:message(p,"Your guild's campaign record could not be verified. Nothing was changed.");return end
        local record=world.guilds[guild]
        local cycle=math.floor(os.time()/604800)
        local total=record and record.campaigns or 0
        local weekly=record and record.week==cycle and record.weekly or 0
        self:menu(p,host,"Guild Campaign Progress",
            "Completed guild campaigns: "..total.."\nCompleted this weekly cycle: "..weekly..
            "\nNext weekly reset: "..os.date("!%Y-%m-%d %H:%M UTC",(cycle+1)*604800)..
            "\nA completed field campaign counts once for the guild, not once per participant. "..
            "Each eligible participant retains their own earned expedition reward, including pending recovery claims.",
            {{label="Return",action="home"}})
    elseif action=="salvage" then
        self:menu(p,host,"Contested Salvage — PvP Consent",
            "You must already be an overt Imperial or Rebel. Enemy overt players may attack you under normal faction rules. "..
            "Hold the cargo against scavengers and interruption. Death, disconnecting or leaving overt status ends the attempt. "..
            "This does not flag other players, change your faction, or risk anyone's stored belongings.",
            {{label="Accept the overt PvP expedition",action="salvage_accept"},{label="Cancel",action="home"}})
    elseif action=="salvage_accept" then
        if not VluContestedSalvage or not VluContestedSalvage:accept(p) then
            self:message(p,"Contested salvage is unavailable. Nothing was spent or changed.")
        end
    elseif action=="survey" or action=="hunt" or action=="hoth" or action=="nemesis" or action=="guild" or
        action=="convoy_escort" or action=="convoy_raid" or action=="cantina_hunt" or action=="walker_boarding" or action=="boarding" or action=="heist" or action=="challenge" or action=="finale" then
        local handler=VluExcavation
        if action=="hunt" then handler=VluGreatHunts end
        if action=="hoth" then handler=VluHothExpeditions end
        if action=="nemesis" then handler=VluAdventureNemesis end
        if action=="guild" then handler=VluGuildExpeditions end
        if action=="convoy_escort" then handler=VluConvoyEscort end
        if action=="convoy_raid" then handler=VluConvoyRaid end
        if action=="cantina_hunt" then handler=VluCantinaIntelligence end
        if action=="walker_boarding" then handler=VluWalkerBoarding end
        if action=="boarding" then handler=VluBoardingRaid end
        if action=="heist" then handler=VluObsidianHeist end
        if action=="challenge" then handler=VluRuinsChallenge end
        if action=="finale" then handler=VluShipmentFinale end
        if not handler or not handler:queue("request",p) then
            self:message(p,"Expedition surveys are temporarily unavailable. No tokens were spent.")
        end
    elseif action=="collections" then
        if VluAdventureProgression then VluAdventureProgression:reconcile(p) end
        local labels={convoy_record="Recovered Convoy Manifest",rumor_record="Cantina Intelligence Dossier",walker_record="Recovered Walker Orders",artifact_record="Recovered Artifact",ruin_legacy="Mandalorian Ruin Archive",
            shipment_manifest="Recovered Shipment Manifest",vault_cipher="Obsidian Vault Cipher",
            beast_record="Great Hunt Field Record",convoy_record="Lost Convoy Record",
            salvage_record="Recovered Technology",campaign_record="Supply Line Campaign",
            nemesis_record="Rival Commander Dossier",challenge_record="Ruins Expedition Archive",
            beast_experiment_record="Experiment Containment",beast_rescue_record="Poacher Rescue",
            beast_pack_record="Dangerous Pack",beast_trial_record="Companion Field Mastery"}
        local lines={};for key,label in pairs(labels) do lines[#lines+1]=label..": "..(j.collections[key]==1 and "Collected" or "Not collected") end
        table.sort(lines)
        self:menu(p,host,"Expedition Collections",table.concat(lines,"\n")..
            "\n\nTitles: Relic Seeker requires the artifact and ruins records; Convoy Pathfinder requires convoy and Great Hunt records. "..
            "Keeper of the Lost Archive requires the ten original expedition collections. Companion Warden requires all four companion contracts. Earned titles remain selectable permanently.",{{label="Return",action="home"}})
    elseif action=="rewards" then
        local choices={}
        for _,name in ipairs(order) do
            local reward=C.rewards[name]
            choices[#choices+1]={label=reward.name.." — "..reward.cost.." expedition tokens",action="quote_"..name}
        end
        self:menu(p,host,"Expedition Rewards","Token balance: "..j.tokens..". Some rewards also require completed collections.",choices)
    elseif action=="claim" then
        local object=A.deliver(backend,id(p),C)
        if object then self:message(p,"Your reward was delivered to your inventory.")
        elseif j.pending then self:message(p,"Delivery is still pending. Make room, leave combat, and try again. You will not be charged again.")
        else self:message(p,"You have no pending reward.") end
    else
        local kind,name=action:match("^(%a+)_([a-z_]+)$")
        local reward=name and C.rewards[name]
        if not reward then return end
        if kind=="quote" then
            if j.pending then self:message(p,"Collect your pending reward before making another purchase.");return end
            self:menu(p,host,"Confirm Expedition Reward",reward.name.." costs "..reward.cost..
                " expedition tokens. "..(reward.description or "A permanent decoration for your home or guild hall.")..
                " Your reward remains claimable if delivery cannot finish immediately.",
                {{label="Purchase for "..reward.cost.." expedition tokens",action="buy_"..name},{label="Cancel purchase",action="home"}})
        elseif kind=="buy" then
            local committed,why=A.transition(backend,id(p),C,"reserveReward",name,os.time())
            if not committed then
                self:message(p,why=="already_claimed" and "You have already received this one-time trophy." or
                    why=="victories" and "Complete this reward's required number of rival pursuits first; see its description." or
                    why=="collection" and "Complete this reward's required collections first." or
                    "Purchase unavailable: check your token balance and pending reward, then try again.");return
            end
            if A.deliver(backend,id(p),C) then self:message(p,"Your reward was delivered to your inventory.")
            else self:message(p,"Purchase saved. Use Collect your pending reward after making inventory space.") end
        end
    end
end
VluAdventureBrokerMenu={}
function VluAdventureBrokerMenu:fillObjectMenuResponse(obj,response,p)
    if VluAdventureBroker:ready(p,obj) then LuaObjectMenuResponse(response):addRadialMenuItem(20,3,"Expedition Bureau") end
end
function VluAdventureBrokerMenu:handleObjectMenuSelect(obj,p,selection)
    if selection==20 then VluAdventureBroker:show(p,obj) end
    return 0
end
