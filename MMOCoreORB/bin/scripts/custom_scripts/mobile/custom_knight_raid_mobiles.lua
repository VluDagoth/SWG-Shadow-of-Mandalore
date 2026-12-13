-- Dedicated, rewardless personal-raid actors. Native raid ownership registers
-- owner/generation before exposure. These templates never award per-NPC XP or
-- inherit city-control, crackdown, conversation, invulnerability, or loot rules.

addWeapon("custom_knight_raid_imperial_carbines", {
	"object/weapon/ranged/carbine/carbine_e11.iff",
})
addWeapon("custom_knight_raid_rebel_rifles", {
	"object/weapon/ranged/rifle/rifle_t21.iff",
})

local raidActors = {
	{id="custom_knight_raid_imperial_trooper", name="Imperial Jedi Interdictor",
		level=115, ham=105000, hammax=126000, damageMin=4400, damageMax=6100,
		chanceHit=4.0, template="object/mobile/dressed_stormtrooper_m.iff",
		weapons={"custom_knight_raid_imperial_carbines"}, attacks=carbineermaster},
	{id="custom_knight_raid_imperial_purge_jedi", name="Imperial Purge Adept",
		level=140, ham=220000, hammax=265000, damageMin=6200, damageMax=8500,
		chanceHit=6.0, template="object/mobile/dressed_dark_jedi_human_male_01.iff",
		weapons={"darth_vader_weapons"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_raid_rebel_trooper", name="Rebel Jedi Interdictor",
		level=115, ham=105000, hammax=126000, damageMin=4400, damageMax=6100,
		chanceHit=4.0, template="object/mobile/dressed_rebel_trooper_human_male_01.iff",
		weapons={"custom_knight_raid_rebel_rifles"}, attacks=riflemanmaster},
	{id="custom_knight_raid_rebel_jedi", name="Rebel Jedi Vanguard",
		level=140, ham=220000, hammax=265000, damageMin=6200, damageMax=8500,
		chanceHit=6.0, template="object/mobile/dressed_jedi_trainer_old_human_male_01.iff",
		weapons={"luke_skywalker_weapons"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_raid_signature_vader", name="Darth Vader",
		level=165, ham=420000, hammax=500000, damageMin=7600, damageMax=10400,
		chanceHit=8.0, template="object/mobile/darth_vader.iff",
		weapons={"darth_vader_weapons"},
		attacks=merge(lightsabermaster, forcepowermaster)},
	{id="custom_knight_raid_signature_luke", name="Luke Skywalker",
		level=165, ham=420000, hammax=500000, damageMin=7600, damageMax=10400,
		chanceHit=8.0, template="object/mobile/dressed_luke_skywalker.iff",
		weapons={"luke_skywalker_weapons"},
		attacks=merge(lightsabermaster, forcepowermaster)},
}

for _, definition in ipairs(raidActors) do
	local actor = Creature:new {
		customName=definition.name, randomNameType=NAME_NONE, randomNameTag=false,
		socialGroup="custom_knight_raid_hostile", faction="", level=definition.level,
		baseHAM=definition.ham, baseHAMmax=definition.hammax,
		damageMin=definition.damageMin, damageMax=definition.damageMax,
		chanceHit=definition.chanceHit, armor=2,
		resists={60,60,60,60,60,60,60,60,-1}, baseXp=0,
		pvpBitmask=AGGRESSIVE + ATTACKABLE + ENEMY,
		creatureBitmask=KILLER + STALKER, optionsBitmask=AIENABLED,
		diet=HERBIVORE, templates={definition.template}, lootGroups={},
		weapons=definition.weapons, conversationTemplate="", attacks=definition.attacks,
	}
	CreatureTemplates:addCreatureTemplate(actor, definition.id)
end
