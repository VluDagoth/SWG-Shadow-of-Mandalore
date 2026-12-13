object_tangible_wearables_robe_robe_jedi_balanced = object_tangible_wearables_robe_shared_robe_jedi_balanced:new {
	arrangementDescriptorFilename = "abstract/slot/arrangement/wearables/cloak_noback.iff",
    templateType = ROBE,

    playerRaces = {
        "object/creature/player/human_male.iff",
        "object/creature/player/human_female.iff",
        "object/creature/player/zabrak_male.iff",
        "object/creature/player/zabrak_female.iff",
        "object/creature/player/twilek_male.iff",
        "object/creature/player/twilek_female.iff"
    },

    --  Crafting sockets
    maxSockets = 6,

    --  Balanced skillmods
    skillMods = {
        {"jedi_force_power_max", 20},
        {"jedi_force_regen", 8},
        {"jedi_meditate", 5},

        {"lightsaber_accuracy", 10},
        {"lightsaber_block", 10},
        {"lightsaber_offense", 10},
        {"lightsaber_defense", 10},

        {"force_armor", 8},
        {"force_shield", 8},

        {"force_crit_chance", 3},
        {"force_crit_damage", 3},

        {"jedi_saber_accuracy", 10},
        {"jedi_saber_block", 10}
    },

    certificationRequired = { "force_title_jedi_rank_01" },
    noTrade = 1,

    --  Crafting values (Genesis-compatible)
    craftingValues = {
        {"maxSockets", 6, 6, 0}
    }
}

ObjectTemplates:addTemplate(
    object_tangible_wearables_robe_robe_jedi_balanced,
    "object/tangible/wearables/robe/robe_jedi_balanced.iff"
)
