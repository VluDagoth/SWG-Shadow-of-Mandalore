local people = {
    courier = "wookiee_lifeday_male1", elder = "wookiee_lifeday_elder", sister = "wookiee_lifeday_female2",
    child = "wookiee_lifeday_female1", jawa = "jawa", smith = "dressed_death_watch_silver",
    apprentice = "dressed_death_watch_grey",
}
for role, model in pairs(people) do
    CreatureTemplates:addCreatureTemplate(kkatamk:new {
        templates = {"object/mobile/"..model..".iff"}, scale = role == "child" and 0.65 or 1,
        conversationTemplate = "vluHomewardConversation", pvpBitmask=NONE, optionsBitmask=INVULNERABLE+CONVERSABLE,
    }, "vlu_homeward_"..role)
end
local enemies = {
    raider={"Axle Thief","dressed_criminal_thug_trandoshan_female_01",140,120000},
    matriarch={"Frostjaw Matriarch","vlu_hoth_wampa",350,1300000},
    gaoler={"Splinter Clan Gaoler","dressed_death_watch_grey",350,1500000},
    captain={"Captain Sskarr, the Chainbreaker","dressed_criminal_thug_trandoshan_female_01",400,2800000},
}
for role,row in pairs(enemies) do
    CreatureTemplates:addCreatureTemplate(vlu_talus_rebel_vanguard:new {
        customName=row[1],level=row[3],baseHAM=row[4],baseHAMmax=row[4],faction="",socialGroup="",
        pvpBitmask=ATTACKABLE, creatureBitmask=KILLER, lootGroups={}, templates={"object/mobile/"..row[2]..".iff"},
        weapons=role=="matriarch" and {} or {"pirate_carbine"},
        attacks=role=="matriarch" and {{"creatureareaknockdown",""},{"creatureareaattack",""}} or merge(marksmanmaster,carbineermaster),
    }, "vlu_homeward_"..role)
end
