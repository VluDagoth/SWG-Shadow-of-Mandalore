object_tangible_wearables_robe_robe_jedi_crafting = object_tangible_wearables_robe_shared_robe_jedi_crafting:new {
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

    maxSockets = 6,
    socketCount = 0,

    skillMods = {
        {"clothing_assembly", 25},
        {"clothing_experimentation", 25},
        {"clothing_customization", 25},

        {"force_meditation", 20},
        {"jedi_meditate", 20},

        {"force_crafting_focus", 15},
        {"force_crafting_stability", 15}
    },

    certificationRequired = { "force_title_jedi_rank_01" },
    noTrade = 1,

    craftingValues = {
        {"maxSockets", 6, 6, 0}
    }
}

ObjectTemplates:addTemplate(
    object_tangible_wearables_robe_robe_jedi_crafting,
    "object/tangible/wearables/robe/robe_jedi_crafting.iff"
)
