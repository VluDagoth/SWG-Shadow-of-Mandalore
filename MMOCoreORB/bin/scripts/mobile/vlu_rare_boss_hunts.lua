addWeapon("vlu_hunt_duelist", {
    "object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_gen4.iff"
})
addWeapon("vlu_hunt_greatsaber", {
    "object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_gen4.iff"
})
addWeapon("vlu_hunt_saberstaff", {
    "object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_gen4.iff"
})

local function trophy(id, weight)
    return {group="vlu_rare_trophy_" .. id, chance=weight}
end

local function hunt(id, data)
    data.optionsBitmask = AIENABLED
    data.creatureBitmask = KILLER
    data.randomNameTag = false
    data.tamingChance = 0
    table.insert(data.lootGroups, {groups={{group="weapons_all", chance=10000000}}, lootChance=10000000})
    CreatureTemplates:addCreatureTemplate(Creature:new(data), "vlu_rare_hunt_" .. id)
end

hunt("luke", {
    customName="Luke Skywalker", templates={"object/mobile/luke_skywalker.iff"},
    level=550, baseXp=3163000, chanceHit=95,
    baseHAM=19000000, baseHAMmax=19000000, damageMin=2570, damageMax=4550,
    armor=2, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"vlu_hunt_greatsaber"},
    attacks=merge(lightsabermaster),
    lootGroups={
        {groups={trophy("pearl", 10000000)}, lootChance=5000000},
        {groups={trophy("pearl", 10000000)}, lootChance=5000000},
    }
})

hunt("vader", {
    customName="Darth Vader", templates={"object/mobile/darth_vader.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=19000000, baseHAMmax=19000000, damageMin=2570, damageMax=4550,
    armor=2, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"vlu_hunt_duelist"},
    attacks=merge(lightsabermaster,forcepowermaster),
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
    }
})

hunt("grievous", {
    customName="General Grievous", templates={"object/mobile/ig_88.iff"},
    level=550, baseXp=16884, chanceHit=100,
    baseHAM=18500000, baseHAMmax=19000000, damageMin=2000, damageMax=4000,
    armor=1, resists={90,90,90,90,90,90,90,90,90},
    scale=1.5,
    pvpBitmask=ATTACKABLE, weapons={"vlu_hunt_duelist"},
    attacks=merge(lightsabermaster),
    lootGroups={
        {groups={trophy("adeen", 5000000), trophy("mustafar", 5000000)}, lootChance=2500000},
        {groups={trophy("adeen", 5000000), trophy("mustafar", 5000000)}, lootChance=10000000},
    }
})

hunt("poggle", {
    customName="Poggle the Lesser", templates={"object/mobile/dressed_geonosian_warrior_01.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=19000000, baseHAMmax=19500000, damageMin=5570, damageMax=10550,
    armor=3, resists={80,80,80,80,80,80,80,80,80},
    scale=2.5,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"geonosian_weapons"},
    attacks=merge(brawlermaster,marksmanmaster,pistoleermaster,riflemanmaster),
    lootGroups={}
})

hunt("revan", {
    customName="Revan", templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"},
    level=550, baseXp=300540, chanceHit=95,
    baseHAM=18500000, baseHAMmax=19000000, damageMin=2500, damageMax=4550,
    armor=3, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"vlu_hunt_saberstaff"},
    attacks=merge(lightsabermaster, forcepowermaster),
    lootGroups={
        {groups={trophy("kyber", 10000000)}, lootChance=2000000},
        {groups={trophy("kyber", 10000000)}, lootChance=2000000},
    }
})

hunt("revan_clone", {
    customName="Revan Clone", templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"},
    level=550, baseXp=300540, chanceHit=85,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=2570, damageMax=3050,
    armor=3, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster),
    lootGroups={}
})

hunt("revan_decoy", {
    customName="Revan Decoy", templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"},
    level=550, baseXp=300540, chanceHit=85,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=2570, damageMax=3550,
    armor=3, resists={50,50,50,50,50,50,50,50,50},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster,forcepowermaster),
    lootGroups={}
})

