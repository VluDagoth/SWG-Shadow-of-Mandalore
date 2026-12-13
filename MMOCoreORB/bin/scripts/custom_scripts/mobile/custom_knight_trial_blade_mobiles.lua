-- Dedicated, rewardless personal-trial actors. Native code assigns the
-- exact owner, generation, phase, cohort and event authority before placement.
-- These templates alone never confer trial credit or progression rewards.

addWeapon("custom_knight_blade_swords", {"object/weapon/melee/sword/sword_blade_ryyk.iff"})
addWeapon("custom_knight_blade_polearms", {"object/weapon/melee/polearm/polearm_vibro_axe.iff"})
addWeapon("custom_knight_blade_carbines", {"object/weapon/ranged/carbine/carbine_e11.iff"})
addWeapon("custom_knight_blade_rifles", {"object/weapon/ranged/rifle/rifle_t21.iff"})
addWeapon("custom_knight_hunter_melee", {"object/weapon/melee/axe/axe_heavy_duty.iff"})
addWeapon("custom_knight_hunter_ranged", {"object/weapon/ranged/rifle/rifle_t21.iff"})
addWeapon("custom_knight_hunter_control", {"object/weapon/ranged/pistol/pistol_dx2.iff"})
addWeapon("custom_knight_hunter_heavy", {"object/weapon/ranged/rifle/rifle_flame_thrower.iff"})
addWeapon("custom_knight_lost_rifles", {"object/weapon/ranged/rifle/rifle_t21.iff"})
addWeapon("custom_knight_lost_polearms", {"object/weapon/melee/polearm/polearm_vibro_axe.iff"})
addWeapon("custom_knight_siege_carbines", {"object/weapon/ranged/carbine/carbine_e11.iff"})
addWeapon("custom_knight_siege_heavy", {"object/weapon/ranged/rifle/rifle_flame_thrower.iff"})
addWeapon("custom_knight_siege_polearms", {"object/weapon/melee/polearm/polearm_vibro_axe.iff"})

-- The heavy actor carries a flamethrower, so keep its selected command inventory
-- to the matching SPECIALHEAVYWEAPON flame family. The stock commando list also
-- contains acid-rifle commands and is not a compatible single-weapon loadout.
local customKnightHunterHeavyAttacks = {
	{"flamecone1", ""}, {"flamecone2", ""},
	{"flamesingle1", ""}, {"flamesingle2", ""},
}

-- These selected tracker commands declare the generic ranged/melee weapon mask;
-- the tracker carries a T21 rifle. Avoid the broad stock list so this profile
-- remains a bounded mix of pursuit, pressure and control.
local customKnightHunterTrackerAttacks = {
	{"firelightningsingle1", ""}, {"bleedingshot", ""},
	{"eyeshot", ""}, {"knockdownfire", ""},
	{"torsoshot", ""}, {"confusionshot", ""},
}

