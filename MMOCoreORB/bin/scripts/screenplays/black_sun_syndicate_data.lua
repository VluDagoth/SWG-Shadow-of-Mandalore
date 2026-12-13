-- Independent syndicate progression. UTC periods, credits and merit are
-- deliberately bounded; joining is not an economic reward.
VluBlackSunData = {
    version = 1,
    ranks = {
        {0, "Associate", "vlu_black_sun_associate"},
        {25, "Lookout"},
        {50, "Runner"},
        {75, "Courier"},
        {100, "Operative", "vlu_black_sun_operative"},
        {150, "Collector"},
        {200, "Fixer"},
        {250, "Enforcer"},
        {325, "Crew Chief"},
        {400, "Lieutenant", "vlu_black_sun_lieutenant"},
        {500, "Underboss"},
        {625, "District Boss"},
        {750, "Station Chief"},
        {875, "Trusted Agent"},
        {1000, "Vigo's Right Hand", "vlu_black_sun_right_hand"},
        {1200, "Chief of Operations"},
        {1450, "Sector Broker"},
        {1750, "Sector Overseer"},
        {2100, "Territory Chief"},
        {2500, "Director"},
        {3000, "Senior Director"},
        {3600, "Syndicate Consul"},
        {4300, "Vigo"},
    },
    -- Concealed outdoor lounges, not player-owned buildings. Find a collision-
    -- checked point near each anchor; only contacts provide membership services.
    hubs = {
        {planet="yavin4", x=-1200, y=3900, name="The Obsidian Exchange"},
        {planet="tatooine", x=5600, y=-5200, name="The Dust Veil"},
        {planet="corellia", x=0, y=0, radius=6500, name="The Quiet Ledger"},
    },
    routes = {
        {hub=1, planet="yavin4", x=650, y=3830, name="Jungle dead drop"},
        {hub=2, planet="tatooine", x=6600, y=-6030, name="Dune dead drop"},
        {hub=3, planet="corellia", x=0, y=0, radius=6500, name="Corellian wilderness dead drop"},
    },
    contractsPerDay=4, contractSeconds=1800, contractMinimumSeconds=180,
    contractCooldown=600, bond=25000, payment=150000, merit=25,
    intelligenceCost=1000, intelligenceSeconds=1200,
    travelCost=10000, travelCooldown=600,
    dividendRequired=100, dividendCredits=500000,
    market = {
        {name="Black Sun Field Communicator", template="object/tangible/loot/misc/vlu_black_sun_communicator.iff", cost=10000, rank=1, limit=1},
        {name="Black Sun Silencer", template="object/weapon/ranged/pistol/vlu_black_sun_silencer.iff", cost=500000, rank=2, limit=1},
        {name="Black Sun Operative Chestplate", template="object/tangible/wearables/armor/composite/vlu_black_sun_chestplate.iff", cost=750000, rank=2, limit=1, palette=true},
        {name="Black Sun Executive Chair", template="object/tangible/furniture/modern/chair_modern_style_01.iff", cost=150000, rank=2, limit=2},
        {name="Black Sun Executive Table", template="object/tangible/furniture/modern/table_modern_style_01.iff", cost=200000, rank=3, limit=2},
        {name="Black Sun Courier Swoop Deed", template="object/tangible/deed/vehicle_deed/vlu_black_sun_courier_deed.iff", cost=1000000, rank=3, limit=1},
        {name="Contraband Binary Liquid", template="object/tangible/loot/dungeon/death_watch_bunker/binary_liquid.iff", cost=1250000, rank=3, limit=1, rotation=0},
        {name="Contraband Protective Coating", template="object/tangible/loot/dungeon/death_watch_bunker/emulsion_protection.iff", cost=1250000, rank=3, limit=1, rotation=1},
        {name="Contraband Alum Minerals", template="object/tangible/loot/dungeon/death_watch_bunker/mining_drill_reward.iff", cost=1250000, rank=3, limit=1, rotation=2},
    },
    cacheLoot = {
        {name="Recovered Binary Liquid", template="object/tangible/loot/dungeon/death_watch_bunker/binary_liquid.iff"},
        {name="Recovered Protective Coating", template="object/tangible/loot/dungeon/death_watch_bunker/emulsion_protection.iff"},
        {name="Recovered Alum Minerals", template="object/tangible/loot/dungeon/death_watch_bunker/mining_drill_reward.iff"},
    },
}
-- Append only: persisted weekly purchase keys depend on existing market indices.
for _,part in ipairs({{"helmet","Helmet"},{"chest_plate","Chestplate"},{"leggings","Leggings"},
    {"boots","Boots"},{"gloves","Gloves"},{"belt","Belt"},{"bicep_l","Left Bicep"},
    {"bicep_r","Right Bicep"},{"bracer_l","Left Bracer"},{"bracer_r","Right Bracer"}}) do
    table.insert(VluBlackSunData.market,{name="Black Sun Bounty Hunter "..part[2],
        template="object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_"..part[1]..".iff",
        cost=350000,rank=2,limit=1})
end

-- Always-stocked schematic purchases; old indices/weekly limits stay unchanged.
for _,part in ipairs({{"helmet","Helmet"},{"chest_plate","Chestplate"},{"leggings","Leggings"},
    {"boots","Boots"},{"gloves","Gloves"},{"belt","Belt"},{"bicep_l","Left Bicep"},
    {"bicep_r","Right Bicep"},{"bracer_l","Left Bracer"},{"bracer_r","Right Bracer"}}) do
    table.insert(VluBlackSunData.market,{
        name="Bounty Hunter Armor "..part[2].." Schematic",
        template="object/tangible/loot/loot_schematic/death_watch_bounty_hunter_"..part[1].."_schematic.iff",
        cost=1000000,rank=1})
end
