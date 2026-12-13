-- Pure policy; only explicitly implemented recipes have runtime capabilities.
-- Quotes never debit currency or grant rewards. The vendor supplies trusted
-- eligibility and the native adapter persists each debit/delivery transition.
local Policy = { revision = 1, quoteLifetime = 120 }
local release = dofile('scripts/screenplays/vlu_recruiter_release.lua')
local MAX_CURRENCY = 2000000000 -- exact native GCW checkpoint ceiling
local currencies = { imperial = "gcw_currency_imperial", rebel = "gcw_currency_rebel" }
local catalogue = {
	war_chest_components = { name="Crafting Supply War Chest", category="war_chests", handler="choice_bundle", cost=12000, maxQuantity=10 },
	war_chest_medical = { name="Medical Supply War Chest", category="war_chests", handler="choice_bundle", cost=8000, maxQuantity=10 },
	war_chest_repairs = { name="Repair Supply War Chest", category="war_chests", handler="choice_bundle", cost=8000, maxQuantity=10 },
	veteran_armor_finish = { name="Veteran Armor Finish", category="armor_appearances", handler="armor_finish", cost=100000, maxQuantity=1, participation=10000 },
	military_decoration = { name="Military Decoration Requisition", category="military_decorations", handler="decoration", cost=15000, maxQuantity=10 },
	deployment_beacon = { name="Personal Deployment Beacon", category="deployment_beacons", handler="deployment_beacon", cost=10000, maxQuantity=1, cooldownSeconds=900 },
	supply_station = { name="Battlefield Supply Station", category="supply_stations", handler="supply_station", cost=25000, maxQuantity=1, lifetimeSeconds=1200, charges=30, cooldownSeconds=3600 },
	special_operation = { name="Special Operations Contract", category="special_operations", handler="operation_contract", cost=20000, maxQuantity=1, participation=5000 },
	vehicle_finish = { name="Military Vehicle Finish", category="vehicle_customization", handler="vehicle_finish", cost=75000, maxQuantity=1 },
	campaign_commendation = { name="Campaign Commendation", category="campaign_commendations", handler="commendation", cost=50000, maxQuantity=1, participation=25000, unique=true },
	guild_war_project = { name="Guild War Project Contribution", category="guild_projects", handler="guild_contribution", cost=10000, maxQuantity=10, requiresGuild=true },
	captured_collectible = { name="Captured Equipment Requisition", category="captured_equipment", handler="captured_collectible", cost=100000, maxQuantity=1, participation=10000 },
	campaign_room = { name="Campaign Room War Table", category="campaign_room", handler="campaign_room", cost=150000, maxQuantity=1, participation=25000 },
}
for _,item in ipairs(dofile('scripts/screenplays/vlu_gcw_reward_items.lua')) do
    catalogue[item[1]]={name=item[2],cost=item[3],category="inventory_requisitions",
        handler="inventory_item",maxQuantity=1,faction=item[5],participation=item[7],requiresFinale=item[8]}
end
for _,item in ipairs(dofile('scripts/screenplays/vlu_gcw_upgrade_recipes.lua')) do
    catalogue[item.id]={name=item.name,cost=item.cost,category="permanent_upgrades",
        handler="permanent_upgrade",maxQuantity=1,rank=item.rank,track=item.track}
end
catalogue.gcw_guild_contribution={name="Guild War Project: 10,000 Points",category="guild_projects",
    handler="guild_contribution",cost=10000,maxQuantity=1,requiresGuild=true}
catalogue.gcw_guild_major_contribution={name="Guild War Project: 100,000 Points",category="guild_projects",
    handler="guild_contribution",cost=100000,maxQuantity=1,requiresGuild=true}

local function integer(value, maximum)
	return type(value)=="number" and value==value and value>=0
		and value<=maximum and value==math.floor(value)
end

for _,item in ipairs(dofile('scripts/screenplays/vlu_recruiter_catalogue.lua').rows) do
    assert(not catalogue[item.id],"Duplicate requisition identity")
    catalogue[item.id]=item
end

function Policy.currencyFor(faction,id)
	if currencies[faction] and catalogue[id] and catalogue[id].currency=="faction" then return "faction_points_"..faction end
	return currencies[faction]
end

-- Return detached catalogue rows so callers cannot alter authoritative prices.
function Policy.catalogue()
	local copy = {}
	for id, row in pairs(catalogue) do
		copy[id] = {}
		for key, value in pairs(row) do copy[id][key] = value end
	end
	return copy
end

function Policy.quote(id, quantity, context, capabilities, now)
	if release.purchases~=true then return nil,"purchases_temporarily_paused" end
	if type(context)~="table" or context.player~=true or context.connected~=true
		or context.alive~=true or context.canShop~=true then return nil,"unavailable" end
	local currency = Policy.currencyFor(context.faction,id)
	if currency==nil or context.vendorFaction~=context.faction then return nil,"faction" end
	local row = catalogue[id]
	if row==nil then return nil,"unknown_reward" end
	if row.faction and row.faction~=context.faction then return nil,"faction" end
	if type(capabilities)~="table" or capabilities[row.handler]~=true then return nil,"not_implemented" end
	if not integer(quantity,row.maxQuantity) or quantity==0 then return nil,"quantity" end
	if not integer(context.balance,MAX_CURRENCY) then return nil,"balance" end
	if not integer(now,9007199254740000) then return nil,"time" end
	local cost = row.cost * quantity
	if cost>MAX_CURRENCY or context.balance<cost then return nil,"insufficient_currency" end
	if row.currency=="faction" and context.balance-cost<200 then return nil,"minimum_standing" end
	if row.requiresGuild and context.inGuild~=true then return nil,"guild" end
	if row.requiresFinale and (not integer(context.campaignFinales,2000000000) or context.campaignFinales<1) then return nil,"finale_victory" end
	if row.rank and (not integer(context[row.track..'Rank'],3) or context[row.track..'Rank']<row.rank) then return nil,"rank" end
	if row.participation and (not integer(context.participation,MAX_CURRENCY)
		or context.participation<row.participation) then return nil,"participation" end
	if row.unique and type(context.owned)~="table" then return nil,"ownership_unavailable" end
	if row.unique and context.owned[id] then return nil,"already_owned" end
	return { id=id, quantity=quantity, cost=cost, currency=currency, faction=context.faction,
		revision=Policy.revision, issuedAt=now, expiresAt=now+Policy.quoteLifetime }
end

-- Recheck price, affiliation, balance, ownership and eligibility before the
-- future atomic debit/delivery operation. This is not a replay ledger itself.
function Policy.revalidate(quote, context, capabilities, now)
	if type(quote)~="table" or quote.revision~=Policy.revision
		or not integer(quote.issuedAt,9007199254740000)
		or quote.expiresAt~=quote.issuedAt+Policy.quoteLifetime
		or not integer(now,9007199254740000) or now<quote.issuedAt or now>=quote.expiresAt then
		return nil,"expired_quote"
	end
	local current,reason = Policy.quote(quote.id,quote.quantity,context,capabilities,now)
	if not current then return nil,reason end
	if current.cost~=quote.cost or current.currency~=quote.currency or current.faction~=quote.faction then
		return nil,"changed_quote"
	end
	return current
end

return Policy