hunt("boba", {
    socialGroup="vlu_hunt_clan",
    customName="Boba Fett", templates={"object/mobile/boba_fett.iff"},
    level=550, baseXp=300000, chanceHit=95.00,
    baseHAM=18500000, baseHAMmax=18500000, damageMin=2250, damageMax=4000,
    armor=3, resists={80,80,80,80,80,80,80,80,100},
    scale=1.55,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"boba_fett_weapons"},
    attacks=merge(bountyhuntermaster,pistoleermaster,riflemanmaster,carbineermaster,tkamaster),
    lootGroups={}
})

hunt("chewbacca", {
    socialGroup="vlu_hunt_village",
    customName="Chewbacca", templates={"object/mobile/chewbacca.iff"},
    level=550, baseXp=2784900, chanceHit=85,
    baseHAM=18500000, baseHAMmax=19000000, damageMin=3300, damageMax=5610,
    armor=3, resists={25,25,25,25,25,25,25,25,100},
    scale=2,
    pvpBitmask=ATTACKABLE, weapons={"chewbacca_weapons"},
    attacks=merge(riflemanmaster,pikemanmaster),
    lootGroups={}
})

hunt("leia", {
    customName="Princess Leia Organa", templates={"object/mobile/leia_organa.iff"},
    level=550, baseXp=2000000, chanceHit=95.00,
    baseHAM=18500000, baseHAMmax=18500000, damageMin=1700, damageMax=3750,
    armor=1, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"luke_skywalker_weapons"},
    attacks=merge(lightsabermaster),
    lootGroups={}
})

hunt("emperor", {
    socialGroup="vlu_hunt_court",
    customName="Emperor Palpatine", templates={"object/mobile/palpatine.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=19000000, baseHAMmax=19000000, damageMin=2570, damageMax=4550,
    armor=3, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"vlu_hunt_duelist"},
    attacks=merge(lightsabermaster,forcepowermaster),
    lootGroups={
        {groups={trophy("kyber", 10000000)}, lootChance=2000000},
        {groups={trophy("kyber", 10000000)}, lootChance=2000000},
    }
})

hunt("emperor_projection", {
    customName="Emperor Palpatine Hologram", templates={"object/mobile/palpatine.iff"},
    level=550, baseXp=1608800, chanceHit=95,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=2400, damageMax=3500,
    armor=1, resists={80,80,80,80,80,80,80,80,80},
    pvpBitmask=ATTACKABLE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster),
    lootGroups={}
})

hunt("necrosis", {
    customName="N-K Necrosis", templates={"object/mobile/ig_88.iff"},
    level=550, baseXp=1600884, chanceHit=85,
    baseHAM=18000000, baseHAMmax=18000000, damageMin=3600, damageMax=6200,
    armor=3, resists={70,70,70,70,70,70,70,70,70},
    scale=1.25,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster),
    lootGroups={}
})

hunt("ig88", {
    customName="IG-88", templates={"object/mobile/ig_88.iff"},
    level=550, baseXp=3400290, chanceHit=75,
    baseHAM=19000000, baseHAMmax=23000000, damageMin=5645, damageMax=7200,
    armor=3, resists={60,60,60,60,60,60,60,60,60},
    scale=3.0,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"st_sniper_weapons"},
    attacks=merge(riflemanmaster,bountyhuntermaster,marksmanmaster),
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
        {groups={trophy("pearl", 10000000)}, lootChance=5000000},
    }
})

hunt("tusken_king", {
    customName="Tusken King", templates={"object/mobile/tusken_raider.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=19000000, baseHAMmax=19000000, damageMin=3000, damageMax=6000,
    armor=3, resists={75,75,75,75,75,75,75,75,100},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"tusken_weapons"},
    attacks=merge(fencermaster,riflemanmaster,tkamaster,brawlermaster),
    lootGroups={}
})

