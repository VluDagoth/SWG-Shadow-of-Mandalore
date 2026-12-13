local function reward(id, name, template, values)
    local key = "vlu_rare_trophy_" .. id
    local item = key .. "_item"
    addLootItemTemplate(item, {minimumLevel=0, maximumLevel=-1, customObjectName=name,
        directObjectTemplate=template, craftingValues=values,
        customizationStringNames={}, customizationValues={}})
    addLootGroupTemplate(key, {minimumLevel=0, maximumLevel=-1, description="",
        lootItems={{itemTemplate=item, weight=10000000}}})
end

reward("adeen", "Adeen Lightsaber",
    "object/weapon/melee/sword/vlu_hunt_adeen.iff", {
        {"mindamage",103,198,0},
        {"maxdamage",235,436,0},
        {"attackspeed",8.5,5.8,1},
        {"woundchance",11,20,0},
        {"hitpoints",750,1500,0},
        {"zerorangemod",46,25,0},
        {"maxrangemod",46,25,0},
        {"midrange",3,3,0},
        {"midrangemod",46,25,0},
        {"maxrange",7,7,0},
        {"attackhealthcost",120,63,0},
        {"attackactioncost",30,15,0},
        {"attackmindcost",16,7,0},
        {"forcecost",55,55,0},
    })

reward("mustafar", "Mustafarian Lightsaber",
    "object/weapon/melee/sword/vlu_hunt_mustafar.iff", {
        {"mindamage",103,198,0},
        {"maxdamage",235,436,0},
        {"attackspeed",8.5,5.8,1},
        {"woundchance",11,20,0},
        {"hitpoints",750,1500,0},
        {"zerorangemod",46,25,0},
        {"maxrangemod",46,25,0},
        {"midrange",3,3,0},
        {"midrangemod",46,25,0},
        {"maxrange",7,7,0},
        {"attackhealthcost",120,63,0},
        {"attackactioncost",30,15,0},
        {"attackmindcost",16,7,0},
        {"forcecost",55,55,0},
    })

reward("qixoni", "Qixoni Crystal",
    "object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff", {
        {"mindamage",75,75,0},
        {"maxdamage",75,100,0},
        {"attackspeed",1,-1,5},
        {"woundchance",5,9,6},
        {"hitpoints",800,1200,0},
        {"attackhealthcost",0,9,0},
        {"attackactioncost",0,9,0},
        {"attackmindcost",0,9,0},
        {"forcecost",10.9,9.9,0},
        {"color",31,31,0},
        {"quality",6,6,0},
    })

reward("pearl", "Shiny Pearl",
    "object/tangible/component/weapon/lightsaber/lightsaber_module_krayt_dragon_pearl.iff", {
        {"mindamage",100,100,0},
        {"maxdamage",100,100,0},
        {"attackspeed",1,-1,5},
        {"woundchance",5,9,6},
        {"hitpoints",800,1200,0},
        {"attackhealthcost",0,9,0},
        {"attackactioncost",0,9,0},
        {"attackmindcost",0,9,0},
        {"forcecost",11.9,10.9,0},
        {"color",31,31,0},
        {"quality",6,6,0},
    })

reward("kyber", "Kyber Crystal",
    "object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff", {
        {"mindamage",100,100,0},
        {"maxdamage",100,100,0},
        {"attackspeed",1,-1,5},
        {"woundchance",5,9,6},
        {"hitpoints",800,1200,0},
        {"attackhealthcost",0,9,0},
        {"attackactioncost",0,9,0},
        {"attackmindcost",0,9,0},
        {"forcecost",12.9,13.9,0},
        {"color",31,31,0},
        {"quality",6,6,0},
    })

reward("av21", "AV-21 Landspeeder Schematic",
    "object/tangible/loot/loot_schematic/corellian_corvette_landspeeder_av21_schematic.iff", {})
