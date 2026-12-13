-- Register the original Korriban snapshot fixtures not otherwise known to Core.
-- PlanetManager removes the first shared_ prefix before creating the server object.
local templates = {
	"object/static/kaas/moraband_sith_statue_scaletest.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_dome.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_platform_lrg.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_platform_sml.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_wall_high.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_wall_high_02.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_wall_long.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_wall_low.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_wall_low_02.iff",
	"object/static/mustafar/structures/shared_must_jeditemple_watchtower.iff",
	"object/static/structure/general/shared_poi_all_monolith_s01r.iff",
}

for _, path in ipairs(templates) do
	local template = SharedStaticObjectTemplate:new {clientTemplateFileName = path}
	ObjectTemplates:addClientTemplate(template, path)
	local serverPath = path:gsub("shared_", "", 1)
	ObjectTemplates:addTemplate(template:new {gameObjectType = 5}, serverPath)
end

-- The ruined municipal buildings use the normal building factory and retain
-- their existing client template paths.
local buildingNames = {
	cloning_facility = "cloning_facility_naboo",
	guild_combat = "guild_combat_naboo",
	hotel = "hotel_naboo_theed",
	shuttleport = "shuttleport_naboo",
	starport = "starport_naboo",
}
for building, name in pairs(buildingNames) do
	local directory = "object/static/worldbuilding/structures/"
	local filename = "mun_nboo_" .. building .. "_destroyed.iff"
	local clientPath = directory .. "shared_" .. filename
	local template = SharedBuildingObjectTemplate:new {clientTemplateFileName = clientPath}
	ObjectTemplates:addClientTemplate(template, clientPath)
	ObjectTemplates:addTemplate(template:new {gameObjectType = 512, objectName = "@building_name:" .. name}, directory .. filename)
end
