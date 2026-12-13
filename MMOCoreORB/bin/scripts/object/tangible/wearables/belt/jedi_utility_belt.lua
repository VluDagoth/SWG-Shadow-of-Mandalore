-- A wearable container using the multipocket belt appearance.
object_tangible_wearables_belt_jedi_utility_belt = object_tangible_wearables_belt_shared_jedi_utility_belt:new {
	customObjectName = "Jedi Utility Belt",
	containerVolumeLimit = 500,
	objectMenuComponent = "ArmorObjectMenuComponent",
}

ObjectTemplates:addTemplate(object_tangible_wearables_belt_jedi_utility_belt, "object/tangible/wearables/belt/jedi_utility_belt.iff")
