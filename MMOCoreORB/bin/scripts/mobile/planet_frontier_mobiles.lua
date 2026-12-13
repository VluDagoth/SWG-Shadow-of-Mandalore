-- Local rare encounters; never modify the source creatures or their old spawns.
vlu_gladean_grove_warden = giant_dalyrake:new {
	objectName = "", customName = "Gladean Grove Warden",
	level = 250, baseHAM = 250000, baseHAMmax = 300000,
	damageMin = 3000, damageMax = 5000, chanceHit = 10,
	tamingChance = 0, scale = 1.8,
}
CreatureTemplates:addCreatureTemplate(vlu_gladean_grove_warden, "vlu_gladean_grove_warden")
vlu_chandrila_outlaw_captain = dread_pirate:new {
	objectName = "", customName = "Chandrilan Outlaw Captain",
	level = 250, baseHAM = 200000, baseHAMmax = 250000,
	damageMin = 2500, damageMax = 4500, chanceHit = 10,
}
CreatureTemplates:addCreatureTemplate(vlu_chandrila_outlaw_captain, "vlu_chandrila_outlaw_captain")
vlu_mandalore_ashen_rancor = ancient_bull_rancor:new {
	objectName = "", customName = "The Ashen Rancor",
	level = 350, baseHAM = 600000, baseHAMmax = 750000,
	damageMin = 6000, damageMax = 9000, chanceHit = 12,
	tamingChance = 0, scale = 1.5,
}
CreatureTemplates:addCreatureTemplate(vlu_mandalore_ashen_rancor, "vlu_mandalore_ashen_rancor")
vlu_mandalore_exile_captain = dread_pirate:new {
	objectName = "", customName = "Mandalorian Exile Captain",
	level = 300, baseHAM = 300000, baseHAMmax = 350000,
	damageMin = 4000, damageMax = 6500, chanceHit = 12,
}
CreatureTemplates:addCreatureTemplate(vlu_mandalore_exile_captain, "vlu_mandalore_exile_captain")
