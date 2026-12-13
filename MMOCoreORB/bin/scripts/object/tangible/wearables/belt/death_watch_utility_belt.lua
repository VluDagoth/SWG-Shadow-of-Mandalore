-- A wearable container using the Death Watch Mandalorian belt appearance.
-- Kept separate from the armor belt so its armor properties remain intact.
object_tangible_wearables_belt_death_watch_utility_belt = object_tangible_wearables_belt_shared_death_watch_utility_belt:new {
	customObjectName = "Death Watch Mandalorian Belt",
	gameObjectType = 8213,
	containerType = 2,
	containerVolumeLimit = 500,
	objectMenuComponent = "ArmorObjectMenuComponent",
}

ObjectTemplates:addTemplate(object_tangible_wearables_belt_death_watch_utility_belt, "object/tangible/wearables/belt/death_watch_utility_belt.iff")
