-- All legend variants inherit attack animations and weapons from their species.
local function legend(id, name, parent, health, minHit, maxHit, loot)
    CreatureTemplates:addCreatureTemplate(parent:new {
        customName=name, randomNameTag=false, socialGroup="", faction="",
        conversationTemplate="", level=health >= 10000000 and 550 or 350,
        baseHAM=health, baseHAMmax=health, damageMin=minHit, damageMax=maxHit,
        armor=3, chanceHit=4, resists={80,80,75,75,75,70,80,75,70},
        pvpBitmask=ATTACKABLE + AGGRESSIVE, creatureBitmask=KILLER,
        optionsBitmask=AIENABLED, tamingChance=0, lootGroups=loot or {},
    }, "vlu_legend_" .. id)
end

local function drop(group, chance)
    return {groups={{group=group, chance=10000000}}, lootChance=chance}
end

legend("glass","The Glass Krayt",krayt_dragon_ancient,24000000,30000,52000,
    {drop("vlu_legend_pearl",1500000),drop("vlu_legend_scale",3000000)})
legend("basilisk","The Last Basilisk",death_watch_s_battle_droid:new {templates={"object/mobile/vlu_basilisk_boss.iff"}},23000000,28000,54000)
legend("smith","Death Watch Forge Smith",death_watch_bloodguard,4200000,13000,24000,
    {drop("vlu_legend_segment",10000000)})
legend("keeper","The Bell-Keeper",nightsister_elder,18000000,32000,49000,{drop("vlu_legend_bell",1200000)})
for index,name in ipairs({"Iron","Silver","Obsidian"}) do
    legend("guardian"..index,name.." Bell Guardian",nightsister_elder,4400000,14000,26000,
        {drop("vlu_legend_staff"..index,10000000)})
end
legend("maw","The White Maw",vlu_hoth_wampa,26000000,35000,58000)
local divingArmor={}
for _,piece in ipairs({"helmet","chest_plate","leggings","boots","gloves","backpack"}) do
    table.insert(divingArmor,{objectTemplate="object/tangible/wearables/armor/marine/armor_marine_"..piece..".iff",
        customizationVariables={}})
end
addOutfitGroup("vlu_collector_diving_armor",{divingArmor})
legend("collector","The Drowned Collector",bounty_hunter:new {
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},outfit="vlu_collector_diving_armor",
},20000000,29000,50000,
    {drop("vlu_legend_helmet",2500000)})
legend("vault_beast","Flooded Vault Behemoth",rancor,6500000,20000,32000)
legend("cannon","Basilisk Cannon Mount",death_watch_s_battle_droid,2400000,4000,8000)
CreatureTemplates:addCreatureTemplate(wampa_be:new {
    customName="White Maw Wampa",templates={"object/mobile/vlu_hoth_wampa.iff"},scale=1.25,
},"vlu_white_maw_specimen")

CreatureTemplates:addCreatureTemplate(death_watch_s_battle_droid:new {
    customName="Dormant Basilisk",templates={"object/mobile/vlu_basilisk_boss.iff"},
    faction="",socialGroup="",pvpBitmask=0,creatureBitmask=0,optionsBitmask=0,
    attacks={},weapons={},lootGroups={},tamingChance=0,
},"vlu_legend_dormant")
