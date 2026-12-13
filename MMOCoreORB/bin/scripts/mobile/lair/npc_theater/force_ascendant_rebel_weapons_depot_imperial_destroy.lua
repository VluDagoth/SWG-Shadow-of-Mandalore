force_ascendant_rebel_weapons_depot_imperial_destroy = Lair:new {
	mobiles = {
		{"rebel_commando", 1},
		{"rebel_sergeant", 2},
		{"rebel_trooper", 4},
	},
	spawnLimit = 7,
	buildingsVeryEasy = {"object/building/military/pirate_warehouse.iff"},
	buildingsEasy = {"object/building/military/pirate_warehouse.iff"},
	buildingsMedium = {"object/building/military/pirate_warehouse.iff"},
	buildingsHard = {"object/building/military/pirate_warehouse.iff"},
	buildingsVeryHard = {"object/building/military/pirate_warehouse.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_rebel.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "rebel",
}

addLairTemplate("force_ascendant_rebel_weapons_depot_imperial_destroy", force_ascendant_rebel_weapons_depot_imperial_destroy)
