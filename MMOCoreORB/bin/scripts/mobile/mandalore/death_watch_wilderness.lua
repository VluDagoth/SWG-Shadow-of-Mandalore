-- Planet-local variants: never change bunker, mission, pet or invasion templates.
-- Keep normal Death Watch faction/social identity so existing alliances apply.
mandalore_death_watch_bloodguard = death_watch_bloodguard:new {
	objectName = "",
	customName = "Death Watch Wilderness Bloodguard",
	level = 350,
}
CreatureTemplates:addCreatureTemplate(mandalore_death_watch_bloodguard, "mandalore_death_watch_bloodguard")

mandalore_death_watch_wraith = death_watch_wraith:new {
	objectName = "",
	customName = "Death Watch Wilderness Wraith",
	level = 350,
}
CreatureTemplates:addCreatureTemplate(mandalore_death_watch_wraith, "mandalore_death_watch_wraith")

mandalore_death_watch_ghost = death_watch_ghost:new {
	objectName = "",
	customName = "Death Watch Wilderness Ghost",
	level = 350,
}
CreatureTemplates:addCreatureTemplate(mandalore_death_watch_ghost, "mandalore_death_watch_ghost")
