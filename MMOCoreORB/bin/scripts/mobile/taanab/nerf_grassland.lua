-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
nerf_grassland = Creature:new {
	objectName = "@mob/creature_names:nerf_grassland",
	socialGroup = "nerf",
	faction = "",
	level = 200,
	chanceHit = 0.39,
	damageMin = 1200,
	damageMax = 1800,
	baseXp = 3300,
	baseHAM = 90000,
	baseHAMmax = 120000,
	armor = 0,
	resists = {135,20,-1,20,20,-1,20,-1,-1},
	meatType = "meat_herbivore",
	meatAmount = 85,
	hideType = "hide_leathery",
	hideAmount = 75,
	boneType = "bone_mammal",
	boneAmount = 85,
	milkType = "",
	milk = 0,
	tamingChance = 0.25,
	ferocity = 0,
	pvpBitmask = ATTACKABLE + ENEMY + AGGRESSIVE,
	creatureBitmask = PACK + HERD,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/nerf_hue.iff"},
	controlDeviceTemplate = "object/intangible/pet/nerf_hue.iff",
	scale = 1.2,
	lootGroups = {},
	weapons = {},
	attacks = {
		{"knockdownattack",""},
		{"stunattack",""}
	}
}

CreatureTemplates:addCreatureTemplate(nerf_grassland, "nerf_grassland")
