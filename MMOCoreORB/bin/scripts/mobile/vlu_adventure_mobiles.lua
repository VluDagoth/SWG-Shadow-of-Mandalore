-- Private objective enemies: rewards are paid only through the expedition
-- journal. No ordinary XP, harvested resources, taming or loot farming.
assert(bounty_hunter,"Adventure encounter parent must be registered first")
CreatureTemplates:addCreatureTemplate(Creature:new {
    customName="Prototype Siege Walker",level=350,baseHAM=1500000,baseHAMmax=1500000,
    damageMin=8000,damageMax=14000,chanceHit=2,armor=3,resists={75,75,75,75,75,35,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,faction="",socialGroup="",baseXp=0,lootGroups={},
    tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/atst.iff"},optionsBitmask=AIENABLED,diet=NONE,
    defaultAttack="defaultdroidattack",defaultWeapon="object/weapon/ranged/vehicle/vehicle_atst_ranged.iff",
},"vlu_dungeon_foundry_prototype")
for _,row in ipairs({
    {"prison_guard","Imperial Prison Security",false},{"prison_warden","Pursuing Prison Warden",true},
    {"foundry_guard","Foundry Assault Trooper",false},{"foundry_commander","Siege Foundry Commander",true},
    {"treasury_guard","Treasury Lockdown Enforcer",false},{"treasury_custodian","Black Sun Treasury Custodian",true},
    {"citadel_guard","Slave Market Enforcer",false},{"citadel_champion","Hutt Arena Champion",true},
}) do
    local boss=row[3]
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=row[2],randomNameTag=false,level=350,baseHAM=boss and 4000000 or 900000,
        baseHAMmax=boss and 4000000 or 900000,damageMin=boss and 12000 or 7000,damageMax=boss and 20000 or 12000,
        chanceHit=2,armor=3,resists={75,75,75,75,75,35,75,75,75},
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},faction="",socialGroup="",
        conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
    },"vlu_dungeon_"..row[1])
end
for _,row in ipairs({{"station_subject","Escaped Cryogenic Subject",900000,7000,12000},
    {"station_apex","Subglacial Apex Experiment",4500000,13000,21000}}) do
    CreatureTemplates:addCreatureTemplate(Creature:new {
        customName=row[2],level=350,baseHAM=row[3],baseHAMmax=row[3],damageMin=row[4],damageMax=row[5],
        chanceHit=2,armor=3,resists={75,75,75,35,90,75,75,75,75},pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,
        faction="",socialGroup="",tamingChance=0,baseXp=0,lootGroups={},meatAmount=0,hideAmount=0,boneAmount=0,
        templates={"object/mobile/vlu_hoth_wampa.iff"},weapons={},diet=CARNIVORE,optionsBitmask=AIENABLED,
        attacks={{"posturedownattack",""},{"creatureareaknockdown",""}},
    },"vlu_dungeon_"..row[1])
