-- Preserve the pre-enhancement Fast Blast behavior for NPC skill profiles.
FastBlastNpcCommand = {
	name = "fastblastnpc",

	damageMultiplier = 4.15,
	speedMultiplier = 3.05,
	healthCostMultiplier = 1.5,
	actionCostMultiplier = 1.5,
	mindCostMultiplier = 1,
	accuracyBonus = 95,

	poolsToDamage = HEALTH_ATTRIBUTE + ACTION_ATTRIBUTE + MIND_ATTRIBUTE,

	animation = "fire_5_special_single",
	animType = GENERATE_RANGED,

	combatSpam = "fastblast",
	weaponType = RANGEDWEAPON + MELEEWEAPON,

	range = -1
}

AddCommand(FastBlastNpcCommand)
