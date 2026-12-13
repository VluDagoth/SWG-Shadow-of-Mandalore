-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
nerf_male = Creature:new {
	objectName = "@mob/creature_names:nerf_male",
	socialGroup = "nerf",
	faction = "",
	level = 190,
	chanceHit = 0.39,
	damageMin = 1100,
	damageMax = 1700,
	baseXp = 2914,
	baseHAM = 80000,
	baseHAMmax = 100000,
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
	tamingChance = 0.5,
	ferocity = 0,
	pvpBitmask = ATTACKABLE,
	creatureBitmask = PACK + HERD,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/nerf_hue.iff"},
	controlDeviceTemplate = "object/intangible/pet/nerf_hue.iff",
	scale = 1,
	lootGroups = {},
	weapons = {},
	attacks = {

		{"stunattack",""}
	}
}

CreatureTemplates:addCreatureTemplate(nerf_male, "nerf_male")
