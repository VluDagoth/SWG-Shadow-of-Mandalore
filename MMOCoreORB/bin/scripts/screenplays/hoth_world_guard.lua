-- Exact snapshot identities, not guessed coordinates or a zone-enabled check.
VluHothWorld = {
	anchors = {
		{6452775, "object/building/military/outpost_starport.iff"},
		{6452821, "object/building/military/outpost_cloning_facility_s03.iff"},
		{6452962, "object/building/general/cave_04_ice_s01.iff"},
		{6452974, "object/building/general/cave_02_ice.iff"},
		{6452986, "object/building/general/cave_01_ice.iff"},
		{6452998, "object/building/general/cave_03_ice.iff"},
	},
}

function VluHothWorld:isReady()
	if not isZoneEnabled("hoth") then return false end
	for _, anchor in ipairs(self.anchors) do
		local pObject = getSceneObject(anchor[1])
		if pObject == nil or SceneObject(pObject):getZoneName() ~= "hoth"
			or SceneObject(pObject):getTemplateObjectPath() ~= anchor[2] then
			print("Vlu Hoth: required world anchor unavailable: " .. anchor[1])
			return false
		end
	end
	if not self.reportedReady then
		print("Vlu Hoth: six world anchors verified; native starport and cloner selected.")
		self.reportedReady = true
	end
	return true
end
