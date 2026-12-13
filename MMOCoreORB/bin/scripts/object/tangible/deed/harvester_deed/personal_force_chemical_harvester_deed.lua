object_tangible_deed_harvester_deed_personal_force_chemical_harvester_deed = object_tangible_deed_harvester_deed_shared_personal_force_chemical_harvester_deed:new {
	customObjectName = "Deed for: Force Resonance Chemical Harvester",
	templateType = STRUCTUREDEED,
	placeStructureComponent = "PlaceStructureComponent",
	generatedObjectTemplate = "object/installation/personal_force_chemical_harvester/personal_force_chemical_harvester.iff",

	numberExperimentalProperties = {1, 1, 3, 2, 1},
	experimentalProperties = {"XX", "XX", "HR", "SR", "UT", "MA", "UT", "XX"},
	experimentalWeights = {1, 1, 1, 1, 2, 1, 2, 1},
	experimentalGroupTitles = {"null", "null", "expEffeciency", "expStorage", "null"},
	experimentalSubGroupTitles = {"null", "null", "extractrate", "hoppersize", "hitpoints"},
	experimentalMin = {0, 0, 1000, 5000000, 1000},
	experimentalMax = {0, 0, 1250, 6500000, 1000},
	experimentalPrecision = {0, 0, 0, 0, 0},
	experimentalCombineType = {0, 0, 1, 1, 4}
}

ObjectTemplates:addTemplate(object_tangible_deed_harvester_deed_personal_force_chemical_harvester_deed,
	"object/tangible/deed/harvester_deed/personal_force_chemical_harvester_deed.iff")
