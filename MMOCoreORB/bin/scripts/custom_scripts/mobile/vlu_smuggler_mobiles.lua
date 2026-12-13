-- Mission-only enemies: no ordinary-world template is changed.
for _,kind in ipairs({"interceptor","inspector","rival","commander"}) do
    local boss=kind=="commander"
    CreatureTemplates:addCreatureTemplate(binayre_pirate:new {
        customName=({interceptor="Contraband Interceptor",inspector="Corrupt Customs Enforcer",
            rival="Rival Syndicate Courier",commander="Cartel Interdiction Commander"})[kind],
        randomNameType=0,randomNameTag=false,level=boss and 400 or 350,armor=3,
        baseHAM=boss and 3500000 or 1200000,baseHAMmax=boss and 3500000 or 1200000,
        damageMin=boss and 14000 or 7000,damageMax=boss and 24000 or 12000,
        chanceHit=15,resists={80,80,80,80,80,80,80,80,80},
        faction="",socialGroup="",pvpBitmask=ATTACKABLE,creatureBitmask=NONE,
        optionsBitmask=AIENABLED,baseXp=0,lootGroups={},tamingChance=0,conversationTemplate="",
    },"vlu_smuggler_"..kind)
end
CreatureTemplates:addCreatureTemplate(trainer_smuggler:new {
    customName="Underworld Shipping Contact",conversationTemplate="",
    faction="",socialGroup="",pvpBitmask=NONE,creatureBitmask=NONE,
    optionsBitmask=INVULNERABLE,lootGroups={},baseXp=0,
},"vlu_smuggler_contact")
