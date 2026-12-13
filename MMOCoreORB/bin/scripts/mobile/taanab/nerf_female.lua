-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
nerf_female = Creature:new {
	objectName = "@mob/creature_names:nerf_female",
	socialGroup = "nerf",
	faction = "",
	level = 160,
	chanceHit = 0.35,
	damageMin = 900,
	damageMax = 1400,
	baseXp = 2914,
	baseHAM = 65000,
	baseHAMmax = 85000,
	armor = 0,
	resists = {135,20,-1,20,20,-1,20,-1,-1},
	meatType = "meat_herbivore",
	meatAmount = 60,
	hideType = "hide_leathery",
	hideAmount = 45,
	boneType = "bone_mammal",
	boneAmount = 60,
	milk = 0,
	tamingChance = 0.25,
	ferocity = 0,
	pvpBitmask = ATTACKABLE,
	creatureBitmask = PACK + HERD,
	optionsBitmask = 128,
	diet = HERBIVORE,

	templates = {"object/mobile/nerf.iff"},
	controlDeviceTemplate = "object/intangible/pet/nerf_hue.iff",
	scale = 0.8,
	lootGroups = {},
	weapons = {},
	conversationTemplate = "",
	attacks = {
		{"",""},
		{"stunattack",""}
	}
}

CreatureTemplates:addCreatureTemplate(nerf_female, "nerf_female")
