local function worker(role, name, model)
    CreatureTemplates:addCreatureTemplate(commoner:new {
        customName = name, randomNameType = 0, randomNameTag = false,
        templates = {"object/mobile/" .. model .. ".iff"},
        pvpBitmask = NONE, creatureBitmask = NONE,
        optionsBitmask = INVULNERABLE + CONVERSABLE + INTERESTING,
        conversationTemplate = "lothal_field_quests"
    }, "lothal_field_" .. role)
end

worker("tavi", "Tavi Noll", "dressed_commoner_fat_human_female_01")
worker("oren", "Oren Noll", "dressed_commoner_artisan_sullustan_male_01")
worker("ves", "Ves Arlen", "dressed_commoner_naboo_human_female_01")
worker("kip", "Kip Soro", "dressed_commoner_artisan_bith_male_01")