end
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Released Captive",randomNameTag=false,level=100,baseHAM=500000,baseHAMmax=500000,
    damageMin=1,damageMax=1,chanceHit=1,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=0,baseXp=0,lootGroups={},faction="",socialGroup="",
    conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},weapons={},attacks={},
},"vlu_dungeon_captive")
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Hardened Beast Poacher",randomNameTag=false,level=350,baseHAM=600000,baseHAMmax=600000,
    damageMin=5000,damageMax=8500,chanceHit=2,armor=3,resists={75,75,75,35,75,75,75,75,75},
    weapons={"vlu_expedition_rifle"},attacks={{"flurryshot2",""},{"headshot3",""}},
    pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
    faction="",socialGroup="",conversationTemplate="",tamingChance=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
    meatAmount=0,hideAmount=0,boneAmount=0,
},"vlu_beast_contract_poacher")
CreatureTemplates:addCreatureTemplate(Creature:new {
    customName="Distressed Rescue Rancor",level=70,baseHAM=150000,baseHAMmax=150000,
    damageMin=1,damageMax=1,chanceHit=1,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=0,creatureBitmask=0,baseXp=0,lootGroups={},faction="",socialGroup="",tamingChance=0,
    templates={"object/mobile/rancor.iff"},weapons={},attacks={},diet=CARNIVORE,optionsBitmask=AIENABLED,
    meatAmount=0,hideAmount=0,boneAmount=0,
},"vlu_beast_contract_captive")
for _,row in ipairs({
    {"guard","Stronghold Enforcer",1500000,10000,16000},
    {"commander","Stronghold Commander",5000000,16000,24000},
}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=row[2],randomNameTag=false,level=350,baseHAM=row[3],baseHAMmax=row[3],
        damageMin=row[4],damageMax=row[5],chanceHit=2,armor=3,resists={75,75,75,75,75,75,75,75,75},
        weapons={"vlu_expedition_rifle"},attacks={{"flurryshot2",""},{"headshot3",""},{"strafeshot2",""}},
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_stronghold_"..row[1])
end
for _,row in ipairs({
    {"boarding_defender","Shipment Armory Defender",1000000,8000,13000,75,75},
    {"ruin_defender","Awakened Archive Defender",1000000,8000,13000,75,75},
    {"vault_response_assault","Vault Assault Response",1200000,9000,15000,75,75},
    {"vault_response_stealth","Unprepared Vault Response",800000,6500,11000,75,75},
    {"vault_response_slicing","Disrupted Vault Response",1000000,7500,12500,45,45},
    {"vault_response_bribery","Reduced Vault Response",850000,7500,12000,60,60},
}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=row[2],randomNameTag=false,level=350,baseHAM=row[3],baseHAMmax=row[3],
        damageMin=row[4],damageMax=row[5],chanceHit=2,armor=3,
        resists={row[6],row[7],75,75,75,75,75,75,75},
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_"..row[1])
end
for rotation=1,3 do
    local resists={75,75,75,75,75,75,75,75,75}
    if rotation==1 then resists[5]=90;resists[4]=35
    elseif rotation==2 then resists[6]=90;resists[1]=35
    else resists[7]=90;resists[2]=35 end
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=({"Frostbound Archive Guardian","Stormbound Archive Guardian","Venomous Archive Guardian"})[rotation],
        randomNameTag=false,level=350,baseHAM=4000000,baseHAMmax=4000000,
        damageMin=12000,damageMax=20000,chanceHit=2,armor=3,resists=resists,
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_ruin_guardian_"..rotation)
end
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Hardened Cargo Scavenger",randomNameTag=false,level=350,
    baseHAM=750000,baseHAMmax=750000,damageMin=6000,damageMax=10000,
    chanceHit=2,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
    faction="",socialGroup="",conversationTemplate="",tamingChance=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
    meatAmount=0,hideAmount=0,boneAmount=0,
},"vlu_salvage_scavenger")
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Tomb Raider",randomNameTag=false,level=350,
    baseHAM=600000,baseHAMmax=600000,damageMin=5000,damageMax=8500,
    chanceHit=2,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
    faction="",socialGroup="",conversationTemplate="",tamingChance=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
    meatAmount=0,hideAmount=0,boneAmount=0,
},"vlu_excavation_raider")
-- The legacy `wampa` mobile is not in the active loader. Use the registered
-- base class and explicit, audited appearance/attacks instead of a nil parent.
assert(Creature,"Convoy creature base must be registered first")
CreatureTemplates:addCreatureTemplate(Creature:new {
    customName="Whiteout Wampa",level=350,baseHAM=600000,baseHAMmax=600000,
    damageMin=5000,damageMax=8500,chanceHit=2,armor=3,
    resists={75,75,75,35,90,75,75,75,75},pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,
    faction="",socialGroup="",tamingChance=0,baseXp=0,lootGroups={},meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/vlu_hoth_wampa.iff"},weapons={},diet=CARNIVORE,optionsBitmask=AIENABLED,
    attacks={{"posturedownattack",""},{"creatureareaknockdown",""}},
},"vlu_convoy_wampa")
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Stranded Convoy Scout",level=100,baseHAM=500000,baseHAMmax=500000,
    damageMin=100,damageMax=200,chanceHit=1,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=0,faction="",socialGroup="",baseXp=0,lootGroups={},
    conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
},"vlu_convoy_survivor")
for _,row in ipairs({{"courier","Command Courier",500000,4500,7000},
    {"guard","Reinforced Command Guard",850000,6500,10500}}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=row[2],randomNameTag=false,level=350,baseHAM=row[3],baseHAMmax=row[3],
        damageMin=row[4],damageMax=row[5],chanceHit=2,armor=3,resists={75,75,75,75,75,75,75,75,75},
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_nemesis_"..row[1])
end
-- Distinct, weapon-compatible attack packages rotate from durable victories.
-- These are private expedition enemies, never replacements for public NPCs.
for _,profile in ipairs({
    {id="suppression",name="Revenant Suppression Specialist",ham=850000,min=6500,max=10500,
        weapon="vlu_expedition_carbine",attacks={{"suppressionfire2",""},{"legshot3",""},{"fullautosingle2",""}}},
    {id="close_assault",name="Revenant Close-Assault Specialist",ham=650000,min=8500,max=13500,
        weapon="vlu_expedition_pistol",attacks={{"pointblanksingle2",""},{"stoppingshot",""},{"doubletap",""}}},
    {id="reinforcement",name="Revenant Reinforced Rifleman",ham=1200000,min=5000,max=8500,
        weapon="vlu_expedition_rifle",attacks={{"flurryshot2",""},{"headshot3",""},{"strafeshot2",""}}},
    {id="disruption",name="Revenant Mind-Disruption Specialist",ham=750000,min=6500,max=10500,
        weapon="vlu_expedition_rifle",attacks={{"mindshot2",""},{"startleshot2",""},{"flushingshot2",""}}},
}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=profile.name,randomNameTag=false,level=350,
        baseHAM=profile.ham,baseHAMmax=profile.ham,damageMin=profile.min,damageMax=profile.max,
        chanceHit=2,armor=3,resists={75,75,75,75,75,35,75,75,75},
        weapons={profile.weapon},attacks=profile.attacks,
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_nemesis_"..profile.id)
end
for tier=1,10 do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName="The Revenant Commander",randomNameTag=false,level=350,
        baseHAM=1500000+tier*250000,baseHAMmax=1500000+tier*250000,
        damageMin=8000+tier*750,damageMax=13000+tier*1200,chanceHit=2,armor=3,
        weapons={"vlu_expedition_rifle"},attacks={{"headshot3",""},{"mindshot2",""},{"startleshot2",""}},
        resists={75,75,75,75,75,75,75,75,75},pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,
        baseXp=0,lootGroups={},faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_nemesis_commander_"..tier)
end
for _,species in ipairs({{"rancor",rancor,"Rancor"},{"gurreck",gurreck,"Gurreck"},{"dewback",mountain_dewback,"Dewback"}}) do
    assert(species[2],"Great Hunt species must be registered first: "..species[1])
    CreatureTemplates:addCreatureTemplate(species[2]:new {
        customName="Protected "..species[3].." Young",level=1,scale=.35,
        baseHAM=10000,baseHAMmax=10000,damageMin=0,damageMax=0,
        armor=3,resists={75,75,75,75,75,75,75,75,75},
        pvpBitmask=0,creatureBitmask=0,baseXp=0,lootGroups={},
        faction="",socialGroup="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
        weapons={},attacks={},
    },"vlu_great_hunt_"..species[1].."_young")
    for _,tier in ipairs({{"pack","Territorial ",600000,5000,8500,1},
        {"ancient","Ancient ",2400000,9000,15000,1.35}}) do
        CreatureTemplates:addCreatureTemplate(species[2]:new {
            customName=tier[2]..species[3],level=350,scale=tier[6],
            baseHAM=tier[3],baseHAMmax=tier[3],damageMin=tier[4],damageMax=tier[5],
            chanceHit=2,armor=3,resists={75,75,75,75,75,35,75,75,75},
            pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},
            faction="",socialGroup="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
        },"vlu_great_hunt_"..species[1].."_"..tier[1])
    end
end

CreatureTemplates:addCreatureTemplate(Creature:new {
    customName="Disabled Enemy Walker",level=350,baseHAM=1500000,baseHAMmax=1500000,
    damageMin=0,damageMax=0,armor=3,resists={75,75,75,75,75,35,75,75,75},
    pvpBitmask=0,creatureBitmask=0,faction="",socialGroup="",baseXp=0,lootGroups={},
    tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/atst.iff"},optionsBitmask=AIENABLED,diet=NONE,weapons={},attacks={},
},"vlu_boarding_disabled_walker")

-- Cargo couriers use existing human appearances and never yield farmable loot.
CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Armored Cargo Courier",randomNameTag=false,level=350,baseHAM=750000,baseHAMmax=750000,
    damageMin=0,damageMax=0,chanceHit=1,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=ATTACKABLE,creatureBitmask=0,baseXp=0,lootGroups={},faction="",socialGroup="",
    conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},weapons={},attacks={},
},"vlu_convoy_courier")

CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
    customName="Underworld Defector",randomNameTag=false,level=350,baseHAM=750000,baseHAMmax=750000,
    damageMin=0,damageMax=0,chanceHit=1,armor=3,resists={75,75,75,75,75,75,75,75,75},
    pvpBitmask=0,creatureBitmask=0,baseXp=0,lootGroups={},faction="",socialGroup="",
    conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
    templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},weapons={},attacks={},
},"vlu_faction_defector")

for _,row in ipairs({
    {"imperial","Imperial","dressed_stormtrooper_m"},
    {"rebel","Rebel","dressed_rebel_trooper_human_male_01"},
    {"black_sun","Black Sun","dressed_black_sun_assassin"},
    {"death_watch","Death Watch","dressed_death_watch_grey"},
}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=row[2].." Convoy Guard",randomNameTag=false,level=350,baseHAM=750000,baseHAMmax=750000,
        damageMin=7000,damageMax=12000,chanceHit=2,armor=3,resists={75,75,75,75,75,75,75,75,75},
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,baseXp=0,lootGroups={},faction="",socialGroup="",
        conversationTemplate="",tamingChance=0,meatAmount=0,hideAmount=0,boneAmount=0,
        templates={"object/mobile/"..row[3]..".iff"},weapons={"vlu_expedition_rifle"},attacks={{"headshot3",""},{"startleshot2",""}},
    },"vlu_convoy_guard_"..row[1])
end
