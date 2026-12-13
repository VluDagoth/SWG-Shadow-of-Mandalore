local contact = Creature:new {
    customName="Black Sun Quartermaster", socialGroup="", faction="black_sun", level=1,
    chanceHit=0, damageMin=0, damageMax=0, baseXp=0,
    baseHAM=10000, baseHAMmax=10000, armor=0, resists={0,0,0,0,0,0,0,0,0},
    meatType="", meatAmount=0, hideType="", hideAmount=0, boneType="", boneAmount=0,
    milk=0, tamingChance=0, ferocity=0, pvpBitmask=NONE, creatureBitmask=NONE,
    optionsBitmask=INVULNERABLE, diet=HERBIVORE,
    templates={"object/mobile/dressed_black_sun_henchman.iff"},
    lootGroups={}, weapons={}, attacks={},
}
CreatureTemplates:addCreatureTemplate(contact, "vlu_black_sun_quartermaster")
for _, kind in ipairs({"interceptor", "enforcer"}) do
    local mob = Creature:new {
        customName=kind == "interceptor" and "Syndicate Rival Interceptor" or "Black Sun Contract Enforcer",
        socialGroup="", faction=kind=="enforcer" and "black_sun" or "", level=150, chanceHit=3,
        damageMin=750, damageMax=1500, baseXp=0,
        baseHAM=150000, baseHAMmax=150000, armor=2,
        resists={65,65,65,65,65,65,65,65,65},
        meatType="", meatAmount=0, hideType="", hideAmount=0, boneType="", boneAmount=0,
        milk=0, tamingChance=0, ferocity=0, pvpBitmask=ATTACKABLE,
        creatureBitmask=NONE, optionsBitmask=AIENABLED, diet=HERBIVORE,
        templates={"object/mobile/dressed_black_sun_henchman.iff"},
        lootGroups={}, weapons={"black_sun_weapons"}, attacks={},
    }
    CreatureTemplates:addCreatureTemplate(mob, "vlu_black_sun_" .. kind)
end