hunt("durge", {
    customName="Durge", templates={"object/mobile/dressed_death_watch_grey.iff"},
    level=550, baseXp=30000, chanceHit=30.0,
    baseHAM=19000000, baseHAMmax=19500000, damageMin=3500, damageMax=4500,
    armor=1, resists={95,95,95,95,95,95,95,95,95},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"boba_fett_weapons"},
    attacks=merge(bountyhuntermaster,marksmanmaster,brawlermaster,pikemanmaster,fencermaster,swordsmanmaster,tkamaster,pistoleermaster,commandomaster),
    lootGroups={}
})

hunt("cinderclaw", {
    customName="Cinderclaw", templates={"object/mobile/kimogila.iff"},
    level=550, baseXp=30549, chanceHit=100,
    baseHAM=18500000, baseHAMmax=18500000, damageMin=2570, damageMax=4550,
    armor=3, resists={95,95,95,95,65,95,95,95,-1},
    scale=3.0,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"creature_spit_large_yellow"},
    attacks={
		{"creatureareacombo","stateAccuracyBonus=100"},
		{"creatureareaknockdown","stateAccuracyBonus=100"}
	},
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
    }
})

hunt("dark_overlord", {
    customName="Dark Jedi Overlord", templates={"object/mobile/dressed_dark_force_crystal_hunter.iff"},
    level=550, baseXp=25266, chanceHit=30,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=1645, damageMax=3000,
    armor=3, resists={90,90,90,90,90,90,90,90,-1},
    scale=1.3,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"dark_jedi_weapons_gen3"},
    attacks=merge(lightsabermaster),
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=2500000},
    }
})

hunt("sheldon", {
    customName="Sheldon, Lord of the Tortons", templates={"object/mobile/torton_hue.iff"},
    level=550, baseXp=34675, chanceHit=30,
    baseHAM=19000000, baseHAMmax=19500000, damageMin=4450, damageMax=5800,
    armor=3, resists={55,55,55,55,55,55,55,55,55},
    scale=3.0,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={},
    attacks={
		{"creatureareacombo","stateAccuracyBonus=100"},
		{"creatureareaknockdown","stateAccuracyBonus=100"},
		{"knockdownattack",""},
		{"creatureareaknockdown",""},
		{"dizzyattack",""},
		{"stunattack",""},
		{"mildpoison",""},
		{"intimidationattack",""},
		{"mediumpoison",""},
		{"creatureareaattack",""}
	},
    lootGroups={}
})

hunt("sher_kar", {
    customName="Sher Kar", templates={"object/mobile/acklay_hue.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=21000000, baseHAMmax=21500000, damageMin=570, damageMax=2550,
    armor=3, resists={30,30,30,30,30,30,30,30,30},
    scale=1.5,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"creature_spit_heavy_flame"},
    attacks={
		{"creatureareacombo","StateAccuracyBonus=100"},
		{"creatureareaknockdown","StateAccuracyBonus=100"},
		{"knockdownattack","KnockdownChance=100"},
		{"creatureareaknockdown","KnockdownChance=100"},
		{"dizzyattack","DizzyChance=100"},
		{"stunattack","StunChance=100"},
		{"mildpoison","PoisonChance=100"},
		{"intimidationattack","IntimidationChance=100"},
		{"mediumpoison","PoisonChance=100"},
		{"creatureareapoison","PoisonChance=100"},
		{"mediumDisease","DiseaseChance=100"},
		{"mildDisease","DiseaseChance=100"},
		{"strongpoison","PoisonChance=100"},
		{"strongDisease","DiseaseChance=100"},
		{"creatureareaattack","StateAccuracyBonus=100"}
	},
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
        {groups={trophy("pearl", 10000000)}, lootChance=5000000},
    }
})

