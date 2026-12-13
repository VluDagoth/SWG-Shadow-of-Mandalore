local global_assault_trooper_imperial_none = Lair:new {
	mobiles = {
		{"vlu_wild_assault_trooper",3},
		{"vlu_wild_assault_trooper_squad_leader",1}
	},
	spawnLimit = 9,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_global_assault_trooper_imperial_none", global_assault_trooper_imperial_none)
