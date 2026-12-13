force_ascendant_imperial_supply_depot_rebel_destroy = Lair:new {
	mobiles = {
		{"imperial_colonel", 1},
		{"stormtrooper_squad_leader", 2},
		{"stormtrooper", 4},
	},
	spawnLimit = 7,
	buildingsVeryEasy = {"object/building/military/pirate_warehouse.iff"},
	buildingsEasy = {"object/building/military/pirate_warehouse.iff"},
	buildingsMedium = {"object/building/military/pirate_warehouse.iff"},
	buildingsHard = {"object/building/military/pirate_warehouse.iff"},
	buildingsVeryHard = {"object/building/military/pirate_warehouse.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_imperial.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "imperial",
}

addLairTemplate("force_ascendant_imperial_supply_depot_rebel_destroy", force_ascendant_imperial_supply_depot_rebel_destroy)
