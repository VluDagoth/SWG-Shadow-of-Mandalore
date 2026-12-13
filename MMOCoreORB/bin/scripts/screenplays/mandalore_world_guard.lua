-- The main starport anchor is remapped away from Dantooine's object namespace.
VluMandaloreWorld = {
	anchors = {
		{8565355, "object/building/military/outpost_starport.iff"},
		{1976000004, "object/building/corellia/starport_corellia.iff"},
		{8565664, "object/building/military/outpost_starport.iff"},
	},
}

function VluMandaloreWorld:isReady()
	if not isZoneEnabled("mandalore") then return false end
	for _, anchor in ipairs(self.anchors) do
		local pObject = getSceneObject(anchor[1])
		if pObject == nil or SceneObject(pObject):getZoneName() ~= "mandalore"
			or SceneObject(pObject):getTemplateObjectPath() ~= anchor[2] then
			print("Vlu Mandalore: required world anchor unavailable: " .. anchor[1])
			return false
		end
	end
	if not self.reportedReady then
		print("Vlu Mandalore: all three world anchors verified.")
		self.reportedReady = true
	end
	return true
end
