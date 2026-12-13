-- Server-only alias for one original Rori snapshot building. Keep its existing
-- client model, cells and identity; do not change the shared police-station type.
object_building_general_vlu_rori_imperial_encampment = SharedBuildingObjectTemplate:new {
	clientTemplateFileName = "object/building/military/shared_military_base_police_station_imperial_style_01.iff",
	gameObjectType = 515,
	pvpStatusBitmask = 0,
	dataObjectComponent = "DestructibleBuildingDataComponent",
	alwaysPublic = 1,
	factionBaseType = 2,
}

ObjectTemplates:addTemplate(object_building_general_vlu_rori_imperial_encampment, "object/building/general/vlu_rori_imperial_encampment.iff")
