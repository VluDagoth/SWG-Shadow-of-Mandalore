-- Detached policy only. No loader registration until transactional delivery and
-- effective client assets are validated. Membership is independent of GCW side.
local Policy = {revision=1}
local offers = {}
local function add(id, faction, name, handler, cost, target)
    offers[id]={faction=faction,name=name,handler=handler,cost=cost,target=target}
end
add("gcw_veteran_armor","gcw","Veteran Battle Armor","veteran_armor",100000)
add("gcw_weapon_upgrade","gcw","Military Weapon Upgrade","weapon_upgrade",75000,"weapon")
add("gcw_walker_plating","gcw","Reinforced Walker Plating","walker_plating",150000,"walker")
add("gcw_cannon_cooling","gcw","Improved Cannon Cooling","cannon_cooling",150000,"walker")
add("gcw_ammunition","gcw","Specialized Ammunition","ammunition",15000)
add("gcw_healing_station","gcw","Battlefield Healing Station","healing_station",25000)
add("gcw_shield_generator","gcw","Battlefield Shield Generator","shield_generator",35000)
add("gcw_ammunition_cache","gcw","Battlefield Ammunition Cache","ammunition_cache",20000)
add("gcw_prestige","gcw","Campaign Prestige Requisition","gcw_prestige",150000)
add("dw_beskar","death_watch","Beskar Reinforcement","beskar_upgrade",20,"mandalorian_armor")
add("dw_weapon","death_watch","Clanmaster Weapon Requisition","clan_weapon",30)
add("dw_jetpack","death_watch","Advanced Clan Jetpack","clan_jetpack",40)
add("dw_contract","death_watch","Clanmaster Hunt","clan_contract",0)
add("dw_trophy","death_watch","Clan War Trophy","clan_trophy",5)
add("bs_components","black_sun","Exceptional Component Requisition","premium_component",20)
add("bs_weapon_mod","black_sun","Contraband Weapon Modification","contraband_mod",25,"weapon")
add("bs_stealth_armor","black_sun","Underworld Operative Armor","stealth_armor",30)
add("bs_escape","black_sun","Emergency Escape Equipment","escape_equipment",20)
add("bs_exchange","black_sun","Black Market Exchange","black_market_exchange",5)
add("bs_luxury","black_sun","Vigo's Luxury Requisition","syndicate_luxury",25)

local presets={
    death_watch={bloodguard="Bloodguard",wraith="Wraith",ghost="Ghost",overlord="Overlord"},
    black_sun={thug="Thug",henchman="Henchman",guard="Guard",assassin="Assassin"},
}
for faction, rows in pairs(presets) do
    for id,name in pairs(rows) do
        add(faction.."_paint_"..id,faction,name.." Armor Paint","npc_armor_paint",0,
            faction=="death_watch" and "mandalorian_armor" or "black_sun_bounty_armor")
        offers[faction.."_paint_"..id].preset=id
    end
end
local function integer(n,max)
    return type(n)=="number" and n==n and n>=0 and n<=max and n==math.floor(n)
end
local function copy(row)
    local out={};for k,v in pairs(row) do out[k]=v end;return out
end
function Policy.catalogue()
    local out={};for id,row in pairs(offers) do out[id]=copy(row) end;return out
end
-- All context and capabilities MUST be derived by the server, never SUI input.
-- Tokens are a new spending balance, not rank/merit or NPC faction standing.
function Policy.validate(id, context, capabilities)
    local row=offers[id]
    if not row then return nil,"unknown_reward" end
    if type(context)~="table" or context.player~=true or context.connected~=true
        or context.alive~=true or context.inCombat~=false then return nil,"unavailable" end
    local currency
    if row.faction=="gcw" then
        if (context.gcw~="imperial" and context.gcw~="rebel") or context.vendor~=context.gcw then return nil,"membership" end
        currency="gcw_currency_"..context.gcw
    else
        if type(context.memberships)~="table" or context.memberships[row.faction]~=true
            or context.vendor~=row.faction then return nil,"membership" end
        currency=row.faction.."_reward_tokens"
    end
    if type(capabilities)~="table" or capabilities[id]~=true then return nil,"not_implemented" end
    if not integer(context.balance,2147483647) or context.balance<row.cost then return nil,"balance" end
    if row.target then
        if type(context.target)~="table" or context.target.owned~=true
            or context.target.kind~=row.target or context.target.tradeLocked~=false then return nil,"target" end
        if row.handler=="npc_armor_paint" and context.target.paletteVerified~=true then return nil,"palette_unverified" end
    end
    local result=copy(row);result.currency=currency;result.id=id;result.revision=Policy.revision
    return result
end
return Policy
