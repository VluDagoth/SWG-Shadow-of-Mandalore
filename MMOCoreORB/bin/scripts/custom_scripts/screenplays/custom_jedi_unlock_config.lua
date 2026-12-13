CustomJediUnlockConfig = {
	version = 1,
	threshold = 10000, -- hundredths of one Attunement point
	dataNamespace = "CustomJediUnlock",
	stages = {
		NOT_AWAKENED = 0,
		GLOWY = 1,
		FS_TRAINING = 2,
		TWO_TREES = 3,
		FALON_SENT = 4,
		FALON_RECOVERED = 5,
		JAREK_SENT = 6,
		YELLOW_CRYSTAL = 7,
		SURVIVAL_SENT = 8,
		SURVIVAL_COMPLETE = 9,
		VILLAGE_SENT = 10,
		MELLICHAE_COMPLETE = 11,
		LENS_OBTAINED = 12,
		SABER_READY = 13,
		SABER_REPAIRED = 14,
		PADAWAN = 15,
	},
	categoryCaps = {
		skills = 10000,
		combat = 10000,
		significant = 5000,
		crafting = 10000,
		support = 10000,
		scouting = 7500,
		missions = 5000,
		gcw = 5000,
	},
	skillValues = {
		basicNovice = 100,
		basicBranch = 100,
		eliteNovice = 200,
		eliteBranch = 200,
		master = 500,
	},
	eliteSkillPrefixes = {
		"combat_1hsword_", "combat_2hsword_", "combat_bountyhunter_", "combat_carbine_",
		"combat_commando_", "combat_creaturehandler_", "combat_pistol_", "combat_polearm_",
		"combat_rifleman_", "combat_smuggler_", "combat_unarmed_", "group_squadleader_",
		"outdoors_bio_engineer_", "outdoors_creaturehandler_", "outdoors_ranger_",
		"science_combatmedic_", "science_doctor_", "social_dancer_", "social_imagedesigner_",
		"social_merchant_", "social_musician_", "crafting_architect_", "crafting_armorsmith_",
		"crafting_chef_", "crafting_droidengineer_", "crafting_shipwright_", "crafting_tailor_",
		"crafting_weaponsmith_",
	},
	combatBands = {
		-- delta is defeated CL minus the participating player's CL.
		{ minDelta = 76, value = 30, label = "extreme" },
		{ minDelta = 36, value = 20, label = "very difficult" },
		{ minDelta = 11, value = 10, label = "difficult" },
		{ minDelta = -14, value = 5, label = "appropriate" },
		{ minDelta = -29, value = 2, label = "easy" },
	},
	significantTargets = {
		krayt_dragon_adolescent = 200,
		giant_canyon_krayt_dragon = 400,
		krayt_dragon_ancient = 600,
		krayt_dragon_grand = 600,
		acklay = 600,
		nightsister_elder = 400,
		nightsister_elder_npc = 400,
		light_jedi_master = 600,
		dark_jedi_master = 600,
		mellichae = 800,
	},
	craftingValues = {
		basic = 2,
		intermediate = 5,
		advanced = 10,
		highEnd = 20,
		endgame = 30,
	},
	craftingEndgamePatterns = {
		"personal_force_harvester", "lightsaber", "mandalorian", "advanced_component",
	},
	craftingHighEndPatterns = {
		"weapon/", "armor/", "droid/", "installation/", "structure/",
	},
	craftingAdvancedPatterns = {
		"clothing/", "food/", "pharmaceutical/", "vehicle/", "component/",
	},
	support = {
		damageDivisor = 200,
		woundDivisor = 20,
		stateValue = 5,
		reviveValue = 25,
		buffValue = 5,
		entertainerDivisor = 20,
		perTargetCooldownSeconds = 60,
	},
	scouting = {
		surveyValue = 2,
		sampleValue = 2,
		harvestValue = 3,
		campValue = 10,
		campMinimumXp = 100,
		surveyCooldownSeconds = 300,
		sampleCooldownSeconds = 60,
		campCooldownSeconds = 900,
	},
	missionValues = {
		{ minDifficulty = 150, value = 200 },
		{ minDifficulty = 100, value = 150 },
		{ minDifficulty = 50, value = 100 },
		{ minDifficulty = 0, value = 50 },
	},
	gcw = { participation = 300, victory = 500 },
	fsXp = {
		combatBands = {
			-- delta is defeated CL minus participating-player CL. Both combat
			-- disciplines use this same scale so a combat specialist advances
			-- Combat Prowess and Enhanced Reflexes together.
			{ minDelta = 76, value = 40000, label = "extreme" },
			{ minDelta = 36, value = 25000, label = "very difficult" },
			{ minDelta = 11, value = 15000, label = "difficult" },
			{ minDelta = -14, value = 7500, label = "appropriate" },
			{ minDelta = -29, value = 2500, label = "easy" },
		},
		craftingPerItem = 25000,
		supportPerPoint = 25,
		performanceXpDivisor = 8, -- Former Village dance/music rate; ordinary XP is retained.
	},
	world = {
		oldMan = { zone = "rori", x = -5560, y = -2652, radius = 14 },
		falon = { zone = "dantooine", x = 4212, y = 5237, radius = 10 },
		jarek = { zone = "talus", x = 3519, y = 4894, radius = 22 },
		survival = { zone = "tatooine", x = -2370, y = -6580, radius = 85 },
		village = { zone = "dathomir", x = 5291, y = -4126, radius = 80 },
	},
	survival = {
		countdownSeconds = 10,
		maximumSeconds = 180,
		waveFallbackSeconds = { 0, 45, 80, 115 },
		waves = {
			{ template = "custom_jedi_trial_droid_1", count = 4 },
			{ template = "custom_jedi_trial_droid_2", count = 6 },
			{ template = "custom_jedi_trial_droid_3", count = 6 },
			{ template = "custom_jedi_trial_droid_4", count = 8 },
		},
	},
	items = {
		-- Reuse the visible, Padawan-certified training-saber object for both
		-- stages. Before repair it has no crystal and the pre-Padawan owner cannot
		-- certify/equip it; after repair it becomes the legitimate first weapon.
		broken = "object/weapon/melee/sword/crafted_saber/sword_lightsaber_training.iff",
		crystal = "object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff",
		lens = "object/tangible/component/weapon/lightsaber/lightsaber_module_forcecost.iff",
		saber = "object/weapon/melee/sword/crafted_saber/falon_grey_training_lightsaber.iff",
	},
}

return CustomJediUnlockConfig
