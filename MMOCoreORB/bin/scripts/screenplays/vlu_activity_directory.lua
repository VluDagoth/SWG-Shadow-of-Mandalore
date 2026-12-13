-- Curated entries backed by existing public services. Missing actors never
-- become guessed waypoints; only the owning system can enlist/pay a player.
local R={}
R.planetNames={corellia="Corellia",dantooine="Dantooine",dathomir="Dathomir",endor="Endor",lok="Lok",
    naboo="Naboo",rori="Rori",talus="Talus",tatooine="Tatooine",yavin4="Yavin IV",taanab="Tanaab",
    hutta="Nal Hutta",chandrila="Chandrila",mandalore="Mandalore",hoth="Hoth"}
R.rows={
    {id="dead_air",name="Dead Air: Kestrel Wash Rescue",planet="dantooine",
        text="Recover a damaged flight recorder, triangulate the lost survey flight and bring its survivor home on foot."},
    {id="gcw",name="Talus GCW Campaign",planet="talus",pvp=true,
        text="Overt Imperial or Rebel participation. Capture objectives, defend supplies and contribute to the campaign. Take orders at your faction's command map. Retune the field radio, reroute the shield generator, seize the munitions chest or secure the ration cache to earn GCW currency and campaign progress."},
    {id="death_watch",name="Death Watch Contracts",planet="endor",membership="death_watch",
        text="Join Death Watch through its recruiter, then use Clan Services or a Field Communicator. Solo and 2–8 member contracts award credits, honor and war trophies under the daily limits. Membership grants bunker access; normal encounter hazards remain."},
    {id="black_sun",name="Black Sun Syndicate Contracts",planet="yavin4",membership="black_sun",
        text="Join Black Sun through its recruiter. Use syndicate contacts or the communicator for contracts, intelligence and rewards. Contracts award credits and merit; deposits, completion windows and daily limits remain enforced by the syndicate."},
    {id="defectors",name="Defector Rescue and Interception",planet="",pvp=true,
        text="Black Sun and Death Watch members can request a defector operation at White Rag Crossing or mark existing operations from this Journal. Each participant explicitly enrolls at its rally standard for local PvP; the organizer launches. Defeat the guards, escort the real defector east (Black Sun) or west (Death Watch), then hold extraction uncontested for two minutes. Opposing enrolled fighters halt extraction. The winning side earns two beskar fragments, two cipher matrices and one command core per eligible participant; use the rally standard or faction operations to recover earned rewards. No player changes faction."},
    {id="strongholds",name="Underworld Strongholds",planet="",pvp=true,
        text="Black Sun or Death Watch membership required. Request a stronghold through faction operations, travel to its rally standard and explicitly enroll. PvP is mandatory for enrolled participants within the operation. The organizer launches combat. Earn operation materials through the existing reward journal."},
    {id="warren",name="The Warren",planet="dantooine",anchor=8575671,
        text="Explore the Warren's research complex, investigate its evidence and solve its security systems. Public dungeon with its existing quests, enemies and loot. Difficulty varies by encounter; prepare for sustained combat. Detailed quest progress remains in the owning quest system."},
    {id="geonosian_lab",name="Geonosian Bio-Lab",planet="yavin4",anchor=1627780,
        text="Follow a shipment of discarded specimen shells to the laboratory. Inside, investigate its experiments, recover the room codes and navigate the security doors."},
    {id="kimogila_cave",name="Kimogila Cave",planet="lok",cell=7475356,
        text="A public creature dungeon on Lok. Fight through kimogilas and other cave inhabitants for existing creature loot and harvesting opportunities. Enemy difficulty varies; this is not a private expedition. No unified completion counter is exposed to this Journal."},
    {id="exar_temple",name="Exar Kun Temple",planet="yavin4",cell=3465382,
        text="Explore the temple's elite encounters and its existing catacomb entrance. Use the dungeon's original objectives and loot interactions. Prepare for sustained combat. This directory marks the public temple; detailed progress remains in its existing quest systems."},
    {id="death_watch_bunker",name="Death Watch Bunker",planet="endor",cell=5996329,
        text="The bunker contains faction services, encounters and Mandalorian armor crafting activities. Death Watch members retain membership access. Other visitors follow the existing entrance and security requirements. Crafting stations still require the appropriate skills and materials; hazards remain active."},
    {id="bounty_hunting",name="Bounty Hunting",planet="hutta",cell=390000049,
        text="Trace a torn warrant to the Bounty Hunter’s Guild in Bilbousa and review available contracts and their training requirements. Read each mission's target and reward before accepting. Player and Jedi bounty contracts involve PvP under bounty rules. Accepted missions and target objectives are tracked through your datapad; the Guild exchange issues the available warrants."},
    {id="smuggler_contracts",name="Smuggler Contracts",planet="tatooine",
        text="Trace a false-bottom crate to Dust Veil Shipping. Meet the contact to review shipping contracts. Training and tier requirements are checked by the contact. Use your Smuggler mission tools to track the current contract and review its rewards. Underworld exposure can make a Smuggler eligible for PvP bounty missions; review the contact's conditions before accepting."},
    {id="exploration",name="Planetary Exploration and Badges",planet="",
        text="Read a marsh survey on Corellia and follow it into the Agrilat Swamp. Your datapad also lists public Points of Interest on other worlds. Earned exploration badges are displayed in your character sheet. Hidden discoveries retain their original discovery rules; this directory does not reveal concealed entrances or grant badges."},
}
local battles=dofile("scripts/screenplays/vlu_battle_sites.lua")
for _,site in ipairs({"keren","convoy","hoth","canopy","ash"}) do
    local b=battles[site]
    R.rows[#R.rows+1]={id="front_"..site,name=b.name,planet=b.planet,battle=site,text=b.briefing}
end
function R.get(key) for _,row in ipairs(R.rows) do if row.id==key then return row end end end
local function number(p,namespace,key)
    local raw=readScreenPlayData(p,namespace,key)
    if raw==nil or raw=="" then return 0 end
    local value=tonumber(raw)
    if not value or value~=value or value<0 or value~=math.floor(value) or value>2000000000 then return nil end
    return value
end
function R.detail(p,key)
    local row=R.get(key);if not row then return nil end
    local lines={row.name,row.text,row.pvp and "PvP participation: required after explicit enrollment." or "PvP participation: not required by this directory entry."}
    if row.planet~="" then lines[#lines+1]="Planet: "..(R.planetNames[row.planet] or row.planet) end
    if row.membership then
        lines[#lines+1]="Membership: "..(readScreenPlayData(p,"VluFactionMembership",row.membership)=="1" and "joined" or "not joined")
        local namespace=row.membership=="death_watch" and "VluDeathWatch" or "VluBlackSun"
        local merit=number(p,namespace,"merit")
        lines[#lines+1]="Saved honor/merit: "..(merit and tostring(merit) or "unavailable — record needs verification")
        if row.membership=="death_watch" then
            local trophies=number(p,namespace,"trophies")
            lines[#lines+1]="War trophies: "..(trophies and tostring(trophies) or "unavailable")
        end
    elseif key=="gcw" then
        if VluGcwCampaign and type(readVluCampaignJournal)=="function" then
            local state,raw=VluGcwCampaign:load(p)
            if state then lines[#lines+1]="Campaign progress: "..state.total.."; finales: "..state.finales
            elseif raw=="" then lines[#lines+1]="Campaign progress: not yet enrolled"
            else lines[#lines+1]="Campaign progress: temporarily unavailable" end
        else lines[#lines+1]="Campaign progress: temporarily unavailable" end
    elseif key=="exploration" then
        local planets={}
        for _,planet in ipairs({"corellia","dantooine","dathomir","endor","lok","naboo","rori","talus","tatooine","yavin4","taanab","hutta","chandrila","mandalore","hoth"}) do
            if isZoneEnabled(planet) then planets[#planets+1]=R.planetNames[planet] end
        end
        lines[#lines+1]="Available planets: "..table.concat(planets,", ")
    end
    return table.concat(lines,"\n\n")
end
function R.destination(key,p)
    local row=R.get(key);if not row then return nil end
    if row.battle then return getSceneObject(readData("VluOpenBattles:"..row.battle..":post")) end
    local object=row.anchor and getSceneObject(row.anchor)
    if row.cell then
        local cell=getSceneObject(row.cell)
        object=cell and getSceneObject(SceneObject(cell):getParentID())
    end
    if key=="smuggler_contracts" then
        object=getSceneObject(readData("VluSmuggler:hub:1"))
    elseif row.membership and p and readScreenPlayData(p,"VluFactionMembership",key)~="1" then
        object=getSceneObject(readData("VluFactionMembership:contact:"..key))
    elseif key=="death_watch" then
        object=getSceneObject(readData("VluDeathWatch:quartermaster"))
    elseif key=="black_sun" then object=getSceneObject(readData("VluBlackSun:hub:1")) end
    for _=1,3 do
        if not object or SceneObject(object):getParentID()==0 then break end
        object=getSceneObject(SceneObject(object):getParentID())
    end
    if object and SceneObject(object):getParentID()==0 and SceneObject(object):getZoneName()==row.planet then return object end
end
return R