hunt("janta_chieftain", {
    customName="Janta Chieftain", templates={"object/mobile/dantari_male.iff"},
    level=550, baseXp=27207, chanceHit=75.25,
    baseHAM=18500000, baseHAMmax=19000000, damageMin=2820, damageMax=3750,
    armor=3, resists={75,75,75,75,75,75,75,75,45},
    scale=2.0,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"primitive_weapons"},
    attacks=merge(pikemanmaster,fencermaster,brawlermaster),
    lootGroups={}
})

hunt("elder_acklay", {
    customName="Elder Acklay", templates={"object/mobile/acklay_hue.iff"},
    level=550, baseXp=248840, chanceHit=100,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=1900, damageMax=5900,
    armor=3, resists={90,90,90,90,90,90,90,90,90},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"creature_spit_large_yellow"},
    attacks={
		{"creatureareacombo",""},
		{"creatureareaknockdown","knockdownChance=50"},
		{"dizzyattack","dizzyChance=50"}
	},
    lootGroups={}
})

hunt("fire_spider", {
    customName="Fire-Breathing Spider", templates={"object/mobile/gaping_spider.iff"},
    level=550, baseXp=10267, chanceHit=2.5,
    baseHAM=17500000, baseHAMmax=17500000, damageMin=1715, damageMax=2540,
    armor=3, resists={50,50,50,50,50,50,50,50,50},
    scale=2.5,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"creature_spit_heavy_flame"},
    attacks={
		{"creatureareacombo","StateAccuracyBonus=100"},
		{"creatureareaknockdown","StateAccuracyBonus=100"},
		{"knockdownattack","KnockdownChance=100"},
		{"creatureareaknockdown","KnockdownChance=100"},
		{"dizzyattack","DizzyChance=100"},
		{"stunattack","StunChance=100"},
		{"mildpoison","PoisonChance=100"},
		{"intimidationattack","IntimidationChance=100"},
		{"mediumpoison","PoisonChance=100"},
		{"creatureareapoison","PoisonChance=100"},
		{"mediumDisease","DiseaseChance=100"},
		{"mildDisease","DiseaseChance=100"},
		{"strongpoison","PoisonChance=100"},
		{"strongDisease","DiseaseChance=100"},
		{"creatureareaattack","StateAccuracyBonus=100"}
	},
    lootGroups={}
})

hunt("han", {
    customName="Han Solo", templates={"object/mobile/han_solo.iff"},
    level=550, baseXp=128840, chanceHit=100,
    baseHAM=19500000, baseHAMmax=20000000, damageMin=100, damageMax=5500,
    armor=3, resists={40,40,40,40,40,40,40,40,40},
    pvpBitmask=ATTACKABLE, weapons={"rebel_weapons_heavy"},
    attacks=merge(pistoleermaster,commandomaster,marksmanmaster),
    lootGroups={
        {groups={trophy("qixoni", 10000000)}, lootChance=5000000},
        {groups={trophy("pearl", 10000000)}, lootChance=5000000},
    }
})

hunt("hk47", {
    customName="HK-47", templates={"object/mobile/ig_88.iff"},
    level=550, baseXp=22344000, chanceHit=100,
    baseHAM=18500000, baseHAMmax=18500000, damageMin=1500, damageMax=5500,
    armor=3, resists={90,90,90,90,90,90,90,90,90},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={},
    defaultWeapon="object/weapon/ranged/droid/droid_droideka_ranged.iff",
    defaultAttack="creaturerangedattack",
    attacks={},
    lootGroups={}
})

hunt("hk77", {
    customName="HK-77", templates={"object/mobile/ig_88.iff"},
    level=550, baseXp=19000000, chanceHit=100,
    baseHAM=18000000, baseHAMmax=18500000, damageMin=1500, damageMax=5500,
    armor=3, resists={90,90,90,90,90,90,90,90,90},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={},
    defaultWeapon="object/weapon/ranged/droid/droid_droideka_ranged.iff",
    defaultAttack="creaturerangedattack",
    attacks={},
    lootGroups={}
})

