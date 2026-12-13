-- Register only the two shared parents required by the existing house deeds.
-- Do not load the dormant custom-content catalogue globally.
object_building_player_shared_yt1300_house = SharedBuildingObjectTemplate:new {
	clientTemplateFileName = "object/building/player/shared_yt1300_house.iff"
}
ObjectTemplates:addClientTemplate(object_building_player_shared_yt1300_house,
	"object/building/player/shared_yt1300_house.iff")

object_building_player_shared_ns_hut_house = SharedBuildingObjectTemplate:new {
	clientTemplateFileName = "object/building/player/shared_ns_hut.iff"
}
ObjectTemplates:addClientTemplate(object_building_player_shared_ns_hut_house,
	"object/building/player/shared_ns_hut.iff")