local actors = {
	{id="custom_knight_trial_blade_technique_striker", name="Blade Technique Striker Droid",
		level=90, ham=60000, hammax=72000, damageMin=6000, damageMax=8400, chanceHit=2.0,
		weapons={"custom_knight_blade_swords"}, attacks=fencermaster},
	{id="custom_knight_trial_blade_technique_duelist", name="Blade Technique Duelist Droid",
		level=90, ham=60000, hammax=72000, damageMin=5600, damageMax=8000, chanceHit=2.5,
		weapons={"custom_knight_blade_polearms"}, attacks=pikemanmaster},
	{id="custom_knight_trial_blade_control_marksman", name="Blade Control Marksman Droid",
		level=100, ham=75000, hammax=90000, damageMin=7000, damageMax=9600, chanceHit=2.5,
		weapons={"custom_knight_blade_carbines"}, attacks=carbineermaster},
	{id="custom_knight_trial_blade_control_disruptor", name="Blade Control Disruptor Droid",
		level=100, ham=76000, hammax=92000, damageMin=6400, damageMax=9000, chanceHit=3.0,
		weapons={"custom_knight_hunter_control"}, attacks=pistoleermaster},
	{id="custom_knight_trial_blade_endurance_assault", name="Blade Endurance Assault Droid",
		level=110, ham=100000, hammax=120000, damageMin=8000, damageMax=11200, chanceHit=3.0,
		weapons={"custom_knight_blade_rifles"}, attacks=riflemanmaster},
	{id="custom_knight_trial_blade_endurance_guard", name="Blade Endurance Guard Droid",
		level=110, ham=110000, hammax=130000, damageMin=7200, damageMax=10400, chanceHit=3.5,
		weapons={"custom_knight_blade_polearms"}, attacks=pikemanmaster},
	{id="custom_knight_trial_blade_battlemaster", name="Jedi Training Battlemaster Droid",
		level=140, ham=200000, hammax=240000, damageMin=12000, damageMax=16400, chanceHit=5.0,
		weapons={"dark_jedi_weapons_gen4"}, attacks=lightsabermaster},
	{id="custom_knight_trial_hunter_melee", name="Melee Hunter", level=105,
		ham=82000, hammax=98000, damageMin=7800, damageMax=10600, chanceHit=3.0,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_hunter_melee"}, attacks=swordsmanmaster},
	{id="custom_knight_trial_hunter_ranged", name="Ranged Hunter", level=105,
		ham=78000, hammax=94000, damageMin=8000, damageMax=11000, chanceHit=3.5,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_hunter_ranged"}, attacks=riflemanmaster},
	{id="custom_knight_trial_hunter_tracker", name="Tracker Hunter", level=112,
		ham=90000, hammax=108000, damageMin=8600, damageMax=11600, chanceHit=3.5,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_hunter_ranged"}, attacks=customKnightHunterTrackerAttacks},
	{id="custom_knight_trial_hunter_control_droid", name="Hunter Control Droid", level=112,
		ham=95000, hammax=114000, damageMin=8200, damageMax=11200, chanceHit=4.0,
		weapons={"custom_knight_hunter_control"}, attacks=pistoleermaster},
	{id="custom_knight_trial_hunter_heavy", name="Heavy Assault Droid", level=125,
		ham=135000, hammax=160000, damageMin=10400, damageMax=14400, chanceHit=4.5,
		weapons={"custom_knight_hunter_heavy"}, attacks=customKnightHunterHeavyAttacks},
	{id="custom_knight_trial_hunter_elite_saber", name="Fallen Jedi Saber Hunter", level=145,
		ham=220000, hammax=260000, damageMin=13000, damageMax=18000, chanceHit=6.0,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"}, attacks=lightsabermaster},
	{id="custom_knight_trial_hunter_elite_force", name="Fallen Jedi Force Hunter", level=145,
		ham=205000, hammax=245000, damageMin=12000, damageMax=17000, chanceHit=6.0,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_trial_hunter_elite_defense", name="Fallen Jedi Defense Hunter", level=145,
		ham=245000, hammax=290000, damageMin=11200, damageMax=16000, chanceHit=6.5,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcewielder)},
	{id="custom_knight_trial_lost_aggressor", name="Fallen Jedi Aggressor", level=125,
		ham=135000, hammax=160000, damageMin=10400, damageMax=14400, chanceHit=4.5,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"}, attacks=lightsabermaster},
	{id="custom_knight_trial_lost_story_jedi", name="Corrupted Missing Jedi", level=132,
		ham=155000, hammax=185000, damageMin=11200, damageMax=15200, chanceHit=5.0,
		template="object/mobile/dressed_dark_jedi_human_male_01.iff",
		weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcewielder)},
	{id="custom_knight_trial_lost_reclaimer", name="Ruin Reclaimer", level=112,
		ham=90000, hammax=108000, damageMin=8600, damageMax=11600, chanceHit=3.5,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_lost_rifles"}, attacks=riflemanmaster},
	{id="custom_knight_trial_lost_corruption", name="Corrupted Ruin Sentinel", level=118,
		ham=105000, hammax=126000, damageMin=9000, damageMax=12400, chanceHit=4.0,
		weapons={"custom_knight_lost_polearms"}, attacks=pikemanmaster},
	{id="custom_knight_trial_lost_dialogue", name="Corrupted Missing Jedi", level=125,
		ham=140000, hammax=165000, damageMin=0, damageMax=0, chanceHit=0,
		template="object/mobile/dressed_dark_jedi_human_male_01.iff", weapons={}, attacks={},
		pvpBitmask=0, creatureBitmask=0, optionsBitmask=0},
	{id="custom_knight_trial_lost_ally", name="Reasoned Missing Jedi", level=125,
		ham=140000, hammax=165000, damageMin=9600, damageMax=13600, chanceHit=4.5,
		template="object/mobile/dressed_dark_jedi_human_male_01.iff",
		socialGroup="custom_knight_trial_friendly",
		weapons={"dark_jedi_weapons_gen4"}, attacks=lightsabermaster,
		pvpBitmask=0, creatureBitmask=0},
	{id="custom_knight_trial_lost_guardian", name="Guardian of the Lost Ruin", level=145,
		ham=230000, hammax=275000, damageMin=12400, damageMax=17200, chanceHit=6.0,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_trial_siege_assault", name="Siege Assault Trooper", level=112,
		ham=92000, hammax=110000, damageMin=4300, damageMax=5900, chanceHit=3.5,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_siege_carbines"}, attacks=carbineermaster},
	{id="custom_knight_trial_siege_heavy", name="Siege Heavy Trooper", level=125,
		ham=138000, hammax=165000, damageMin=5200, damageMax=7200, chanceHit=4.5,
		weapons={"custom_knight_siege_heavy"}, attacks=customKnightHunterHeavyAttacks},
	{id="custom_knight_trial_siege_walker", name="Siege Assault Walker", level=135,
		ham=190000, hammax=225000, damageMin=6200, damageMax=8200, chanceHit=5.0,
		template="object/mobile/atst.iff", weapons={}, attacks={},
		defaultAttack="defaultdroidattack",
		defaultWeapon="object/weapon/ranged/vehicle/vehicle_atst_ranged.iff"},
	{id="custom_knight_trial_siege_breacher", name="Siege Breacher Droid", level=125,
		ham=145000, hammax=172000, damageMin=5400, damageMax=7400, chanceHit=4.5,
		weapons={"custom_knight_siege_polearms"}, attacks=pikemanmaster},
	{id="custom_knight_trial_siege_commander_guard", name="Elite Siege Commander Guard", level=138,
		ham=185000, hammax=220000, damageMin=6000, damageMax=8200, chanceHit=5.5,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		weapons={"custom_knight_siege_carbines"}, attacks=carbineermaster},
	{id="custom_knight_trial_siege_ally", name="Outpost Defender", level=120,
		ham=150000, hammax=180000, damageMin=4100, damageMax=5600, chanceHit=4.0,
		template="object/mobile/dressed_bounty_hunter_zabrak_female_01.iff",
		socialGroup="custom_knight_trial_friendly",
		weapons={"custom_knight_siege_carbines"}, attacks=carbineermaster,
		pvpBitmask=0, creatureBitmask=0},
	{id="custom_knight_trial_siege_position", name="Critical Defense Position", level=120,
		ham=180000, hammax=180000, damageMin=0, damageMax=0, chanceHit=0,
		socialGroup="custom_knight_trial_friendly", weapons={}, attacks={},
		pvpBitmask=0, creatureBitmask=0, optionsBitmask=0},
	{id="custom_knight_trial_siege_commander", name="Siege Commander", level=150,
		ham=270000, hammax=320000, damageMin=6800, damageMax=9400, chanceHit=6.5,
		template="dark_jedi", weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_trial_ascension_guardian_technique", name="Guardian of the Blade",
		level=140, ham=210000, hammax=250000, damageMin=11800, damageMax=16000,
		chanceHit=5.5, template="object/mobile/dressed_jedi_trainer_old_human_male_01.iff",
		weapons={"light_jedi_weapons_gen4"}, attacks=lightsabermaster},
	{id="custom_knight_trial_ascension_guardian_control", name="Guardian of the Force",
		level=140, ham=200000, hammax=240000, damageMin=11200, damageMax=15600,
		chanceHit=6.0, template="object/mobile/dressed_dark_jedi_human_male_01.iff",
		weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_trial_ascension_guardian_endurance", name="Guardian of Resolve",
		level=145, ham=240000, hammax=285000, damageMin=12400, damageMax=16800,
		chanceHit=5.5, template="object/mobile/dressed_jedi_trainer_old_human_male_01.iff",
		weapons={"light_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcewielder)},
	{id="custom_knight_trial_ascension_reflection_light", name="Reflection of the Light Jedi",
		level=155, ham=300000, hammax=350000, damageMin=14400, damageMax=19600,
		chanceHit=7.0, template="object/mobile/dressed_jedi_trainer_old_human_male_01.iff",
		weapons={"light_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_trial_ascension_reflection_dark", name="Reflection of the Dark Jedi",
		level=155, ham=300000, hammax=350000, damageMin=14400, damageMax=19600,
		chanceHit=7.0, template="object/mobile/dressed_dark_jedi_human_male_01.iff",
		weapons={"dark_jedi_weapons_gen4"},
		attacks=merge(lightsabermaster, forcepowermaster)},
}

for _, definition in ipairs(actors) do
	local actor = Creature:new {
		customName=definition.name, randomNameType=NAME_NONE, randomNameTag=false,
		socialGroup=definition.socialGroup or "custom_knight_trial_hostile",
		faction="", level=definition.level,
		baseHAM=definition.ham, baseHAMmax=definition.hammax,
		damageMin=definition.damageMin, damageMax=definition.damageMax,
		chanceHit=definition.chanceHit, armor=2,
		resists={60,60,60,60,60,60,60,60,-1}, baseXp=0,
		pvpBitmask=definition.pvpBitmask or (AGGRESSIVE + ATTACKABLE + ENEMY),
		creatureBitmask=definition.creatureBitmask or (KILLER + STALKER),
		optionsBitmask=definition.optionsBitmask or AIENABLED, diet=HERBIVORE,
		templates={definition.template or "object/mobile/battle_droid.iff"}, lootGroups={},
		weapons=definition.weapons, conversationTemplate="", attacks=definition.attacks,
		defaultAttack=definition.defaultAttack or "defaultattack",
		defaultWeapon=definition.defaultWeapon or "",
	}
	CreatureTemplates:addCreatureTemplate(actor, definition.id)
end