hunt("snoke", {
    customName="Supreme Leader Snoke", templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"},
    level=550, baseXp=3005409, chanceHit=95,
    baseHAM=23500000, baseHAMmax=24000000, damageMin=1570, damageMax=5550,
    armor=2, resists={60,60,60,60,60,60,60,60,60},
    scale=1.5,
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster,forcepowermaster),
    lootGroups={}
})

hunt("master_kah", {
    customName="Master Kah", templates={"object/mobile/dressed_dark_force_crystal_hunter.iff"},
    level=550, baseXp=270849, chanceHit=100,
    baseHAM=19500000, baseHAMmax=19500000, damageMin=1800, damageMax=3310,
    armor=3, resists={90,90,90,90,90,90,90,90,90},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"dark_jedi_weapons_gen4"},
    attacks=merge(lightsabermaster),
    lootGroups={}
})

hunt("royal_guard", {
    socialGroup="vlu_hunt_court",
    customName="Royal Imperial Guard", templates={"object/mobile/royal_guard.iff"},
    level=300, baseXp=300000, chanceHit=95,
    baseHAM=454000, baseHAMmax=554000, damageMin=2970, damageMax=4920,
    armor=1, resists={60,60,60,60,60,60,60,60,60},
    pvpBitmask=ATTACKABLE, weapons={"primitive_weapons"},
    attacks=merge(pikemanmaster, brawlermaster), lootGroups={}
})

hunt("clan_guard", {
    socialGroup="vlu_hunt_clan",
    customName="Mandalorian Aliit'alor", templates={"object/mobile/dressed_death_watch_silver.iff"},
    level=300, baseXp=20948, chanceHit=75.5,
    baseHAM=250000, baseHAMmax=300000, damageMin=2250, damageMax=2750,
    armor=3, resists={80,80,90,80,45,45,100,70,40},
    pvpBitmask=ATTACKABLE, weapons={"death_watch_commander_weapons"},
    attacks=merge(bountyhuntermaster,marksmanmaster,brawlermaster,pistoleermaster,commandomaster,carbineermaster), lootGroups={}
})

hunt("gondula_shaman", {
    socialGroup="vlu_hunt_village",
    customName="Elite Gifted Gondula Shaman", templates={"object/mobile/dressed_ewok_m_07.iff"},
    level=300, baseXp=4461, chanceHit=75.5,
    baseHAM=120000, baseHAMmax=225000, damageMin=2745, damageMax=4000,
    armor=3, resists={25,25,25,25,25,25,25,25,100},
    pvpBitmask=ATTACKABLE, weapons={"ewok_weapons"},
    attacks=merge(swordsmanmaster,brawlermaster), lootGroups={}
})

hunt("gondula_matriarch", {
    socialGroup="vlu_hunt_village",
    customName="Gondula Elite Matriarch", templates={"object/mobile/ewok_female.iff"},
    level=300, baseXp=831, chanceHit=80.5,
    baseHAM=120000, baseHAMmax=225000, damageMin=2745, damageMax=4000,
    armor=3, resists={25,25,25,25,25,25,25,25,100},
    pvpBitmask=ATTACKABLE, weapons={"ewok_weapons"},
    attacks=merge(marksmanmaster,riflemanmaster,brawlermaster,fencermaster), lootGroups={}
})

hunt("cww8", {
    customName="CWW8 Battle Droid", templates={"object/mobile/vlu_hunt_cww8.iff"},
    level=550, baseXp=19000000, chanceHit=75, scale=2.5,
    baseHAM=24500000, baseHAMmax=27000000, damageMin=1200, damageMax=8300,
    armor=1, resists={30,30,30,30,30,30,30,30,30},
    pvpBitmask=ATTACKABLE + AGGRESSIVE, weapons={"rebel_weapons_heavy"},
    attacks=merge(commandomaster),
    lootGroups={{groups={trophy("av21", 10000000)}, lootChance=10000000}}
})
