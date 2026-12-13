VluDeathWatchData = {
    ranks = {
        {0, "Initiate", "vlu_death_watch_initiate"},
        {25, "Sentry"},
        {50, "Tracker"},
        {75, "Skirmisher"},
        {100, "Warrior", "vlu_death_watch_warrior"},
        {150, "Vanguard"},
        {200, "Shock Trooper"},
        {250, "Breacher"},
        {325, "Lance Leader"},
        {400, "Veteran", "vlu_death_watch_veteran"},
        {500, "Blademaster"},
        {625, "Rally Captain"},
        {750, "Hunt Captain"},
        {875, "Siege Captain"},
        {1000, "Champion", "vlu_death_watch_champion"},
        {1200, "Banner Captain"},
        {1450, "War Captain"},
        {1750, "Banner Commander"},
        {2100, "Clan Commander"},
        {2500, "Field Marshal"},
        {3000, "War Marshal"},
        {3600, "High Marshal"},
        {4300, "Warmaster"},
    },
    -- Safe outdoor deployment is resolved at runtime, never blindly teleported.
    operations={
        {name="The Forest Terror",planet="endor",x=-3800,y=3200,count=1,mob="vlu_clan_beast",pay=125000,honor=25},
        {name="Rival Executioner",planet="endor",x=-5500,y=3100,count=1,mob="vlu_clan_champion",pay=150000,honor=30},
        {name="Break the Outpost",planet="endor",x=-3800,y=5200,count=4,mob="vlu_clan_raider",pay=200000,honor=40},
        {name="Board the Landed Transport",planet="endor",x=-5500,y=5300,count=6,mob="vlu_clan_raider",pay=250000,honor=50,group=true,objective="transport"},
        {name="Crack the Stronghold",planet="endor",x=-2900,y=4100,count=8,mob="vlu_clan_champion",pay=300000,honor=60,group=true,objective="stronghold"},
        {name="Defend the Supply Shipment",planet="endor",x=-5700,y=4200,count=6,mob="vlu_clan_raider",pay=250000,honor=50,group=true,objective="defense"},
    },
    market={
        {name="Death Watch Field Communicator",template="object/tangible/loot/misc/vlu_death_watch_communicator.iff",cost=10000,rank=1,trophies=0},
        {name="Death Watch Breacher Carbine",template="object/weapon/ranged/carbine/vlu_death_watch_breacher.iff",cost=500000,rank=2,trophies=2},
        {name="Death Watch Champion's Jetpack Deed",template="object/tangible/deed/vehicle_deed/vlu_death_watch_jetpack_deed.iff",cost=1500000,rank=4,trophies=8},
        {name="Death Watch Rancor Hunting Trophy",template="object/tangible/tarkin_custom/decorative/frn_all_trophy_rancor.iff",cost=0,rank=1,trophies=1},
        {name="Death Watch Clan Standard",template="object/tangible/furniture/decorative/vlu_death_watch_standard.iff",cost=0,rank=2,trophies=2},
    },
}
for _,part in ipairs({{"helmet","Helmet"},{"chest_plate","Chestplate"},{"leggings","Leggings"},{"shoes","Boots"},
    {"gloves","Gloves"},{"belt","Belt"},{"bicep_l","Left Bicep"},{"bicep_r","Right Bicep"},{"bracer_l","Left Bracer"},{"bracer_r","Right Bracer"}}) do
    table.insert(VluDeathWatchData.market,{name="Death Watch Veteran "..part[2],template="object/tangible/wearables/armor/mandalorian/vlu_death_watch_"..part[1]..".iff",cost=350000,rank=3,trophies=2,palette=true})
end
for _,item in ipairs({{"Binary Liquid","binary_liquid"},{"Protective Coating","emulsion_protection"},{"Alum Minerals","mining_drill_reward"}}) do
    table.insert(VluDeathWatchData.market,{name=item[1],template="object/tangible/loot/dungeon/death_watch_bunker/"..item[2]..".iff",cost=1000000,rank=1,trophies=0})
end
