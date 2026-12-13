CreatureTemplates:addCreatureTemplate(imperial_officer:new {
    customName="Lieutenant Venn (Carbineer Range Officer)", randomNameTag=false,
    faction="", socialGroup="", pvpBitmask=NONE, creatureBitmask=NONE,
    conversationTemplate="", lootGroups={}, attacks={}, weapons={}, baseXp=0,
}, "vlu_carbine_range_officer")

CreatureTemplates:addCreatureTemplate(Creature:new {
    customName="Qualification Remote", randomNameTag=false, level=1,
    templates={"object/mobile/training_remote.iff"},
    faction="", socialGroup="", pvpBitmask=ATTACKABLE, creatureBitmask=NONE,
    baseHAM=2000000, baseHAMmax=2000000, baseXp=0, damageMin=0, damageMax=0,
    armor=0, resists={0,0,0,0,0,0,0,0,0}, attacks={}, weapons={}, lootGroups={},
    optionsBitmask=AIENABLED, meatAmount=0, boneAmount=0, hideAmount=0, tamingChance=0,
}, "vlu_carbine_range_remote")
